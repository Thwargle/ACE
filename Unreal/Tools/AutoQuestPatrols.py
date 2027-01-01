"""Generate/verify Auto Quest outdoor patrols from an ACE world export (AutoQuestPatrols.sql)."""
import argparse
from collections import defaultdict
from functools import lru_cache
import csv
import json
import math
from pathlib import Path
import xml.etree.ElementTree as ET

MODS = Path(__file__).resolve().parents[1] / "Plugins/ACEClient/ClientMods"
# Search arrival has a 28 m tolerance. Leave room inside the 104 m survey
# radius even when we arrive on the far side of the waypoint.
RADIUS = .31
# A long gap is a travel decision, not a directive to walk across water.
MAX_LEG = 2.0


def position(cell, x, y):
    return (round(((cell >> 24) * 192 + x) / 240 - 101.95, 4),
            round((((cell >> 16) & 255) * 192 + y) / 240 - 101.95, 4))


def read_world(path):
    instances, parents, fixed = defaultdict(set), defaultdict(set), defaultdict(set)

    def add(uid, cell, x, y):
        # A zero local cell is an exterior placement awaiting resolution.
        if cell and (cell & 0xffff) <= 64 and 0 <= x <= 192 and 0 <= y <= 192:
            p = position(cell, x, y)
            if max(map(abs, p)) <= 102:
                instances[uid].add(p)

    with path.open(encoding="utf-8-sig") as f:
        for line in f:
            kind, key, *row = line.rstrip("\n").split("\t")
            if kind == "i":
                cell, x, y = int(row[0]), float(row[1]), float(row[2])
                add(int(key), cell, x, y)
                if cell and 0 <= x <= 192 and 0 <= y <= 192:
                    fixed[int(key)].add(position(cell, x, y))
            elif kind == "e":
                b, x, y = map(int, row[:3])
                add(int(key), b << 16 | 1, 12 + 24*x, 12 + 24*y)
            elif kind == "g":
                child = int(row[0])
                if row[5] not in ("NULL", "0"):
                    add(child, int(row[5]), float(row[6]), float(row[7]))
                else:
                    parents[child].add(int(key))

    @lru_cache(None)
    def sites(uid):
        # Include alternate event branches. Only the live object confirms a spawn.
        found, seen, pending = set(), set(), [uid]
        while pending:
            node = pending.pop()
            if node not in seen:
                seen.add(node)
                found.update(instances[node])
                pending.extend(parents[node])
        return found

    return sites, fixed


def read_regions():
    root = ET.parse(MODS / "waypoint/MapRegions.xml")
    for tag in ("innerRect", "innerPoly", "rect", "poly"):
        for region in root.findall(tag):
            vertices = [(float(v.get("EW")), float(v.get("NS"))) for v in region]
            x, y = zip(*vertices)
            yield min(x), min(y), max(x), max(y), vertices, region.get("name")


REGIONS = list(read_regions())


@lru_cache(None)
def region(p):
    # Match ACEWaypointAtlas precedence, including the nested plateau.
    x, y = p
    for west, south, east, north, vertices, name in REGIONS:
        if west <= x <= east and south <= y <= north:
            if len(vertices) == 2 or sum(
                (ay > y) != (by > y) and x < (bx-ax)*(y-ay)/(by-ay)+ax
                for (ax, ay), (bx, by) in zip(vertices, vertices[-1:]+vertices[:-1])
            ) % 2:
                return name
    return "Main"


def bucket(p, size):
    return math.floor(p[0]/size), math.floor(p[1]/size)


def neighbors(p, size, grid):
    x, y = bucket(p, size)
    for i in range(x-1, x+2):
        for j in range(y-1, y+2):
            yield from grid.get((i, j), ())


def expand(points, seeds):
    # Retain field-tested starts and approaches. Fill holes using real ACE
    # encounter centers or placements, never averages between spawn groups.
    selected = list(dict.fromkeys(seeds))
    grid = defaultdict(list)
    for p in selected:
        grid[bucket(p, RADIUS)].append(p)
    for p in sorted(points):
        if not any(math.dist(p, v) <= RADIUS for v in neighbors(p, RADIUS, grid)):
            grid[bucket(p, RADIUS)].append(p)
            selected.append(p)
    if selected == seeds:
        return [seeds]

    # Grow a circuit only as far as the next nearby spawn. Split a
    # disconnected pocket off so the travel planner can choose a portal.
    pending = set(selected)
    bins = defaultdict(set)
    for p in pending:
        bins[bucket(p, MAX_LEG)].add(p)
    at = selected[0]
    result = []
    while pending:
        path = []
        while True:
            path.append(at)
            pending.remove(at)
            bins[bucket(at, MAX_LEG)].remove(at)
            nxt = min(neighbors(at, MAX_LEG, bins), key=lambda p: (math.dist(at, p), p), default=None)
            if nxt is None or math.dist(at, nxt) > MAX_LEG:
                break
            at = nxt
        result.append(path)
        if pending:
            at = min(pending, key=lambda p: (math.dist(at, p), p))
    return result


