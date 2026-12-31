# AC:Unreal / AC:VR v189

Windows, PC VR, Linux, Android and Quest share version **2026.12.30.189**.

After updating the client, choose **Plugin Manager → Update all** at login for **UCM 0.7.6**. Install **Auto Quest** separately and enable both under **Installed**. RynthLink is an optional Windows feature.

## Auto Quest 0.1.0 preview

- Open the parchment and quill icon, search for a quest, select a reward or turn-in and press **Complete**. Search covers contract and wiki names, NPCs, monsters, items, rewards, item IDs and locations. The preview has 493 entries and 696 choices. A single quest can have several entries.
- The picker checks levels, prerequisites, access, items, solve limits and timers. **Refresh timers** asks ACE for the character's quest list. The client also accepts `/myquests`. If the server does not support the query, Auto Quest warns you and falls back to confirmed local rewards for this character and server.
- Auto Quest uses the official UCM for navigation, combat, recovery and looting. It preserves your saved route, follow target, meta and loot profile. Equip your character, pack supplies, make room for rewards and stop other automation first.
- The runner checks inventory, gathers missing items, follows NPC conversations, counts kills, opens chests, crafts items and completes ordered hand-ins. It waits for server feedback before advancing. If interrupted, keep intermediate items and select the same reward again. It checks your packs to find remaining steps.
- Examples include Arctic Mattekar, Facility Hub Warden proofs, Hieromancer's Armor, the Globe of Auberean, Palenqual weapons, Gromnie and Tumerok banners, Aun Ralirea and The Decrepit Tower. Of the 696 choices, 679 have a direct route and 17 can use another route for the same Warden credit or weapon. The Special Token bonus still needs the original token.
- **Check the selected reward before starting.** Turn-ins can consume eligible items already in your pack. The Decrepit Tower spends all three tassels on Ufet's rewards. A Warden proof and a reward from the original quest giver can be separate outcomes.
- The status shows the current step. Closing the panel leaves it running. Use **Stop** in Auto Quest or UCM to cancel. Death, logout, character change, a script error, failed navigation or an uncertain handoff stops the run.

## Travel, hunting and UCM 0.7.6

- The planner compares walking, portals, known primary, secondary and last portal recalls, lifestone destinations and available Facility Hub, Town Network and Master Mage gems. The client learns destinations from confirmed binds and recalls and clears stale ties as they change. **Use portal gems** can consume gems. Trying `/ls` with an unknown bind is optional.
- Outdoor searches stay on foot between nearby patrol points, try unvisited areas if blocked and skip unrelated monsters unless the character needs to defend itself. Terrain checks are spread across frames.
- Paths account for building entrances, walls, walkable floors, stairs and jumps. Auto Quest handles ordered levers and checks doors. UCM chooses the nearest closed door along the route on the same floor and rechecks it before use to avoid closing an open door.
- Auto Quest prioritizes rare drops from your kills, including the last kill before returning for a reward. It checks ownership and confirms the pickup or stack change even if normal looting is off. If a detected rare cannot be confirmed within 45 seconds, it stops and asks you to check the corpse and pack space.

## RynthLink on Windows

- Start a trusted local [RynthHost](https://github.com/tombohar/RynthLink#running-rynth) with your chosen plugins. At login, select **Plugin Manager → Installed → Enable RynthLink (local RynthHost)**. RynthHost, RynthNav and RynthAi are separate downloads.
- The host can read incoming messages including private chat, control your character, spend points and trade, drop or sell items. Keep other automation stopped while RynthAi is driving.
- Use `/rynthlink` for connection status, `/rynth` for plugins, `/rui` for panels and `/ra remote show` for the Mini Remote. The bridge supports game messages, login replay, game actions, background identification, spell and quest data, plugin controls and world overlays. Short clicks reach controls even between host updates.

## Graphics, input and testing

- Snow emitters on scenery without unique object IDs now use separate random sequences, reducing clumps of identical flakes.
- Dragged item and Action Deck icons track the pointer in moved and resized windows.
- Fixed the editor assertion during portal testing. Terrain, sky and portal material tests isolate shared graphs and world textures. Particle and lighting tests wait for rendering work to finish.
- Added quest coverage and travel data tools, plugin installation checks, RynthHost build instructions and automated tests for routes, item handoffs, doors, rare loot, RynthLink and input.
- Live Coldeve checks included a completed Arctic Mattekar run and RynthAi buffing, opening gates, fighting and looting in A Red Rat Lair. The full catalog has not been played through live. Shard rules, random drops, other players, access, skills and supplies can affect a run. Physical Android, Quest, PC VR and native Linux GPU play were not checked for this release.

[Auto Quest guide](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/AutoQuest.md) · [RynthLink guide](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/RynthLink.md)
