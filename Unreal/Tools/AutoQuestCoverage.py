"""Join Auto Quest's editor audit to a read-only ACE world export. Python 3.10+."""
from collections import Counter, defaultdict
from pathlib import Path
from urllib.parse import quote
import argparse
import csv
import json

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("world", type=Path, help="TSV from AutoQuestCoverage.sql")
parser.add_argument("catalog", type=Path, help="Saved/AutoQuestAudit.tsv (-AutoQuestAudit)")
parser.add_argument("output", type=Path)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)


def records(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        yield from csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)


def ids(value):
    return {int(x) for x in value.split(",") if x not in ("", "NULL", "0")}


flags, objects, offers = {}, {}, {}
refs = defaultdict(lambda: defaultdict(set))
props = defaultdict(dict)
proofs, translations = {}, {}
events = defaultdict(list)
logic = defaultdict(set)
drops, generators = defaultdict(set), defaultdict(set)
for kind, key, *rest in records(args.world):
    if kind == "flag":
        if key.lower() in flags:
            raise ValueError("Duplicate quest flag " + key)
        flags[key.lower()] = (key, *rest)
        continue
    obj = int(key)
    if kind == "object":
        objects[obj] = (int(rest[0]), rest[1], rest[2] == "1")
    elif kind == "property":
        field, value = rest
        props[obj][int(field)] = value
        if field != "34":
            refs[value.lower().split("@")[0]]["p" + field].add(obj)
    elif kind == "ref":
        refs[rest[1].lower()]["a" + rest[0]].add(obj)
    elif kind in ("generate", "drop"):
        (drops if kind == "drop" else generators)[obj].add(int(rest[0]))
    elif kind == "offer":
        item, branches, actions, results, chance = rest
        offers[obj, int(item)] = (int(branches), ids(actions), ids(results), float(chance))
    elif kind == "proof":
        proofs[obj, int(rest[0])] = int(rest[1])
    elif kind == "translation":
        translations[obj] = int(rest[0])
    elif kind == "event":
        events[obj].append(ids(rest[1]))
    elif kind == "logic":
        logic[obj] = ids(rest[0])
    else:
        raise ValueError(kind)
if not all((objects, offers, flags, drops, generators, refs)):
    raise ValueError("Incomplete world export")


def title(obj):
    return objects.get(obj, (0, "Unknown", False))[1]


def labels(items):
    return ", ".join(f"{title(obj)} #{obj}" for obj in sorted(items))


def interval(delta, limit):
    delta, limit = int(delta), int(limit)
    if delta > 0:
        for unit, seconds in (("d", 86400), ("h", 3600), ("m", 60), ("s", 1)):
            if delta % seconds == 0:
                return f"{delta // seconds}{unit}"
    return "Once" if limit == 1 else (f"Cap {limit}" if limit > 0 else "No delay")


def catalog():
    lines = iter(records(args.catalog))
    header = next(lines)
    for row in lines:
        yield dict(zip(header, row, strict=True))


routes, flag_rows, trades = [], [], []
uses, requirements = defaultdict(set), defaultdict(set)
mapped = defaultdict(list)
groups, by_item = defaultdict(set), defaultdict(set)
acquired = set()
options = list(catalog())
names = {r["quest"]: r for r in options}
selected_pairs = {(int(r["npc"]), int(r["item"])) for r in options}
if (not names or len(names) != len({r["id"] for r in options}) or
        len({(r["id"], r["choice"]) for r in options}) != len(options)):
    raise ValueError("Empty catalog or duplicate choices")


def visits(r):
    for contact in filter(None, r.get("contacts", "").split("|")):
        npc, given, result, name = contact.split(":", 3)
        yield int(npc), int(given), int(result), name