def connected_loop(paths, seeds):
    # Keep the proven circuit, inserting the new spawn centers into the
    # cheapest nearby edges. The first and last legs matter on a loop.
    route = list(seeds)
    existing = set(seeds)
    pending = [p for path in paths for p in path if p not in existing]
    while pending:
        later = []
        for p in pending:
            costs = [math.dist(v, p) for v in route]
            if min(costs) > MAX_LEG:
                later.append(p)
                continue
            at = min(range(len(route)), key=lambda i:
                     costs[i-1] + costs[i] - math.dist(route[i-1], route[i]))
            route.insert(at or len(route), p)
        if len(later) == len(pending):
            break
        pending = later
    return [route] + (expand(pending, []) if pending else [])


def make_routes(points, primary):
    # Keep small, connected populations together. For widespread monsters
    # generate reusable regional circuits. Primary always starts where the
    # author intended, including where that position lies near an area edge.
    home = region(primary[0])
    local = [p for p in points if region(p) == home]
    if local and max(math.dist(primary[0], p) for p in local) <= 24:
        near = local
    else:
        near = [p for p in local if math.dist(primary[0], p) <= 6.4]
    areas = defaultdict(set)
    for p in points.difference(near, primary):
        areas[region(p), bucket(p, 6.4)].add(p)
    routes = connected_loop(expand(near, primary), primary)
    for name in sorted(areas):
        routes.extend(expand(areas[name], []))
    return routes


def survey(points, route):
    bins = defaultdict(list)
    for p in route:
        bins[bucket(p, .45)].append(p)
    worst, missed = 0, 0
    for site in points:
        radius = min((math.dist(site, p)*240 for p in neighbors(site, .45, bins)), default=math.inf)
        missed += radius > 104
        worst = max(worst, radius)
    return missed, round(worst, 2)


def compact(n):
    return str(int(n)) if n == int(n) else str(n)


def encode(points):
    return " ".join(compact(x)+","+compact(y) for x, y in points)


def decode(row):
    return [tuple(map(float, pair.split(","))) for pair in row.split()]


def read_route(q):
    return [(p["X"], p["Y"]) for p in q["Patrol"]]


def check_choices(audit, entries, report, output):
    """Trace each choice back to the route the loaded client will use."""
    catalog = {q["Name"]: q for q in entries}
    by_name = {row[0]: row for row in report}
    seen, choices = set(), []
    with audit.open(encoding="utf-8-sig") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            name = row["quest"]
            key = (name, row["choice"])
            if key in seen or name not in catalog:
                raise ValueError(f"Unknown or duplicate choice {key}")
            seen.add(key)
            hunting = row["mode"] in ("Trophy hunt", "Kill task")
            source = row["source"] or name
            search = catalog[source]
            if hunting:
                targets = {int(uid) for uid in row["targets"].split(",") if uid}
                if not targets or targets != {t["WCID"] for t in search.get("Targets", [])}:
                    raise ValueError(f"Client targets for {key} disagree with {source}")
                if not search.get("Patrol"):
                    raise ValueError(f"No search route for {key}")
            coverage = by_name[source][2:] if search.get("Patrol") else ("",)*5
            choices.append((row["label"], row["input"], row["reward"], row["mode"],
                            row["source"], source if search.get("Patrol") else "", *coverage, name))
    expected = {(q["Name"], str(i)) for q in entries for i in range(max(1, len(q.get("Offers", []))))}
    if seen != expected:
        raise ValueError("Quest audit does not cover the current catalog choices")
    if output:
        with output.open("w", encoding="utf-8-sig", newline="") as out:
            writer = csv.writer(out)
            writer.writerow(("Quest", "Item", "Reward", "Method", "Prerequisite route", "Outdoor patrol",
                             "ACE locations", "Primary stops", "Areas", "Total stops", "Worst distance m", "Catalog key"))
            writer.writerows(choices)
    print("Verified", len(choices), "choices including", sum(bool(r[5]) for r in choices), "using outdoor routes")


