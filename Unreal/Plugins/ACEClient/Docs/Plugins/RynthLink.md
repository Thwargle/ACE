# RynthLink on Windows

AC:Unreal can connect to [RynthHost](https://github.com/tombohar/RynthCore/blob/rynthhost/docs/HOST.md) on the same PC. RynthHost runs the Rynth plugins. The game retains its own connection to the server.

## Set up

1. Obtain RynthHost and the managed x64 plugins from the author. The [RynthLink setup guide](https://github.com/tombohar/RynthLink#running-rynth) includes build instructions. Start the host with RynthNav and RynthAi. AC:Unreal uses the default discovery file and does not need the host's web listener. You can use `--no-web`.
2. Before signing in, open **Plugin Manager → Installed** and check **Enable RynthLink (local RynthHost)**. This preference persists. Only enable it for a host and plugins you trust. The host receives your account name, DAT directory and incoming game messages, including private chat. It can move your character, send chat, change gear, spend XP and credits, and trade, drop or sell items.
3. Enter the world. Type `/rynthlink` for connection status, `/rynth` for the host's plugin list and `/ra help` for RynthAi commands. Use `/ra remote show` to open the Mini Remote. Run only one movement or combat controller at a time.

## Dungeon hunts

Load the route and loot profile in RynthAi. Enable buffing, combat, navigation and looting, then select **Run**. Leave other macros stopped. The host manages these settings separately from vTank and UCM.

- Enable **Open Doors While Navigating** for routes with gates. The Red Rat Lair test used a **Door Detection Range** of 4 yards, with **Only Doors On My Path** and **Attack Through Doors** off. With the path filter off, RynthAi can open nearby side doors too.
- Use **Profile** loot mode to evaluate items against the selected rules. RynthAi can finish combat before returning to a corpse. Its approach range is measured in yards.
- Check **Learn Unknown Spells** before starting. When enabled, RynthAi can consume readable scrolls in the pack as well as ones it just picked up.

## Build the host locally

On Windows with the .NET 10 SDK, place the author's [RynthCore](https://github.com/tombohar/RynthCore/tree/rynthhost) and [RynthSuite](https://github.com/tombohar/RynthSuite/tree/rynthhost) checkouts side by side. This example uses the revisions tested with AC:Unreal. Run it from the AC:Unreal checkout with a fresh output directory.

```powershell
$src = Join-Path $env:USERPROFILE 'RynthSource'
git clone --branch rynthhost https://github.com/tombohar/RynthCore.git "$src/RynthCore"
git clone --branch rynthhost https://github.com/tombohar/RynthSuite.git "$src/RynthSuite"
git -C "$src/RynthCore" checkout --detach 5a5e7b8a23cfc079335659ffd0ad7495950ceba3
git -C "$src/RynthSuite" checkout --detach 44e83da18b2ba5af43c9c9b5a9e2a330c49cbde6
./Unreal/Tools/Build-RynthHost.ps1 -SourceRoot $src -OutputDirectory "$src/LocalHost"
```

Open **LocalHost → Start-RynthHost.cmd** and leave it running while playing. The launcher starts RynthNav and RynthAi with the web listener off. RynthVision and RynthSort are available on request. To build a different set of optional plugins, pass their names to the script with `-OptionalPlugins RynthVision,RynthSort,RynthTracker`. The launcher and host files stay separate from the game and Decal.

## Controls

| Command | Effect |
| --- | --- |
| `/rui` | Hide or show the host's panels. This leaves automation running. |
| `/rynthlink off` | Disconnect, release movement and forget the in-memory history. |
| `/rynthlink on` | Enable the connection. If you already entered the world, log out and back in. |
| `/rynthlink reconnect` | Re-read the local host information and reconnect. |
| `/rynthlink plugins RynthVision,RynthSort` | Save the complete list of extra plugins to request and reconnect. The host must offer these with `--optional-plugin`. |
| `/rynthlink plugins none` | Request only the host's default plugins. |
| `/rynth off NAME` and `/rynth on NAME` | Use RynthHost's per-account switch for a plugin offered to this client. |

Only whole command words advertised by the host go to it. Active Decal plugins retain priority for `/vt`, `/mt` and `/ub`. Use `/ra` for RynthAi.

## Troubleshooting

If the status stays disconnected, check that the host runs under the same Windows user and writes `%LOCALAPPDATA%\RynthCore\link.json`. Keep this file private. AC:Unreal only connects over IPv4 loopback and never starts an executable from that file.

While enabled, the link keeps up to 16 MiB of ordered game messages in memory to support a host restart. It discards the previous character's messages at character selection. If the history is incomplete or the host lacks replay support, return to login and sign in again. A working connection continues after reaching the history limit.

## Verification

The integration targets [RynthLink protocol 1, draft 0.5](https://github.com/tombohar/RynthLink/blob/4d4225c/SPEC.md). The Slate renderer is adapted from Tom Bohar's [MIT-licensed Unreal sample](https://github.com/tombohar/RynthLink/tree/4d4225c/clients/unreal). The client handles the 22 documented game actions plus the [host's additional actions](https://github.com/tombohar/RynthCore/blob/5a5e7b8/docs/HOST.md) for training, dropping items, lifestone recall, vendors and trade. Actions use the client's normal checks and sequence numbers. RynthHost determines which plugin features are available.

Run the Unreal automation test `ACE.Plugins.RynthLink` for offline protocol and game-action checks. For integration testing, use a separate host with `--no-web`, a temporary `--suite-dir`, a separate `--discovery` file, RynthNav and RynthAi as plugins, and RynthVision and RynthSort as optional plugins. Pass that file to the test with `-RynthTestDiscovery=<absolute path>`. The test uses a synthetic character and sends no traffic to a game server. Use the [author's checklist](https://github.com/tombohar/RynthLink/blob/4d4225c/TESTS.md) for live acceptance.
