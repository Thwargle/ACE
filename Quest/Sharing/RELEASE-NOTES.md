# AC:Unreal / AC:VR v192

Windows, PC VR, Linux, Android and Quest share version **2026.12.31.192**.

**Update the client first.** At login, open **Plugin Manager** and update to **Auto Quest 0.2.3** and **UCM 0.7.7** or later. Enable both under **Installed**. Open the parchment and quill icon in game.

## All Facility Hub Quests in Order

Select **All Facility Hub Quests in Order** and press **Complete** once. Auto Quest runs the 22 Warden assignments in ascending level order, skips confirmed rewards and checks each assignment’s requirements before starting it. It can show the Warden an accepted proof you already have or follow the preferred route to collect one. Individual assignments and all 39 proof choices remain available.

The next assignment starts after the Warden confirms the reward. An access flag alone does not count. Press **Stop** in Auto Quest or UCM to cancel. To resume, refresh timers and start the ordered run again. It picks up at the first missing reward. Check your level, pack space and supplies before starting. Runs can consume items and portal gems.

## Outdoor searches

- Since v191, the Aun Ralirea search grew from 6 to 172 stops across the plateau in Auto Quest 0.2.2. Version 0.2.3 expands 268 more catalog routes, including Arctic Mattekar and Desert Cactus.
- Auto Quest can join a nearby circuit, track which stops it has tried and search other areas before repeating. It favors walking in the current region before planning travel elsewhere. It can try another area when a route is blocked.
- Intermediate searches cover the Decrepit Tower crest, Lyceum supplies, enemies and portal, and the hive portals used to upgrade Palenqual weapons.

## Plugin updates

v192 adds support for ordered runs and multiple search areas. The plugin supplies the menu entry, order, preferred proofs and search circuits. Future changes to those settings can arrive through Plugin Manager independently of a client release.

## Verification

Auto Quest remains a preview. We checked 493 catalog entries and 696 choices against local data and tested the ordered run with simulated rewards. The outdoor audit checks distances to possible spawn locations. Live spawns, traversable paths and server credit can vary. We have not verified an uninterrupted 22-quest run on Coldeve.

[Auto Quest guide](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/AutoQuest.md) · [Results by quest](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/FacilityHubTesting.md)
