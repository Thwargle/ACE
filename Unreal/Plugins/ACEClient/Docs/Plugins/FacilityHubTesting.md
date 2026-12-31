# Facility Hub test checklist

The December 31 Coldeve session confirmed **12 of 22 Warden rewards** across several development builds based on v190. Five quests finished in a single run. Seven needed restarts during fixes and still need a clean run on a character without credit. The session ended in the Mite Maze before the staff pickup. Nine quests remain untried.

These results cover one selected proof per Warden. Auto Quest 0.2.0 handled quest decisions. The first nine rewards used UCM 0.7.6. The last three used the 0.7.7 script. The client changes require a build from this revision. Updating UCM alone provides the weapon ranking change.

## Live runs

| Assignment | Selected proof (item class) | Result | What to check |
| --- | --- | --- | --- |
| Dagger of Tikola | Dagger of Tikola (5017) | Resumed | Raxanza, key, jumps and three switches. Verify the distant door when it loads. |
| Glenden Wood Dungeon | Platemail Hauberk of the Ogre (42121) | Resumed | Keys 1248, 1249 and 1250 in order. Close loot before travel. |
| Ice Tachi | Ice Tachi (1435) | One run | Return after looting. |
| Baron's Amulet of Life Giving | Baron's Amulet of Life Giving (7886) | One run | Colier keys, shaft lever, drop and chest. |
| Green Mire Grave | Green Mire Yoroi Cuirass (38044) | Resumed | Recover at the ledge, unlock chests and exchange at Hiro Ishigame. |
| Superior Helmet & Fiery Shield | Superior Helmet (1518) | One run | Show the selected helmet. |
| Lilitha's Lost Bow | Lilitha's Bow (38050) | Resumed | Gap landings, stairs, loose broken bow and Eldrista repair. |
| Tibri's Fire Spear | Tibri's Fire Spear (3645) | One run | Pick up the spear and return. |
| Trothyr's Rest | Trothyr's War Hammer (2018) | Resumed | Buy the key, exit the shop, cross the pit and return. |
| Fledgemaster's Tusk | Ruschk Hunter Leggings (29050) | Resumed | Use the trained weapon, loot the tusk and visit Seneschal Dalmour. |
| Mace of the Explorer | Mace of the Explorer (8363) | Resumed | Collect both parts, combine after pickup and visit Olivier Rognath. |
| Mi Krau-Li's Jitte | Mi Krau-Li's Jitte (7770) | One run | Keep the mage casting with melee rewards in the pack. |
| Branith's Stolen Possessions | Branith's Staff (2031) | Stopped by request | Resume in the Mite Maze and verify pickup and credit. |
| Frest Greelving's Haunted Mansion | Ornate Nekode (42207) | Pending | |
| Mountain Sewer | Ancient Arbalest (42210) | Pending | |
| Acid Axe | Acid Axe (1439) | Pending | |
| Fiery Weapons | Quarter Staff of Fire (1481) | Pending | |
| Jacob's Axe | Axe Head Helm (31363) | Pending | |
| Crown of Bone | Crown of Bone (26004) | Pending | |
| Dryreach Rescue | Dansha-Ki's Ring (7300) | Pending | |
| Hammer of Lightning | Hammer of Lightning (1436) | Pending | |
| Blackmire Lore | Elysa's Wondrous Orb (27116) | Pending | |

## Reproduce and report

1. Use a character who meets the [level and travel requirements](AutoQuest.md#facility-hub). Refresh timers and check for prior Warden credit, proof items or intermediate ingredients. Bring a Facility Hub Portal Gem, supplies, pack space and pyreals for the shop.
2. Stop other automation. Select the Facility Hub entry and the proof above, enable portal gems and press **Complete** once. Count a clean run only if Auto Quest acquires the proof from scratch and reports **Reward confirmed by Warden** without assistance. Record restarts, existing items and manual actions separately.
3. For a stall, record the client revision, plugin versions, quest, selected proof, current step, cell and last server response. Development builds accept `-TraceAutoQuest` for movement, jump, equipment and interaction details. Share only relevant lines after removing personal data.
4. For a repeatable failure, add the smallest case that reproduces the observation. Include the server reply or the absence of one. A successful lever use still needs an open door. A lost reply must never repeat a combine.

## Automated checks

Run these groups in the editor's Automation window. For command-line runs, supply `-RetailDatDir` pointing to the local retail DAT folder. The shop and jump fixtures skip their map checks if `client_cell_1.dat` is missing.

| Group | Coverage |
| --- | --- |
| `ACE.Plugins.AutoQuest` | Sequences, eligibility, route planning, shop exit, Trothyr jumps and UCM combat policy |
| `ACE.Plugins.RouteAndTellRequests` | Interaction distance, switch identity, door confirmation and busy combine handling |
| `ACE.RetailParity.PortalDrops` | Indoor arrival at the key shop |
| `ACE.Plugins.Catalog` | Official legacy Auto Quest upgrade and package handling |
| `ACE.Launcher.ResponsiveUI` and `ACE.RetailParity.MissingDatLogin` | First layout at three viewport sizes and setup without DATs |