# A wiki heading may describe a family of rewards, an NPC, or a larger quest.
# Keep this cross-reference separate from the catalog's executable route count.
deliveries = {
    "Alfrin's Stolen Supplies": "Visit Alfrin, gather all three bags, hunt the Robber Baron, return the bags and deliver the head last.",
    "Farmer Kao's Plea for Help": "Visit Kao, retrieve the four tools and the head of Fazenda Terror. Return all five and check for the Decorative Ursuin Head.",
    "Lou Ka's Stolen Items": "Recover six loose items and two chest items. Give all eight to Lou Ka, ending with the Yaoji for the completion flag.",
    "Hidden Entrance - All ten rewards": "Obtain the fortress blueprints if needed. Skip Ydnew’s optional greeting to avoid triggering an unrelated quest. Collect reports 2–11 through Burun Hold, Underway, Tunnels and Halls. Check each item award. ACE has no Give award for the preliminary report.",
    "Water for Ji Ra Ping": "Get the letter from Ji Ra Ping and exchange it for Shin Ro’s key. Unlock the Water Temple chest, recover the bottle and return for the reward. Check for the gambling token.",
}
guide_notes = {
    "Hea Totem Quest": "Base weapon selected at start. The optional living weapon enhancements are separate. Check Hea Temenua credit before using an existing totem.",
    "Frest Greelving's Haunted Mansion": "Proof or selected item exchange only. Part two with the zombie, Old Chronicle and Staff of Nullification is outside this route.",
    "Tumerok Banners Quest": "Select camp, reward and recipient. With a retired token, collect the original bonus. Otherwise craft a reinforced crest banner for the same weapon.",
    "Hieromancer's Armor": "Select tier and color. A full set means all three pieces. Access, vendor availability, combat and crafting can affect success.",
    "The Dark Spiral Quest": "One outcome at a time. This does not cover every allegiance or all optional documents.",
    "Pet Shop Quest": "Four letters and four distinct replies before the token exchange. ACE timer data takes precedence over the guide.",
    "Investigate the Factions": "The full route ends after Jondor copies all three manifestos. Scout tasks and book exchanges also have separate entries. Joining a society is separate.",
    "Fishing": "Pole acquisition only. No trade note payment, fishing or rank progression.",
    "Abandoned Shops Quest": "Only the initial key exchange. No subsequent dungeon clear.",
    "Blightfinger Quest": "Heart carving only. No Blightfinger weapon upgrade.",
    "Bleeargh's Gratitude": "War paint exchange only. Other artifacts and rewards are outside this route.",
    "Composite Weapons Quest": "Selected component only. No final weapon assembly.",
    "Composite Weapons Upgrade": "Handle acquisition or exchange only. No modification of a player’s weapon.",
    "Olthoi Chasm Quest": "A selected note, translation or exchange. No combined run for all notes.",
    "Olthoi Weapons Quest": "Scout note exchange only. No weapon assembly.",
    "Plateau Village Transit": "Optional log book hand-in only. No pennant reward.",
    "Polar Ursuin Kill Task": "The guide lists no minimum. ACE checks level 50.",
    "Repugnant Eater Kill Task": "The guide lists no minimum. ACE checks level 80.",
    "Dire Mattekar Kill Task": "The guide lists no minimum. ACE checks level 20.",
    "Crystalline Killer": "The guide lists 50+. No direct ACE level check on this NPC. Region access may still be restricted.",
    "Corrupted Gravestone Kill Task": "The guide lists 180+. No direct ACE level check found on Slubbley.",
    "Hunting Aun Ralirea": "The Clay Figurine also requires recent personal kill credit. The guide lists 35+ for access to the region.",
    "Arctic Mattekar Kill Task": "Enzo’s ACE level check requires 40 even though the guide lists no minimum.",
    "Grave Rat Kill Task": "The guide describes daylight spawns. Availability may limit the hunt.",
    "Silver Scope Trooper Kill Task": "The guide lists 35+. ACE allows the task at level 30.",
    "Gold Gear Trooper Kill Task": "The guide lists 40+. ACE allows the task at level 30.",
    "Shadowy Pillar Kill Task": "Use the Royal Guard placement in ACE. The latitude in the guide differs.",
    "Frozen Crystal Kill Task": "The guide lists 180+ and gives conflicting counts. ACE requires level 200 and four crystals.",
}
collector_pages = {"Collector", "Wing Collector", "Leather Crafter", "Ivory Crafter", "Black Hill Trophy Smith",
                   "Agent of the Arcanum", "Yi Yo-Jin", "Sanamar Collector", "Feruza ibn Salaq"}
