# Auto Quest

For Facility Hub resume and blocked corpse recovery, update to **client v193 or later** first. On the login screen, open **Plugin Manager** and install or update **Auto Quest 0.2.4** and the official **UCM 0.7.8** or later. Enable both under **Installed**. Click the parchment and quill icon with the teal checkmark on the plugin bar to open Auto Quest. Enabling Auto Quest does not start UCM.

**Version support.** Client v191 runs individual quests and reads the primary search route from Plugin Manager. Auto Quest 0.2.2 includes the expanded Aun Ralirea search. Client v192 also reads ordered runs and additional search areas from the package. Installing a plugin alone on v191 cannot enable those two features.

Once the client supports these features, Plugin Manager can update the run names and order, proof choices, search routes, conversation and item requirements, lever sequences, key mappings, travel links and Lua step planner. The client provides the picker, world and inventory observations, pathfinding, action checks and UCM integration.

Equip your character, bring supplies and stop other automation. Start outdoors, in the Town Network or in the Facility Hub. Search by quest, NPC, monster, item, reward, item class ID or mapped collection site. Choose the quest and, when prompted, search for and select a specific turn-in before pressing **Complete**. Both choices stay locked until the run stops. Use **Stop** in Auto Quest or UCM to cancel. Closing the panel leaves the quest running.

Auto Quest uses UCM's combat, recovery, navigation and looting. Quest settings apply only during the run. The saved route, follow target, meta and loot profile stay intact. A run also stops on death, logout, character change, script error, failed navigation or an unconfirmed handoff.

UCM 0.7.7 gives trained attack skills priority over damage bonuses in automatic mode. This keeps a mage from switching to a newly collected melee quest weapon just because it has a useful damage type. Explicit weapon choices still take priority. The updated client also respects a fixed magic, melee or missile setting during quest combat.

## Rare drops

Auto Quest checks fresh kills for rares even when normal looting is off or your loot profile would skip the item. It verifies the corpse belongs to your character, picks up the rare first and waits for it to appear in a pack or merge into an existing stack. This includes the last kill before turn-in. Ordinary drops still follow the quest's rules.

Leave room in your packs. If Auto Quest detects a rare but cannot confirm the pickup within 45 seconds, it stops and asks you to check the corpse and your pack space. It never drops or salvages an item to make room.

## Supported ACE quests

The preview has 493 searchable entries and 696 choices. Of these, 679 have a direct route and 17 can use an alternative to earn the same Warden credit or weapon. An original token is still required for the Special Token bonus. The coverage report separates those cases and lists the server flags. Counts describe implemented routes and offline checks. They do not establish live completion on a particular shard.

### Finding a quest

Search by the retail contract title, wiki page, previous Auto Quest name, NPC or objective. For example, **Drudge Hideout** and **Alfrin's Stolen Supplies** find the same combined route. A suffix identifies a particular reward, hand-in or puzzle stage. A single quest can have multiple entries. For Facility Hub, the selected outcome is showing the proof to the Warden. A separate reward from the original quest giver can require a different route.

