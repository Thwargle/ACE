# AC:Unreal / AC:VR v191

Windows, PC VR, Linux, Android and Quest share version **2026.12.31.191**.

**Update the client first.** At login, open **Plugin Manager**, install or update **Auto Quest 0.2.1** and **UCM 0.7.7**, then enable both under **Installed**. Open Auto Quest from the parchment and quill icon. Choose a Facility Hub assignment and proof, then press **Complete**.

## Facility Hub

- Auto Quest can now pursue all 22 Warden assignments. Hammer of Lightning starts at Bellig Tower Base. Blackmire Lore follows the stairs and wall in Arwic to reach the translator.
- Characters approach NPCs, levers and chests from reachable positions. Routes account for targets on other floors, conversations through prison bars, doors that load later, stairs, jumps and missed landings.
- UCM can defend while waiting for a reply or a quest target, even when the character evades the attack. Auto Quest waits for a missing target at a single spawn for up to five minutes.
- Auto Quest finishes pickups and closes loot before traveling or combining items. It can retry a busy combine if the server rejected it and the ingredients are unchanged.
- UCM favors trained attack skills when choosing weapons automatically. A mage can keep casting after collecting melee quest weapons. Auto Quest also respects fixed combat modes.

## Travel and startup

- Auto Quest remembers confirmed primary and secondary portal destinations for each character and server. It prefers a recall over spending a gem to reach the same destination. If the server omits a tie at login, cast that recall once to teach the client where it lands.
- Routes handle arrival inside shops and walk outside before return travel when needed.
- The desktop launcher applies its saved size before the first frame. The client recognizes verified older official Auto Quest installs from v189.

## Live testing

On Coldeve, the Warden confirmed all 22 rewards across development builds, with one proof tested per assignment. Ten finished in one run. Twelve resumed after interruptions or fixes and still need an uninterrupted run on a character without credit. Auto Quest remains a preview. Check your level, quest access, pack space and supplies before starting. Runs can consume items and portal gems.

[Auto Quest guide](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/AutoQuest.md) · [Results by quest](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/FacilityHubTesting.md)