item_pages = {"Pulsating Wisp Heart", "Glowing Wisp Heart", "Sickly Wisp Heart", "Tome of the Elements",
              "Mana and the Elements", "Edicts of the Singularity", "Edicts of the Quiddity"}


def guide_url(heading):
    return ("https://dragonmoonac.com/index.php/" + quote(heading.replace(" ", "_"), safe=":")) if heading else ""


tower_route = ("Ufet, Malus Shreth camp crest, roof and shaft, Yalik’s key, linked doors and pressure plate, "
               "both journals and three boss tassels. Exchange the tassels and Master’s Journal before the Foreman’s Journal. "
               "Requires a Facility Hub Portal Gem, carrying space and sufficient jump range.")


def review(r):
    heading, route = r["guide"], r["quest"]
    note = guide_notes.get(heading, "")
    if r["mode"] == "Tower":
        return "Quest route", tower_route
    if not heading:
        return "Unmatched", "No confirmed guide for this exact exchange. Check the ACE class and turn-in on Quest choices."
    if route in deliveries:
        return "Combined route", deliveries[route]
    if route == "Facility Hub - Blackmire Temple":
        return "Warden proof", ("Show an existing proof or trade a journal for an eligible version. "
                                "The lower-level Band has no accepted higher-tier version. The Bangle grants the same credit.")
    if route.startswith("Facility Hub"):
        return "Warden proof", "Warden inspection only. Some proofs also have a separate quest reward. " + note
    if r["mode"] == "Kill task":
        if r["area"] == "Viridian Rise":
            note = "Start in Viridian Rise. ACE checks level 200 even though the guide lists no minimum."
        if r["area"] == "Vissidal Island":
            note = "This guide includes custom server changes. Start on Vissidal and use ACE spawn and NPC data."
        return "Kill task", f"{r['contact']} • {r['count']} kills and return. " + note
    if heading in item_pages:
        return "Item reference", "The item page identifies the turn-in. It does not establish full coverage of related quests."
    if route.startswith("Tumerok Tokens"):
        return "Alternate route", note
    if heading in collector_pages:
        return "NPC reference", "Exchange reference only. Match by item class and recipient. The page is not a standalone quest."
    if route in ("Hieromancer's Armor - Full Set", "Jondor Torgren - Three Society Manifestos", "Aun Ralirea") or r["item"] == "33930":
        return "Quest route", note
    if heading in deliveries or heading in ("Hidden Entrance Quest", "Water for Ji Ra Ping"):
        return "Single step", "This choice stops at the named hand-in. Select the combined route for the remaining objectives."
    if r["source"]:
        return "Linked exchange", "Complete " + names[r["source"]]["label"] + " when the required item is missing. " + note
    return "Selected outcome", note or "Scope is the listed objective and reward. Optional or alternate branches require separate verification."