The local report’s **Wiki review** tab links 480 entries to 149 pages, including NPC and item references. It identifies 30 distinct matching titles from the retail DAT contract table. Community page headings fill gaps where a retail contract is unavailable. The remaining 13 exchanges keep their ACE names. The [community wiki mirror](https://dragonmoonac.com/index.php/Quests_by_Event) includes server-specific changes. The client uses ACE requirements and live replies when they differ from the guide. No wiki connection is required to play.

### Linked errands and reward choices

- **Yaraq** has separate errands for Ahyara and Nasun ibn Tifar. Deliver the selected letter through the other sender to Mara al-Luq and return her reply. Identically named letters stay separate. Mindorla also has a letter delivery.
- **Pet Shop** has four entries. Choose the Armoredillo Egg, Baby Drudge Crate, Baby Thrungus Crate or Ursuin Cub Kennel before starting. Larinne issues four letters. Auto Quest collects the replies, returns them to her and trades the token for that pet. A token already in a pack skips the errands. Keep room for all four letters. If a run stops, refresh timers before resuming so replies already submitted count.
- **Banderling backpacks** start from the matching scalp, exchange it for a token and return the token to the Collector. **Jilsaya’s Key** starts with a Drudge Charm for Sarqah. **Celcynd's Ring** can be returned to Brentsella or Mindorla. Both recipients use the same reward timer.
- **Foundries** have separate entries for experience and miniature statues. The Mannikin, Effigy, Mammet and Colossus portals have no minimum level in this ACE export. Check your combat ability before entering. The drop is random. The pickup timer applies across rewards for the same part. The Reedshark gear has only a statue option because the researcher's condition and outcome disagree.
- **Trade-ins for XP** consume the listed item, including an eligible copy already in your pack. Keep equipment you want to save out of the trade by equipping or retaining it. Separate choices keep the original equipment instead.
- **Jondor Torgren** starts with the Blight Spirit hunt if you need the Celestial Hand letter. The other scouts need the Scepter of Menilesh from the locked crypt chest and the Blight Lictor's Head. Auto Quest collects the key, obtains the letters, trades them for the three manifestos and returns the books to Jondor for copying. He gives the books back. Auto Quest uses his three separate credits to skip books he has already copied. Refresh timers when resuming. You can also pick a single scout task or one of the three books. A book selection obtains its own letter if needed and stops as soon as you receive the book.

### New collection and exchange routes

- **Braid Mansion Ruin** collects the six loose items and opens two chests for Bai Den's Gem and Lou Ka's Yaoji. It delivers the Yaoji last for the mansion flag. [Lou Ka's Stolen Items](https://dragonmoonac.com/index.php/Lou_Ka%27s_Stolen_Items)
- **Water for Ji Ra Ping** delivers the letter, takes Shin Ro’s key to the Water Temple, opens the matching chest and returns the bottle. It checks the NPC response and gambling token. The key-only choice stops before entering the temple. [Water for Ji Ra Ping](https://dragonmoonac.com/index.php/Water_for_Ji_Ra_Ping)
- **Hidden Entrance Quest** has a level 80 route for all ten item rewards. It checks for blueprints or current pickup credit before traveling to the fortress. It skips Ydnew’s optional opening conversation, which can resolve an unrelated Antius objective. It gathers reports 2 through 11 in dungeon order and checks each reward when handing them in. The preliminary report has no ACE Give reward. [Hidden Entrance Quest](https://dragonmoonac.com/index.php/Hidden_Entrance_Quest)
- **Drudge Hideout** collects three bags of seed and hunts the Drudge Robber Baron. **Farmer Kao's Plea for Help** recovers the four missing farm items and hunts Fazenda Terror. Both deliver the boss head last. Choose a named item or **Head only** for a shorter trip. [Alfrin's Stolen Supplies](https://dragonmoonac.com/index.php/Alfrin%27s_Stolen_Supplies) and [Farmer Kao's Plea for Help](https://dragonmoonac.com/index.php/Farmer_Kao%27s_Plea_for_Help)
- **Item recovery** includes Ishaq's Lost Key, the Royal Guard's scout note, major Sparking and Stinging stones, the Castle Pietrus and Tumerok books, and translations for recovered texts.
- **Crafting and trophies** include Leather Crafter armor, wing and spine rewards, crystal and Mnemosyne ammunition, golem hearts, Ruined Amulets, Belinda's weapon and armor upgrades, rare hides, masks and collector bounties. Check the selected input and reward before starting. A matching item already in your packs can be traded immediately.
- **Blackmire translations** cover six inputs. Aun Laokhe gives one reward at levels 1 through 35 and another at 36 and above. The two items can have the same name. Only the exact classes the Warden accepts can be used for the Facility Hub.

| Quest | Contact | Objective | Minimum level |
| --- | --- | --- | --- |
| Arctic Mattekar | Enzo Ilario | 25 kills | 40 |
| Aun Ralirea | Hea Arantah | Hunt Aun Ralirea, loot the Clay Figurine and give it to Hea Arantah | 1 |
| Desert Cactus | Sir Unell bin Rakke | 6 kills | 180 |
| Hea Windreave | Susana du Loc | 25 kills | 1 |
| Littoral Siraluun | Rico Cellini | 25 kills | 1 |
| Plate Armoredillo | Saqr | 25 kills | 1 |

### Additional outdoor hunts

The last column lists any extra starting condition. The minimum level is the quest gate in ACE. Some areas have separate entry restrictions. Check that your character can survive the hunt before you start.

| Quest | Contact | Kills | Minimum level | Start condition |
| --- | --- | ---: | ---: | --- |
| Benek Niffis | Colista Fluress | 50 | 1 | Vissidal Island |
| Blight Spirit | Candrus Steady-Hand | 8 | 1 | Visits Jondor Torgren if the introduction is missing |
| Blood Shreth | San Ming | 10 | 1 |  |
| Bronze Gauntlet Trooper | Lieutenant Grenlin | 25 | 30 |  |
| Copper Cog Trooper | Lieutenant Zin | 25 | 30 |  |
| Corrupted Gravestone | Slubbley | 6 | 1 |  |
| Crystalline Wisps | Oorjit | 100 | 1 |  |
| Deathcap Thrungus | Jiang Li | 25 | 1 |  |
| Devourer Margul | Umbral Guard | 15 | 1 |  |
| Dire Mattekar | Fergal the Dire | 10 | 20 |  |
| Ebon Gromnie | Afra bint Abbas | 25 | 1 |  |
| Elemental Hunt | Zahir | 25 | 1 |  |
| Empowered Wisps | Tillahan | 3 | 180 |  |
| Floeshark | Ryuichi Tai | 50 | 1 |  |
| Frozen Crystal | Boone | 4 | 200 |  |
| Frozen Dread | Kumiko | 10 | 200 |  |
| Frozen Wights | Leilah | 20 | 200 |  |
| Gold Gear Trooper | Sir Stavitor | 25 | 30 |  |
| Golem Samurai | Lieutenant Aurin | 5 | 200 |  |
| Grave Rat | Lo Shoen | 100 | 100 |  |
| Graveyard Dreads | Aethelswith | 10 | 100 |  |
| Graveyard Wights | Gadi | 30 | 1 |  |
| Graveyard Wisps | Renata | 5 | 1 |  |
| Grievver Shredder | Royal Guard | 15 | 1 |  |
| Iron Blade Trooper | Lieutenant Micham | 25 | 30 |  |
| Iron Spined Chittick | Aidene | 50 | 1 |  |
| K'nath An'dras | Nona | 25 | 1 |  |
| Kilif Zefir | Hadiya bint Anan | 35 | 1 |  |
| Mosswart Townsfolk | Corporal Massein | 40 | 1 |  |
| Mucky Moarsman | Algar Oreksun | 50 | 1 | Vissidal Island |
| Neftet Armoredillos | Dame Tularin | 30 | 200 |  |
| Neftet Golems | Sir Ibreh bin Kassim | 15 | 200 |  |
| Neftet Mu-miyah | Sir Adarl | 30 | 200 |  |
| Neftet Reedsharks | Sir Hassim bin Tamarek | 30 | 200 |  |
| Panumbris Shadow | Royal Guard | 25 | 1 |  |
| Paradox-touched Olthoi Grubs | Alicia Swiftblade | 50 | 1 |  |
| Paradox-touched Olthoi Nymphs | Tomihino | 50 | 1 |  |
| Polar Ursuin | Mariabella Varanese | 25 | 50 |  |
| Polardillo | Alessandro Mardor | 10 | 1 |  |
| Pyre Skeletons | Yoite | 30 | 1 |  |
| Rare Rynthids and Aspects | Hernd | 1 | 180 |  |
| Remoran Sea Raptor | Peng-Ya | 50 | 1 | Vissidal Island |
| Repugnant Eater | Xun Yu | 50 | 80 |  |
| Rynthid Crystal | Lohrn | 6 | 180 |  |
| Rynthid Minions | Marcus | 25 | 180 |  |
| Rynthid Rager | Ranulf | 15 | 180 |  |
| Rynthid Rifts | Rhys | 10 | 180 |  |
| Rynthid Slayer | Sylvanus | 15 | 180 |  |
| Rynthid Sorcerers | Wido | 15 | 180 |  |
| Sarcophagus | Sergeant Freng | 4 | 200 |  |
| Shadow Flyer | Umbral Guard | 15 | 1 |  |
| Shadow-touched Virindi Paradox | Guard Li | 75 | 100 |  |
| Shadow-touched Virindi Quidiox | Guard Alfric | 75 | 100 |  |
| Shadowy Pillar | Royal Guard | 4 | 180 |  |
| Shallows Gorger | Dayla Bint Kazm | 50 | 1 | Vissidal Island |
| Silver Scope Trooper | Lieutenant Faen | 25 | 30 |  |
| Spectral Archer | Sergeant Trebuus | 15 | 200 |  |
| Spectral Bloodmages and Voidmages | Lord Eorlinde | 5 | 200 |  |
| Spectral Bushi | Corporal Irashi | 10 | 200 |  |
| Spectral Claws and Blades | Griffon | 10 | 200 |  |
| Spectral Minion | Aun Kirtal | 15 | 200 |  |
| Spectral Nanjou Shou-jen | Hanamoto Aki'ko | 5 | 200 |  |
| Spectral Samurai | Lieutenant Takamaki | 10 | 200 |  |
| Tumerok Gladiator | Lieutenant Rothe | 25 | 1 | |
| Small Fledgling Mukkir | Royal Guard | 15 | 1 | |
| Tusker Guards | Shoichi | 500 | 1 | |
| Viamontian Man-at-Arms | Robert Gutsmasher | 50 | 1 |  |
| Viridian Rise A'nekshen | Brellegia | 10 | 200 | Viridian Rise |
| Viridian Rise Wasps | Aangesilus | 10 | 200 | Viridian Rise |
| Viridian Rise Zefirs | Swift | 10 | 200 | Viridian Rise |
| Virindi Paradox | Guard Taziq | 75 | 100 |  |
| Virindi Quidiox | Guard Q'alia | 75 | 100 |  |
| Void Lord | Royal Guard | 15 | 1 |  |
| Voracious Eater | Aun Ruperea | 50 | 1 |  |

### Trophy hunts and item recovery

Choose the reward before pressing **Complete**. If the required item is already in a pack, Auto Quest skips the hunt. A kill by itself gives no credit for a missing item. Drops can take several attempts.

| Search for | Contact | Objective |
| --- | --- | --- |
| Ivory Crafter | Ivory Crafter | Collect a trophy or exchange the Ice Tachi or Acid Axe for experience. |
| Mask Making | Janda Sulifiya | Choose one of 14 masks and hats. Hunt for the matching trophy. |
| Horn Shaping | Yuan Hanzu | Recover a Fire Auroch Horn or Great Mattekar Horn. |
| Celcynd's Ring | Celcynd the Dour | At level 40, get the key and recover Brentsella's letter from the second chest in the Old Warehouse. |
| Burun History | Ydnew | Choose a single report by reward or all ten at level 80. The Hidden Entrance has no level gate. The Underway, Tunnels and Halls require levels 40, 60 and 80. |
| Deep Places | Xavier, Royal Guard | Choose a note from one of five levels of the Olthoi Chasm. Entry requires levels 20, 40, 60, 80 and 100 respectively. |
| The Dark Spiral | Lieutenant Allandal | At level 126, recover the book and exchange it for the Shield of the Strathelar Elite. |
| Mosswart Exodus | Bleeargh, Mosswart Swamp Lord | At level 40, collect Mosswart War Paint in the Watery Grotto. |
| Ancient Caves | Yuan Hanzu | At level 40, retrieve the bone for a Fine, Superb or Exquisite Bone Handle. |

For dungeon trips, enable portal gems and carry a Facility Hub Portal Gem for the return. Each numbered note or report is a separate exchange with its own pickup timer. When several notes share a name, Auto Quest uses their item IDs to choose the right one. If several portals are required, it checks the arrival location before moving on.

### Facility Hub

See the [Facility Hub test checklist](FacilityHubTesting.md) for the proof tested at each Warden, which routes needed restarts and how to reproduce the checks.

For a new run, select **All Facility Hub Quests in Order** and press **Complete** once. Auto Quest works through 22 assignments in ascending level order. It uses an accepted proof already in your pack when possible and otherwise follows the package's preferred proof route.

**Resuming a run.** Open Auto Quest on the same character and server. If you have some of the 22 Warden rewards, the panel shows the count and the first unfinished assignment. It selects the partial run for you unless you already chose another quest. Press **Resume** to continue. Rewards earned individually or out of order also count. Auto Quest plans from your current position and inventory and checks requirements before each assignment. It stops on a blocked step or when you press **Stop**.

Auto Quest remembers confirmed rewards on this computer. **Refresh timers** also checks server history when available. If neither source has a record, start the series with **Complete**. Auto Quest can learn about past rewards as it visits each Warden. A Warden must confirm prior completion before Auto Quest skips that assignment. Unlocking an entrance or carrying a proof alone never grants credit.

For an individual assignment, select the Warden by quest name. Where several proofs are accepted, choose one before starting. The number in parentheses identifies the ACE item class, including differences between identically named pieces of Elysa's jewelry. The Warden inspects the proof and leaves it in your pack. Each Warden gives the reward once.

| Warden | Minimum level | Accepted proofs |
| --- | ---: | --- |
| Castle of Baron Nuvillus | 40 | Crown of Bone |
| Suntik | 35 | Acid Axe |
| Banderling Camp | 35 | Quarter Staff of Fire |
| Colier | 15 | Baron's Amulet of Life Giving |
| Blackmire Temple | 45 | Elysa's Bangle, Elysa's Wristlet, Elysa's Pendant, Elysa's Band, Elysa's Boon, Elysa's Wondrous Orb |
| Mite Maze | 30 | Branith's Staff, Branith's Shirt, Mite Queen's Staff |
| Dryreach | 40 | Dansha-Ki's Ring |
| Fledgemaster's Camp | 25 | Ruschk Hunter Leggings |
| Folthid Estate | 10 | Dull Dagger, Dagger of Tikola |
| Glenden Wood | 10 | Platemail Hauberk of the Ogre |
| Green Mire Grave | 15 | Green Mire Yoroi Cuirass, Green Mire Yari |
| Bellig Tower | 40 | Hammer of Lightning |
| Haunted Mansion | 30 | Ornate Nekode, Silver Atlatl, Tetsubo Slugger |
| Mosswart Camp | 10 | Ice Tachi |
| Skeleton Fort | 35 | Axe Head Helm |
| Hunter's Leap | 20 | Lilitha's Bow |
| Eastham | 25 | Mace of the Explorer |
| Catacombs | 25 | Mi Krau-Li's Jitte |
| Mountain Sewer | 30 | Ancient Arbalest |
| Halls of Helm | 15 | Fiery Shield, Superior Helmet |
| Dangerous Catacombs | 20 | Tibri's Fire Spear |
| Trothyr's Rest | 20 | Trothyr's War Hammer, Trothyr's Shield |

Auto Quest checks your packs before travelling. If you have the selected proof, it goes straight to the Warden. Otherwise it plans the collection and any intermediate exchanges first. For example, Eastham needs the mace head and shaft from different dungeons. Auto Quest combines them, takes the weapon to Olivier Rognath and brings the Mace of the Explorer to the Warden.

For Colier, Auto Quest hunts the Banderling Raider Guardian for the Small Rusted Key and the Heavy Drudge Prowler for the Cell Key before entering the mine. It uses the Cell Key to reach the Undead Curator and the lever to open the shaft. Leave space for both of the Curator’s keys.

Enable portal gems and carry a usable Facility Hub Portal Gem for dungeon returns. Bring pyreals for Trothyr's Rest Key. Hunter's Leap and Trothyr's Rest have jumps that require enough Jump skill, run speed and spare carrying capacity. The runner checks the landing before it continues.

All 22 Wardens have an acquisition route. Of the 39 accepted proofs, 34 can be obtained at the required level. In [Blackmire Lore](https://www.dragonmoonac.com/index.php/Blackmire_Lore), Aun Laokhe gives five of the variants only through level 35. The [Warden](https://leaftide.wiki/Facility_Hub_Quests) requires level 45. Auto Quest shows your original item if you already have it. Otherwise it collects the journal and obtains the higher tier of the Wristlet, Pendant, Boon or Wondrous Orb. For the Band it obtains the Bangle because the Warden does not accept the higher Band. This awards the same Warden credit. Server timers, other players and random drops can affect a run.

### Reward choices

- **[Palenqual](https://www.bartleskeet.com/archives/acpedia/site/m/Hea_Totem_Quest.html)** — Select the Stave, Kalindan or Hoeroa and choose three different fetishes before clicking **Complete**. The picker shows how Timaru, Carenzi, Siraluun, Storm and Tonk affect that weapon. Put one matching base or unfinished weapon in your packs to resume. Attached fetishes count toward the three. The Hea reward cooldown only matters if you still need the weapon.

  Auto Quest searches the Marae Plateau for Hea Temenua or uses a Hea Totem with current kill credit. It asks Aun Firanauri for passage to Timaru. With the weapon in hand, it searches for the required hive portals, hunts the Olthoi Nobles, and brings each piece of rubble to Aun Ngationa. Hives and quest Nobles are random. Each rubble pickup and each exchange has its own 20-hour timer. Carried rubble or totems skip the corresponding steps. Auto Quest uses the Town Network portal inside the stockade to leave the village for the hunt.

  With Storm and Tonk already attached, Auto Quest blocks adding Siraluun last. That recipe produces Carenzi in the checked ACE data. Starting from a base weapon, Auto Quest uses a different order to get all three chosen effects.

  Applying the totems changes the weapon permanently. Auto Quest checks the resulting item after each application. The ACE recipe for adding Siraluun last to a weapon with Storm and Tonk produces Carenzi instead. Auto Quest uses a safe order on new weapons and blocks that last step on a partially upgraded one.
- **Hieromancer's Armor - Full Set** — Pick Sea Blue, Sea Grey or Silver and either Thaumaturgic (trained War Magic) or Exarch (specialized War Magic). Leave the pieces you want upgraded in your packs. The full set includes the coat, girth and leggings.
  1. If you need Lyceum access, Auto Quest looks for Zairente Ra-Yao to buy one Peculiar Old Dagger, hunts Grievvers for a Vial of Organic Acid and makes the Glittering Crystalline Key. It looks for a Humming Crystal Portal and uses the key on the Strange Humming Crystal. The vendor and portal are wandering spawns. Bring pyreals. An existing key or recall gem skips earlier steps.
  2. Auto Quest collects the chosen Kindling Stones in the Halls. A new set needs three stones for Thaumaturgic or six for Exarch.
  3. At the Lyceum, Auto Quest collects a Slip of Paper for each missing crystal, gives it to Eaushi and hunts the golem in the corresponding wing. It takes a Surface Portal back between trials.
  4. Once the crystals are ready, Auto Quest exchanges them for the missing unkindled pieces and applies the stones. **Complete** authorizes those crafts, including their crafting prompts. Failure can consume a stone and revert a piece. Auto Quest checks the actual output and replans after a confirmed failure. An uncertain result stops the run. Success requires all three finished pieces in the chosen color and tier.
- **Single pieces** — Choose Girth, Leggings or Coat if you only want an unkindled piece. **Hieromancer's Orb** uses a Sunstone Geode. **Globe of Auberean** needs the Blue Orb from the Halls.
- **Tumerok** — Choose a recruiter or framer and a specific reward. All six plain banners have collection routes. Auto Quest can make 48 additional designs across the six clans. It gathers the materials in the matching camp and adds the chosen crest, spear head or symbol after assembling the base. An existing base skips the banner and haft steps. The Gold Tumerok Insignia can be collected from a Standard Bearer in the Gromnie camp. The three recruiters still accept original Gromnie, Mask, Reedshark and Shreth Tokens. If you have the token, Auto Quest checks for the weapon and the Special Token. When the original is missing, it makes the corresponding reinforced crest banner and trades it to the same recruiter for the weapon. This route earns a Low-Stakes Gambling Token in place of the Special Token. [Tumerok Banners Quest](https://dragonmoonac.com/index.php/Tumerok_Banners_Quest)

Keep the chosen item unequipped, out of trade and available in a pack. Consuming exchanges exclude retained items. Auto Quest checks the reply for dialogue rewards. For item exchanges it checks the actual input and output, including silent Green Mire repairs. If confirmation fails it stops without giving another item.

### Timers

A disabled quest shows why it is unavailable. **Refresh timers** requests the character's ACE quest list using `@myquests`. The server may display the results in chat. Reported cooldowns and solve limits take precedence. On servers without this command, Auto Quest shows a warning and uses confirmed rewards saved locally for that character and server. Most repeatable tasks use a 20-hour fallback. Major Sparking and Stinging stones have a one-hour pickup timer. Brentsella's letter and the Water Temple bottle use six days. The Tumerok Record Book and Castle Pietrus Log Book use 13 days. You can still hand in an item you already have while its pickup timer is active. Aun Ralirea has a one-time skill reward. Kill credit alone does not lock that quest.

## Searching outdoors

Routes account for the collision shapes of scenery such as rocks and bushes. If movement stalls, Auto Quest remembers the obstruction briefly and tries to reach the same destination from another direction. The same checks protect NPC visits, vendor stops, portal approaches, melee pursuit, pickups and corpse recovery. Auto Quest waits if another portal blocks the one it intends to use. A detour keeps the current objective and does not count as a pickup, switch activation or hand-in.

Auto Quest steers around portals the server has loaded, including summoned portals. It checks the path during searches, combat approaches and corpse pickups. If it cannot find a safe way around, it holds back or tries another search point. On a planned portal trip it allows the chosen entrance and avoids other portals nearby.

Gems, recalls and portals can get you to the hunting grounds or back to the quest giver. Within one landblock (192 metres) of a nearby search point in the same region, Auto Quest joins the circuit on foot. It tries unvisited points when a path is blocked or doubles back. Reaching a search area never counts as a kill.

With Auto Quest 0.2.3 and a client that supports multiple areas, the hunt checks additional circuits in the current region before planning travel to other regions. It can skip an unreachable destination. It stops if no circuit is reachable or you teleport away during a walking search. A single circuit loops on foot. Some intermediate objectives also have search routes, including the Decrepit Tower crest and Palenqual hive portals. A live target is still required to interact.

Auto Quest steers around unrelated creatures and normally only targets the requested monster. If the client detects one behind a ridge or outside combat range, Auto Quest looks for a walkable approach. It requires line of sight to attack and resumes the interrupted search if the target disappears. UCM keeps its healing and recovery settings. A crowd or a dodged hit alone won't interrupt the search.

Auto Quest can defend against a visible attacker within six metres if a hit leaves you at or below 65% health, or if you lose 12% of maximum health within four seconds. With three or more nearby enemies the damage threshold drops to 5%. If UCM reports five seconds of blocked movement, Auto Quest can also clear a creature directly ahead within 2.5 metres.

It targets one threat at a time and resumes searching when the threat dies, leaves sight, moves out of range or goes five seconds without a new trigger. These rules apply only to outdoor Auto Quest hunts. Standalone UCM keeps its normal monster rules.

## Dungeon puzzles

**[Glenden Wood Dungeon](https://www.drunkenfell.com/index.php?title=Glenden_Wood_Dungeon_Quest)** — Auto Quest gets the plain key from the Drudge Hoarder, the rusty key from the Banderling Bloodblade and the antique key from the Large Silver Rat. Keep the keys in your inventory or a side pack. The route can pass back through a door that has relocked. Auto Quest checks the lock, uses the matching key and confirms the unlock before opening the door. It takes the ramps around the master-key shortcuts, then hunts the Oversized Banderling Ogre for the Platemail Hauberk and returns it to the Warden for inspection. The ogre's chest key is optional.

Auto Quest checks the takeoff and landing on dungeon floors. It jumps across surveyed gaps and down connected shafts, waits for landing and stops if it misses. A wall or a blocked door alone never triggers a jump.

**[Dagger of Tikola](https://www.drunkenfell.com/index.php?title=Dagger_of_Tikola_Quest)** — Starting at level 10 in Facility Hub, select **Facility Hub - Dagger of Tikola Quest**, choose **Dagger of Tikola** or **Dull Dagger** and enable portal gems. Bring a Facility Hub Portal Gem for the return. Auto Quest speaks to the Warden for access, visits Raxanza for the key, unlocks the cellar and uses the west, east and south room levers in order. It takes the Dagger of Tikola from the Aste Sclavus or the Dull Dagger from the chest. It returns to show the selected dagger to the Warden and waits for the reward reply. The optional Old Nectar and Ancient Shard turn-ins are separate from the Warden objective.

**[The Decrepit Tower](https://dragonmoonac.com/index.php/Decrepit_Tower_Quest)** requires level 40, room for the quest items and rewards, enough Jump skill and speed for broken stairs, and a usable Facility Hub Portal Gem for the return. Selecting Complete spends all three tassels on Ufet’s rewards. Save them for Shadow’s Garb by choosing a different quest instead.

1. Talk to Ufet, search Malus Shreth camps for a Shreth-Gnawed Corpse and collect the crest. Climb the exterior staircase, drop into the tower and enter the portal. Give the crest to Yalik for the Skeleton Key. A held key skips the crest exchange.
2. Open the passage by Yalik. Appraise the Sturdy Door and unlock it only if locked. Follow the northeast, southwest, east, northwest, west and southeast room sequence. Each switch must open its linked door. If combat lasts long enough for a room to close, Auto Quest checks for the inside lever before continuing.
3. Collect the Master’s Journal, work through the lower galleries and collect the Foreman’s Journal. Cross the pressure plate, take the broken stairs and open the remaining gates. Loot all three distinct tassels.
4. Return to Ufet for the Periapt of Endless Sight, Shagraka and Cowl of the Sand. Trade the Master’s Journal and check for the trade note payout. Hand over the Foreman’s Journal last. The runner requires Ufet’s reply and removal of the journal. ACE sets a 20-hour completion timer and separate pickup timers.

## Travel

The planner compares walking distance and estimated travel delays using Waypoint's region boundaries and a snapshot of ACE portals. It rechecks live portal identities, replans at exits and considers nearby hostiles on short walking legs. Terrain, locked passages, changed server content and unavailable spawns can prevent completion. The planner does not cover arbitrary dungeons. Watch the status text for the current objective and UCM action.

- **Use portal gems** starts enabled. Turn this off before starting to keep all gems. Auto Quest can use the reusable Facility Hub Portal Gem and spend up to one summoning gem per run. It checks inventory ownership and excludes trade offers. For Eaushi, it can also use a Lyceum Recall Gem. Supported summoning gems include Town Network, the master mages Celdiseth, Fadsahil and Shoyanen, and nine town destinations. Auto Quest waits for consumption and a single new nearby Gateway.
- Inside the Town Network and Facility Hub, Auto Quest checks the floors, stairs, walls and fixed obstacles in your local game data. It favors the middle of passages and walks through doorways before trying to use a portal. Moving characters can still block a route.
- Outdoors, Auto Quest checks terrain, tree trunks, building walls and entrances on each walking leg. It looks for a pass around steep corners. If the character makes no progress for 2.5 seconds on a planned approach or five seconds on another outdoor walking leg, Auto Quest tries a local detour. Combat, buffs and looting pause that check. UCM can heal and defend while terrain is loading. An active server kill counter allows a stopped hunt to resume from the nearest patrol point. Once the counter reaches its target the next stop is the quest giver.
- In the Facility Hub, Auto Quest checks level requirements and needs a current quest flag for each of the 23 restricted exits among the 38 mapped outdoor exits.
- The planner considers Primary Portal Recall, Secondary Portal Recall, Portal Recall and Lifestone Recall when the character knows the spell and its destination is known. The bound lifestone used by `/ls` is separate from the spell-linked stone. If the server omits your portal ties at login, cast each tied recall once so the client can learn the landing. Auto Quest remembers confirmed primary and secondary destinations for that character and server across logins. It prefers recall to a gem for the same landing. If you change a tie in another client, cast the new recall once to update the saved destination. The last-used portal and observed lifestones stay local to the session. Auto Quest never changes your ties or bind point.
- The panel shows each known outdoor stone and the distance to a Town Network entrance within 240 metres. **Mapped** means the location comes from the atlas. **Seen** means the client has observed a matching outdoor entrance near that stone this login. Auto Quest can route through a relocated entrance and verifies the live portal again before using it. A temporary Gateway does not count as a permanent Town Network entrance.
- **Try /ls if stuck with an unknown bind** starts off. Enable it to allow one attempt to return to an unknown bound stone after UCM fails to reach a portal and there is no nearby alternative. Auto Quest then replans from the actual landing.

## Completion

For a multi-step quest, choose the final reward once. The status shows the current step and objective. Auto Quest checks your packs before planning and waits for the server to confirm each exchange, transfer or craft before advancing. If a run stops, keep the intermediate items in your packs and select the same reward again. Auto Quest rebuilds the remaining steps from your inventory. For a full armor set, if you already have every piece and stone needed to finish, you can complete the upgrades where you are with portal gems disabled.

Quest progress comes from NPC replies, server kill messages and inventory changes. Auto Quest requires the return dialogue for repeatable rewards. It gives one verified Clay Figurine to Hea Arantah and waits for the skill point message and item removal. An uncertain handoff stops the run without sending the give again.

**Hunting Aun Ralirea** joins a 172-point circuit near your current location and searches all four regions of the Marescent Plateau on foot. The circuit covers the same ACE encounter cells as Hea Temenua. A live sighting takes priority over the next search point. Aun Ralirea is a rare spawn, so a full circuit can finish without a sighting.

## Maintaining the catalog

The official package under `ClientMods/autoquest` contains the following files.

- `main.lua` plans the selected job using inventory counts keyed by item class, current cell, quest credit, contact inputs and outputs, and control indices. Its ordered steps run in the sandbox. The host rechecks live ownership, target identity, travel and server replies before advancing.
- `data/catalog.json` (schema 1) contains quests, proof alternatives, conversation fragments, patrols, sites, pickup timers, lock and switch mappings. Keep quest order stable for players' saved selections. Coordinates in X and Y are map coordinates for meetings and local positions for mechanisms. Cell IDs are unsigned.
- `data/portals.txt` and `data/travel.txt` are tab-separated, without headers. Regenerate them from the ACE world database with `Unreal/Tools/AutoQuestPortals.sql` and `Unreal/Tools/AutoQuestTravel.sql`. Players do not need database access.

For a quest update, change these package files and increment the version in `plugin.json`. Test the actual package with `ACE.Plugins.Catalog` and `-AutoQuestFixtureDir` as well as `ACE.Plugins.AutoQuest` and `ACE.Plugins.RouteAndTellRequests`. The official package workflow publishes changes under `ClientMods` independently of client builds.

### Ordered runs and outdoor searches

A top-level catalog object with a key ending in `Run` supplies a picker entry. Give it a unique `Name`, an optional `Description` and ordered `Steps`. Each step names a unique final reward `Flag` and, for a quest with turn-ins, the preferred item class in `Proof`. Each pair must identify one existing choice. Use permanent rewards for runs that skip previously earned credit. See `FacilityHubRun`.

`Patrol` provides the primary route. `AdditionalPatrols` contains zero-based indices into `PatrolAtlas`. Each atlas string contains space-separated east/west,north/south coordinate pairs. `ObjectiveSearches` also uses this format, keyed by target WCID. The Lua planner can give an intermediate step a `search` target. Keep shared routes in the atlas so the catalog fits the package size limit.

Export `Unreal/Tools/AutoQuestPatrols.sql` from the ACE world database with MySQL batch output and no column names. Run the check from the repository root.

```shell
python Unreal/Tools/AutoQuestPatrols.py world.tsv --report QuestSearchCoverage.csv
```

To check each choice, including hunts inherited from an earlier step, add `--audit Unreal/Saved/AutoQuestAudit.tsv --choices-report QuestChoices.csv` using a fresh client audit from the same package. The separate patrol report includes the intermediate search routes.

Add `--write` to fill gaps in a working copy. Use `--catalog` to specify a separate catalog file. Run the check again and review the diff before packaging. The audit follows encounter and placement generators, including alternate outcomes. It checks that an outdoor spawn center has a stop within 104 metres. The same site can occur in multiple quests. This check cannot confirm a spawn is active, terrain is traversable or a server will award credit.

### Checking dungeon doors

Run the editor tests with `-AutoQuestAudit` and the retail DAT files. Export `Unreal/Tools/AutoQuestDoors.sql` from the matching ACE world with `mysql --batch --skip-column-names` to `doors.tsv`. Then run `python Unreal/Tools/AutoQuestDoors.py doors.tsv Unreal/Saved/AutoQuestPaths.tsv`. This compares the recorded 3D paths with locked and non-usable doors. It cannot establish that a player has an item, can make a jump or will receive a particular drop.

Use `Doors` for a door class and its key item class, `LinkedDoors` for an instance and its switch, and `AvoidDoors` for an impassable shortcut. Each exclusion uses the unsigned landblock number and an X, Y, Z position in local metres. Rerun the tests after changes to verify the detour still reaches its destination.

### Rebuilding the coverage report

1. Run the editor automation test `ACE.Plugins.AutoQuest.Catalog` with the extra command-line flag `-AutoQuestAudit`. It writes the compiled picker and reward choices to `Unreal/Saved/AutoQuestAudit.tsv`. Run the Travel test with the same flag and the retail DATs to verify contract names and export `Unreal/Saved/AutoQuestContracts.tsv`. No player data is needed.
2. Export `Unreal/Tools/AutoQuestCoverage.sql` against the ACE world database with `mysql --batch --skip-column-names` into a UTF-8 file named `world-audit.tsv`.
3. From the repository root run `python Unreal/Tools/AutoQuestCoverage.py world-audit.tsv Unreal/Saved/AutoQuestAudit.tsv TestOutput/AutoQuestCoverage` with Python 3.10 or newer. Open `index.html` in that directory, or filter the four CSV files.

The report separates choices, server flags, NPC hand-in pairs and wiki references. One quest can use multiple flags and some exchanges have none. The script assigns a primary reason to each unmapped record based on references in the export. A route in the report represents implemented logic. Use the travel tests and live verification to check behavior on a given shard.
