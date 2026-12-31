"""Compare recorded DAT routes with ACE locks and inaccessible doors. Python 3.10+."""
import argparse
import csv
import json
import math
from collections import defaultdict
from pathlib import Path


def distance(point, start, end):
    delta = [b-a for a, b in zip(start, end)]
    length_sq = sum(x*x for x in delta)
    if not length_sq:
        return math.dist(point, start)
    along = sum((p-a)*x for p, a, x in zip(point, start, delta)) / length_sq
    t = min(1, max(0, along))
    return math.dist(point, [a+t*x for a, x in zip(start, delta)])


def rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        yield from csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)


def audit(catalog, paths, doors):
    linked = {g["GateId"] for g in catalog["LinkedDoors"] + catalog["Exits"]}
    for quest in catalog["Quests"]:
        for field in ("Gates", "Controls"):
            linked.update(g["GateId"] for g in quest.get(field, []))

    routes = defaultdict(list)
    for block, src, dest, x, y, z in rows(paths):
        routes[int(block), int(src), int(dest)].append((float(x), float(y), float(z)))
    locks = defaultdict(list)
    for block, wcid, x, y, z, guid, lock, difficulty, locked, usable in rows(doors):
        locks[int(block)].append((wcid, (float(x), float(y), float(z)), int(guid), lock, difficulty))
    if not routes or not any(block in locks for block, _, _ in routes):
        raise SystemExit("Missing route or door records. Check the exports.")

    issues = 0
    checked = set()
    for (block, src, dest), path in sorted(routes.items()):
        for wcid, point, guid, lock, difficulty in locks[block]:
            # Use the same 3D clearance as Auto Quest. Other floors can
            # overlap the route exactly in X and Y.
            if not any(distance(point, a, b)**2 < 3 for a, b in zip(path, path[1:])):
                continue
            checked.add(guid)
            if wcid in catalog["Doors"] or guid in linked:
                continue
            print(f"{block:04X} {src} -> {dest} crosses unmapped door {guid:08X} "
                  f"(class {wcid}, lock {lock}, difficulty {difficulty})")
            issues += 1
    print(f"{len(routes)} paths, {len(checked)} distinct gated doors crossed, {issues} unmapped crossings")
    return int(bool(issues))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("doors", type=Path, help="TSV from AutoQuestDoors.sql")
    parser.add_argument("paths", type=Path, help="Saved/AutoQuestPaths.tsv from -AutoQuestAudit")
    parser.add_argument("--catalog", type=Path, default=Path(__file__).resolve().parents[1] /
                        "Plugins/ACEClient/ClientMods/autoquest/data/catalog.json")
    args = parser.parse_args()
    raise SystemExit(audit(json.loads(args.catalog.read_text(encoding="utf-8-sig")), args.paths, args.doors))