def entry_details(r):
    mode = r["mode"]
    if mode == "Tower":
        return "Automated", tower_route
    if r.get("alternate"):
        proof = labels([int(r["alternate"])])
        if r["npc"] == "42126":
            return "Alternate route", ("Show the original if held. At Warden level the low tier is unavailable. "
                                       f"Trade {names[r['source']]['input']} for {proof} to earn the same Warden credit."
                                       + (" The Warden rejects the upper-tier Band." if r["item"] == "27111" else ""))
        return "Alternate route", (f"Use the retired token if held for the weapon and {labels([int(r['bonus'])])}. "
                                   f"Otherwise build {proof} for the same weapon and a Low-Stakes Gambling Token. "
                                   "Bring a Facility Hub Portal Gem for the camp return.")
    if mode == "Bring item":
        if r["quest"].startswith("Facility Hub"):
            return "Item required", "Bring this exact class. The translator only awards it below level 36 and the Warden requires level 45."
        return "Item required", "Bring the original token. The wiki lists it as retired. ACE has a hand-in but no verified source."
    notes = []
    if r["quest"].startswith("Braid Mansion Ruin") and r["item"] == "5190":
        notes.append("This hand-in awards the mansion completion flag.")
    if r["source"]:
        notes.append("If the item is missing, first complete " + names[r["source"]]["label"] + ".")
    if r["area"] and r["npc"] != "9056":
        notes.append("Start in " + r["area"] + ".")
    if r["npc"] == "9056":
        notes.append("Check Lyceum access and War Magic for the chosen reward. May buy a dagger. Crafting can fail.")
    if r["npc"] == "9056" and r["quest"].endswith("Full Set"):
        notes.append("Choose the tier and color before starting.")
    if r["quest"] in deliveries:
        notes.append(deliveries[r["quest"]] + " Bring a Facility Hub Portal Gem for the return.")
    elif r["npc"] == "37610":
        notes.append("Secure the Celestial Hand, Eldrytch Web and Radiant Blood letters, collect the three manifestos and let Jondor copy each uncredited book. Books stay in your pack.")
    elif r["item"] == "33930":
        notes.append("Deliver Larinne’s four letters, take the replies back and exchange the token for the selected pet. A held token skips the deliveries.")
    elif r["npc"] == "37603":
        notes.append("Speak to Jondor and Kousu, get the key from the Large Blight Rat, unlock the chest and return the scepter to Kousu.")
    elif r["npc"] == "37607":
        notes.append("Speak to Jondor and Jawaq, hunt the Blight Lictor and return its head to Jawaq.")
    elif r.get("contacts") and not r["source"]:
        notes.append("Visit " + " → ".join(v[3] for v in visits(r)) + " → " + r["contact"] + ".")
    if r["prerequisite"] == "spoketojondor":
        notes.append("Auto Quest obtains the introduction when missing.")
    elif r["prerequisite"]:
        notes.append("Requires current kill credit for a held trophy.")
    if mode == "Kill task":
        notes.append("Accept, earn " + r["count"] + " kills and return.")
    elif mode == "Trophy hunt":
        notes.append("Hunt for the exact drop, then return. Spawn and drop rates vary.")
    elif mode == "Collection" and "Foundry Portal" in r["access"]:
        notes.append("Hunt the specified statue for its part and return. Bring a Facility Hub Portal Gem.")
    elif mode == "Collection":
        notes.append("Collect the item and return.")
    elif not r.get("contacts") and not r["source"]:
        notes.append("Collect and process the required components in order.")
    if r["access"] and r["quest"] not in deliveries:
        notes.append("Via " + r["access"] + ".")
    if r["quest"].startswith("Facility Hub"):
        notes.append("Show proof to the Warden.")
    return "Automated", " ".join(notes)


if len({r["label"] for r in names.values()}) != len(names):
    raise ValueError("Duplicate picker labels")
reviews = []
for r in sorted(names.values(), key=lambda r: r["label"].lower()):
    category, reason = review(r)
    reviews.append([category, r["label"], "Retail contract" if r["contract"] else
                    ("Community reference" if r["guide"] else "ACE only"), reason.strip(),
                    r["guide"], guide_url(r["guide"]), r["contract"], r["quest"]])