def process(args):
    sites, placed = read_world(args.world)
    text = args.catalog.read_text(encoding="utf-8")
    data = json.loads(text)
    report = []
    updates = {}
    atlas = data.get("PatrolAtlas", [])
    shared = {s: i for i, s in enumerate(atlas)}
    objectives = data.get("ObjectiveSearches", [])
    entries = data["Quests"] + objectives
    if len({q["Name"] for q in entries}) != len(entries):
        raise ValueError("Ambiguous quest or objective names")
    for q in entries:
        if not q.get("Patrol"):
            if q.get("Targets") or q.get("AdditionalPatrols"):
                raise ValueError(f"Missing primary route for {q['Name']}")
            report.append((q["Name"], "No outdoor patrol", 0, 0, 0, 0, 0))
            continue
        targets = tuple(t["WCID"] for t in q["Targets"])
        primary = read_route(q)
        points = set().union(*(sites(uid) for uid in targets))
        # Warden assignments and named single-spawn targets are tied to
        # their specific camps. Do not substitute random wandering variants.
        fixed = len(primary) == 1 and not q.get("AdditionalPatrols") and q.get("HubCell")
        if fixed:
            # Named NPCs in an exterior building may have an indoor room ID.
            points = {p for v in targets for p in placed[v] | sites(v) if math.dist(p, primary[0]) < .43}
        references = q.get("AdditionalPatrols", [])
        if any(type(row) is not int or not 0 <= row < len(atlas) for row in references):
            raise ValueError(f"Invalid patrol index for {q['Name']}")
        routes = [primary] + [decode(atlas[row]) for row in references]
        stops = [p for path in routes for p in path]
        if any(len(p) != 2 or not all(-102 <= v <= 102 for v in p) for p in stops):
            raise ValueError(f"Invalid map coordinates for {q['Name']}")
        missed, worst = survey(points, stops)
        if args.write and missed and not fixed:
            routes = make_routes(points, primary)
            q["Patrol"] = [{"X": x, "Y": y} for x, y in routes[0]]
            q.pop("AdditionalPatrols", None)
            if len(routes) > 1:
                q["AdditionalPatrols"] = []
                for path in routes[1:]:
                    code = encode(path)
                    if code not in shared:
                        shared[code] = len(atlas)
                        atlas.append(code)
                    q["AdditionalPatrols"].append(shared[code])
            stops = [p for path in routes for p in path]
            missed, worst = survey(points, stops)
            updates[q["Name"]] = q
        if not all(routes) or len(stops) != len(set(stops)):
            raise ValueError(f"Empty circuit or duplicate stops for {q['Name']}")
        if missed:
            raise ValueError(f"{q['Name']} misses {missed}/{len(points)} ACE outdoor positions")
        if not points:
            raise ValueError(f"Missing outdoor spawn evidence for {q['Name']}")
        kind = "Objective search" if q in objectives else "Fixed camp" if fixed else "Outdoor search"
        report.append((q["Name"], kind, len(points), len(routes[0]), len(routes), len(stops), worst))

    if args.audit:
        check_choices(args.audit, data["Quests"], report, args.choices_report)
    elif args.choices_report:
        raise ValueError("--choices-report requires the client's --audit file")

    if args.write:
        lines = text.splitlines(keepends=True)
        for i, line in enumerate(lines):
            if line.startswith('    {"Name":') and '"Patrol":' in line:
                name = json.loads(line.strip().rstrip(","))["Name"]
                if name in updates:
                    suffix = ",\n" if line.rstrip().endswith(",") else "\n"
                    lines[i] = "    "+json.dumps(updates[name], ensure_ascii=False, separators=(",", ":"))+suffix
        output = "".join(lines)
        if updates:
            data["PatrolAtlas"] = atlas
            values = ",\n".join('    "' + row + '"' for row in atlas)
            if '  "PatrolAtlas": [' in output:
                output = output[:output.index('  "PatrolAtlas": [')] + output[output.index('  "Quests": ['):]
            output = output.replace('  "Quests": [', '  "PatrolAtlas": [\n' + values + '\n  ],\n  "Quests": [')
        if json.loads(output) != data:
            raise ValueError("Catalog layout changed, refusing to overwrite other fields")
        print("Updated", len(updates), "entries, catalog bytes", len(output.encode("utf-8")))
        if len(output.encode("utf-8")) > 8*1024*1024:
            raise ValueError("Catalog exceeds the package size limit")
        if output != text:
            args.catalog.write_text(output, encoding="utf-8", newline="\n")
    if args.report:
        with args.report.open("w", encoding="utf-8", newline="") as out:
            writer = csv.writer(out)
            writer.writerow(("Quest", "Kind", "ACE locations", "Primary stops", "Areas", "Total stops", "Worst distance m"))
            writer.writerows(report)
    for kind in sorted({r[1] for r in report}):
        rows = [row for row in report if row[1] == kind]
        print(kind, len(rows), "entries,", sum(row[2] for row in rows), "locations,",
              sum(row[3] for row in rows), "primary,", sum(row[5] for row in rows), "total stops")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("world", type=Path)
    parser.add_argument("--catalog", type=Path, default=MODS / "autoquest/data/catalog.json")
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--report", type=Path)
    parser.add_argument("--audit", type=Path, help="Client AutoQuestAudit.tsv from -AutoQuestAudit")
    parser.add_argument("--choices-report", type=Path, help="CSV of choices and inherited search routes")
    process(parser.parse_args())
