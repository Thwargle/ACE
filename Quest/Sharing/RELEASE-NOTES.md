# AC:Unreal / AC:VR v190

Windows, PC VR, Linux, Android and Quest share version **2026.12.31.190**.

**Update the client first.** At login, open **Plugin Manager**, install or update **Auto Quest 0.2.0** and **UCM 0.7.6 or later**, then enable both under **Installed**. Auto Quest 0.1.0 needs the plugin update to run on this client.

## Auto Quest

- The plugin now supplies the searchable catalog, Lua step planner, NPC conversations, collection sites, pickup timers, travel tables, and door and switch mappings. These can be updated through Plugin Manager independently of the client. The client still provides the interface, pathfinding, UCM integration and game actions.
- Facility Hub routes check for Warden access separately from reward credit, including when a different NPC has to make the proof item. The planner recognizes items you already carry.
- Dagger of Tikola follows the Folthid key, lever and dungeon drop sequence. Glenden Wood follows the prisoner keys in order and checks which key a closed door needs.
- Mountain Sewer takes a detour around locked doors on the way to the Ancient Arbalest.
- Colier gathers the Cell Key and Small Rusted Key before entering the mine and uses the lever for the shaft door.
- Choose three fetishes for the Stave, Hoeroa or Kalindan of Palenqual. The planner checks existing weapons, attached fetishes, supplies and cooldowns before collecting more.
- Outdoor navigation checks for unintended portals and obstacles and replans blocked approaches. Dungeon routes can use directed jumps at supported ledges.

Auto Quest is a preview. Check the selected reward before starting. Runs may use supplies, items and portal gems. Automated route and dialogue tests use local game data and simulated server feedback. Live conditions, shard changes and random drops may affect completion.

[Auto Quest guide](https://github.com/Thwargle/ACE/blob/master/Unreal/Plugins/ACEClient/Docs/Plugins/AutoQuest.md)