for r in sorted(options, key=lambda r: (r["label"].lower(), int(r["choice"]))):
    quest, mode = r["quest"], r["mode"]
    pair = int(r["npc"]), int(r["item"])
    status, details = entry_details(r)
    groups[quest].add(status)
    if pair[1] and not quest.startswith("Facility Hub") and not quest.endswith("Full Set"):
        mapped[pair].append((status, r["label"]))
        by_item[pair[1]].add(pair[0])
    if status in ("Automated", "Alternate route"):
        acquired.update(ids(r["objectives"]))
    fields = [r["flag"], r["counter"], *r["timers"].split(",")]
    for recipient, item, result, contact in visits(r):
        if item:
            if (recipient, item) not in offers:
                raise ValueError(f"Missing intermediate hand-in on {quest} ({recipient}, {item})")
            mapped[recipient, item].append((status, r["label"]))
            by_item[item].add(recipient)
        if result:
            acquired.add(result)
    if r["item"] == "33930":
        fields.extend(["petshopquestacquired", "petshopquestcounter"])
    if any(npc == 37610 and not given for npc, given, _, _ in visits(r)):
        fields.append("spoketojondor")
    if r["source"]:
        fields.append(names[r["source"]]["flag"])
    conditions = []
    for field in dict.fromkeys(filter(None, fields)):
        ident = field.lower()
        uses[ident].add(r["label"])
        if ident not in flags:
            raise ValueError(f"Unknown flag {field} on {quest}")
        key, seconds, maximum, message = flags[ident]
        conditions.append(key + " (" + interval(seconds, maximum) + ")")
    if r["prerequisite"] and r["prerequisite"] not in fields:
        requirements[r["prerequisite"].lower()].add(r["label"])
        conditions.append("Needs " + r["prerequisite"])
    level = r["level"] + ("-" + r["maximum"] if r["maximum"] != "0" else "+")
    given = r["input"] + (f" #{pair[1]}" if pair[1] else "")
    reward = r["reward"] + (" #" + r["result"] if int(r["result"]) else "")
    if r.get("alternate") and r.get("bonus"):
        reward = f"{labels([int(r['result'])])}. Special Token only with the original item."
    if mode == "Tower":
        given = "Collect the crest, both journals and three tassels"
        reward = "Quest credit, Periapt of Endless Sight, Shagraka, Cowl of the Sand and journal rewards"
    routes.append([status, r["label"], mode, level, r["contact"], given, reward, details,
                   ", ".join(conditions), labels(ids(r["targets"])), r["guide"], guide_url(r["guide"]), r["contract"], quest])


# Catch stale hand-in classes and object names even when the UI still builds.
for route in options:
    input_id, npc = int(route["item"]), int(route["npc"])
    if ids(route["targets"]) - objects.keys():
        raise ValueError(f"Missing target for {route['quest']}")
    if route.get("alternate"):
        if route["mode"] == "Bring item":
            raise ValueError("Alternate item has no acquisition route")
        alt = int(route["alternate"])
        if npc == 42126:
            if not all(proofs.get((npc, proof)) == int(route["level"]) for proof in (input_id, alt)):
                raise ValueError("Check the Blackmire proof level in a fresh AutoQuestCoverage.sql export")
            source = names[route["source"]]
            if translations.get(int(source["item"])) != alt:
                raise ValueError("The Blackmire translator no longer produces this alternate proof")
        else:
            weapon, bonus = int(route["result"]), int(route["bonus"])
            if not {weapon, bonus} <= offers[npc, input_id][2] or not {weapon, 44715} <= offers[npc, alt][2] or bonus in offers[npc, alt][2]:
                raise ValueError(f"Unexpected token or crest reward for {npc}, {input_id}")
    if route["mode"] == "Tower":
        if 25957 not in generators[25977] or 25981 not in generators[25957]:
            raise ValueError("The tower crest source changed")
        for item, boss in [(25958, 25968), (25959, 25969), (25960, 25967)]:
            if boss not in drops[item]:
                raise ValueError(f"Missing tower tassel {item}")
    if route["quest"] in deliveries or route["mode"] == "Tower":
        # The same speaker can give the same reply for several different
        # items. Check every exchange against the exact input/output pair.
        steps = [*visits(route), (npc, input_id, int(route["result"]), route["contact"])]
        for speaker, item, award, contact in steps:
            if title(speaker).strip() != contact:
                raise ValueError(f"Unexpected speaker on {route['quest']} (#{speaker})")
            if not item:
                continue
            exchange = offers.get((speaker, item))
            # The cowl and trade notes come from named event tables (action 67).
            event = route["mode"] == "Tower" and item in (25959, 25980)
            if event and (not events[item] or any(award not in branch for branch in events[item])):
                raise ValueError(f"Missing guaranteed event payout for {item}. Refresh the ACE export.")
            if not exchange or 10 not in exchange[1] or (67 not in exchange[1] if event else award and award not in exchange[2]):
                raise ValueError(f"Unconfirmed hand-in on {route['quest']} ({speaker}, {item}, {award})")
    if not input_id or route["quest"].endswith("Full Set"):
        continue
    if title(input_id) != route["input"]:
        raise ValueError(f"Unexpected input name for {route['quest']} (#{input_id})")
    if (npc, input_id) in mapped and (npc, input_id) not in offers:
        raise ValueError(f"Missing ACE hand-in for {route['quest']} (#{input_id})")


def flag_reason(flag):
    links = refs[flag]
    owners = set().union(*links.values())
    actions = set().union(*(logic[obj] for obj in owners))
    if uses.get(flag):
        return "Mapped", "Active route", "Used by " + ", ".join(sorted(uses[flag]))
    if requirements.get(flag):
        return "Prerequisite", "Gate only", "Checked by " + ", ".join(sorted(requirements[flag])) + ". No standalone route for the prerequisite."
    if flag == "storageboxpickup":
        return "Unsupported", "Building", "No verified entrance to a storage box. The three tested placements failed the building approach check."
    if not owners:
        return "Unresolved", "No direct reference", "No matching property or quest action in this export. Needs a script, legacy or shard-specific source."
    if any(x in links for x in ("p45", "p49", "p50")):
        if not links.get("a70"):
            return "Unsupported", "Kill credit", "Kill credit is defined. No verified assignment, quota and reward loop for this counter."
        if any(len(tasks[obj]) > 1 for obj in links["a70"]):
            return "Unsupported", "Shared quest giver", "This NPC manages several counters. Acceptance order and reward branches need separate verification."
        return "Unsupported", "Kill task", "Missing a verified combination of quest giver, reachable hunting area and reward dialogue."
    if "p37" in links:
        return "Unsupported", "Access gate", "Restricts access or use. The unlock and the route beyond it have not been verified together."
    if "p33" in links:
        sources = links["p33"]
        if any(drops[z] for z in sources):
            return "Unsupported", "Loot", "A drop is referenced. A reachable spawn, drop eligibility and the subsequent quest steps still need verification."
        if any(generators[z] for z in sources):
            return "Unsupported", "Generated item", "A generator is linked. Container, respawn conditions and access to the pickup are unverified."
        if any(objects[z][2] for z in sources):
            return "Unsupported", "Placed object", "The object has a placement. No validated route through its access conditions and subsequent objectives."
        return "Unsupported", "Item flag", "An object carries this flag. Its acquisition and next interaction are not mapped."
    if actions & {58, 59, 60, 61}:
        return "Unsupported", "Fellowship logic", "A linked script checks fellowship state. Group requirements and individual credit have not been traced."
    if any(props[obj].get(34) for obj in owners) or 51 in actions:
        return "Unsupported", "Event logic", "A linked object uses an event. Activation, timing and completion conditions need verification."
    if not any(objects[z][2] for z in owners):
        return "Unsupported", "Indirect source", "No fixed placement for a linked object. Check spawns, quest-generated items and instance access."
    if not any(x in links for x in ("a22", "a20", "a33", "a70", "a81", "a85")):
        return "Unsupported", "State check", "References check or change state. A verified way to earn this flag is missing."
    return "Unsupported", "NPC or script", "A state change is scripted. No complete validated sequence from acceptance through the final award."


tasks = defaultdict(set)
for flag, fields in refs.items():
    if any(key in fields for key in ("p45", "p49", "p50")):
        for obj in fields["a70"]:
            tasks[obj].add(flag)

for flag, (key, delay, cap, description) in flags.items():
    status, kind, why = flag_reason(flag)
    owners = set().union(*refs[flag].values())
    flag_rows.append([status, key, description, kind, why, interval(delay, cap), delay, cap, labels(owners)])


def trade_reason(npc, item, branches, actions, results, chance):
    matches = mapped.get((npc, item))
    if matches:
        status = "Automated" if any(x == "Automated" for x, _ in matches) else "Item required"
        if status == "Item required" and any(x == "Alternate route" for x, _ in matches):
            return status, "Retired token", ("The Special Token requires the original item. For the weapon, "
                                             "Auto Quest can use a reinforced crest banner at the same recruiter.")
        kind = "Selectable" if (npc, item) in selected_pairs else "Route step"
        return status, kind, ", ".join(sorted({q for _, q in matches}))
    if (npc, item) == (35462, 35407):
        return "Unsupported", "Dungeon", "No verified walk from the cave entrance to Captain Burnja for the Board with Nails."
    if (npc, item) == (16892, 19218):
        return "Unsupported", "Branch mismatch", "The researcher checks GearMosswartGiven@2 for the Reedshark gear, while the outcome is keyed to GearReedsharkGiven. The tinkerer statue exchange is available."
    if results == {item} and not actions & {2, 22, 49, 62}:
        return "Unresolved", "Return", "This branch gives back the offered class. No separate award confirmed."
    if npc in {5122, 8229, 24574}:
        return "Unsupported", "Building", "The DAT route test could not verify an entrance to this NPC."
    if item == 42111 and npc == 42601:
        return "Unsupported", "Building", "No tested approach to a storage box passed the building check."
    if item == 25894 and npc == 12050:
        return "Unsupported", "Dungeon", "A complete entrance and patrol route in Ishaq's Cellar has not been confirmed."
    if not objects[npc][2] or props[npc].get(34):
        return "Unsupported", "NPC availability", "No fixed placement or an event controls this NPC. Availability and path are unverified."
    if item in (273, 20630) or "Trade Note" in title(item):
        return "Unsupported", "Payment", "Currency or trade note. No spending rule and exact cost check for this exchange."
    if branches != 1 or chance != 1:
        return "Unsupported", "Branching exchange", "Multiple or probabilistic give branches. Actual reward and failure paths need verification."
    if actions & {21, 30, 36, 51, 58, 59, 67, 80, 82}:
        return "Unsupported", "Script condition", "Checks state or transfers control. Trace the conditional award and possible rejection before automating."
    if not results and not actions & {2, 20, 22, 33, 49, 62, 70, 119}:
        return "Unresolved", "No direct award", "No direct item, experience or quest award identified. This may be a response or a step in another quest."
    if item in by_item:
        return "Unsupported", "Alternate recipient", "Another route uses this input. This recipient and exact outcome are not selectable."
    if not (item in acquired or objects.get(item, (0, "", False))[2] or drops[item] or generators[item]):
        return "Unsupported", "Acquisition", "No mapped source or direct placement, drop or generator in the export. Check crafting and earlier rewards."
    if props[item].get(37) or props[item].get(34):
        return "Unsupported", "Item access", "An event or restriction controls the input. No verified unlock path."
    if 10 not in actions:
        return "Unsupported", "Award verification", "No direct NPC tell. The exchange needs another reliable completion signal."
    if len(results) > 1:
        return "Unsupported", "Multiple rewards", "Multiple direct awards. Receipt and inventory checks for the full set are unverified."
    return "Unsupported", "Route needed", "No tested combination of item source, NPC approach and confirmation for this exchange."


for (npc, item), row in offers.items():
    branches, actions, results, chance = row
    status, kind, why = trade_reason(npc, item, *row)
    trades.append([status, labels([npc]), labels([item]), labels(results), kind, why,
                   str(branches), labels(drops[item]), labels(generators[item])])


# Routes count choices independently. Warden inspections are not Give emotes.
sections = [
    ("Quest choices", "routes", ["Status", "Quest", "Method", "Level", "NPC", "Item / selection",
     "Reward", "Requirements and steps", "Server flags", "Targets", "Wiki title", "Guide URL", "Retail contract ID", "Original name"], routes,
     "Alternate routes provide the same Warden credit or weapon. Special Tokens require the retired input. Each choice covers its named outcome. See Wiki review for larger quest chains and optional steps. Automated means the acquisition and turn-in logic is implemented, subject to the listed requirements, travel access, supplies and server rules. It does not certify a successful live run. The number after # is the ACE class ID."),
    ("Quest flags", "flags", ["Status", "Flag", "ACE description", "Group", "Route or blocker",
     "Timer", "Seconds", "Max solves", "Direct references"], flag_rows,
     "Each ACE quest record is a flag. Several flags can belong to one quest. A mapped flag can track a pickup, objective or reward. Prerequisite flags are checked only. References include string properties and quest actions. Unresolved records have no direct link in this export."),
    ("NPC exchanges", "exchanges", ["Status", "Recipient", "Input", "Direct rewards", "Group",
     "Route or blocker", "Branches", "Possible loot sources", "Generators"], trades,
     "One row per recipient and input class in ACE Give emotes. Includes duplicate collectors, rejections and intermediate steps. Includes selectable hand-ins and recorded intermediate steps. Direct rewards are possible outcomes, including returned items. Conditional awards may occur in later script branches."),
    ("Wiki review", "wiki", ["Scope", "Picker entry", "Reference", "What this route covers", "Wiki title",
     "Guide URL", "Retail contract ID", "Original name"], reviews,
     "One row per picker entry. Contract names come from the retail DAT. Other names use community guides or ACE item and NPC records. The wiki mirror includes custom server edits. ACE requirements and actual server replies take priority. A guide match is not proof of live completion."),
]
summary = {
    "guides": len({r["guide"] for r in names.values() if r["guide"]}),
    "linked": sum(bool(r["guide"]) for r in names.values()),
    "contracts": len({r["contract"] for r in names.values() if r["contract"]}),
    "quests": len(groups), "automatic": sum(bool({"Automated", "Alternate route"} & v) for v in groups.values()),
    "alternates": sum(r[0] == "Alternate route" for r in routes),
    "allChoices": sum(v == {"Automated"} for v in groups.values()),
    "choices": len(routes), "autoChoices": sum(r[0] == "Automated" for r in routes),
    "itemChoices": sum(r[0] == "Item required" for r in routes),
    "partial": sum(r[0] == "Partial" for r in routes),
}
data = {"sections": [], "summary": summary}
for label, filename, header, rows, info in sections:
    counts = dict(Counter(row[0] for row in rows))
    print(label, len(rows), counts)
    data["sections"].append(dict(label=label, header=header, rows=rows, info=info, counts=counts))
    with (args.output / (filename + ".csv")).open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(header)
        for row in rows:
            writer.writerow(["'" + v if v.lstrip().startswith(("=", "+", "@", "-")) and
                             not v.lstrip("-").isdigit() else v for v in row])
print(summary)
template = Path(__file__).with_suffix(".html").read_text(encoding="utf-8")
payload = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
(args.output / "index.html").write_text(template.replace("<!--DATA-->", payload), encoding="utf-8")
