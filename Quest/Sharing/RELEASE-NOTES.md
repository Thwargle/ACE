# AC:Unreal / AC:VR v193

Windows, PC VR, Linux, Android and Quest share version **2027.01.01.193**.

Update the client first. At login, open **Plugin Manager** and update **Auto Quest to 0.2.4** and **UCM to 0.7.8**. Enable both under **Installed**.

## Resume a Facility Hub run

Open Auto Quest with the parchment and quill icon. When you have some of the 22 Warden rewards, the panel shows the count and the first unfinished assignment. It selects **All Facility Hub Quests in Order** unless you have already made a different selection. Press **Resume** to continue from your current location and inventory. Opening the panel leaves automation stopped.

- Rewards earned individually or out of order count. Auto Quest checks the requirements of each remaining assignment and uses accepted proof you already have when possible.
- Progress is saved separately for each character and server. **Refresh timers** checks server history when available. If there is no record on this computer and the server does not share quest history, start the series with **Complete**. Auto Quest can pick up earlier credit as each Warden confirms it.
- Portal access and proof items alone do not establish completion. You can still choose any individual assignment and its accepted proofs.

## Dungeon movement and collision

- Improved footing at ramp edges and stair transitions, including the Folthid Estate cellar and Lilitha’s Bow routes. Updated collision caching so different dungeon surfaces get their own collision geometry.
- Improved how routes distinguish continuous slopes from drops and broken stairs. Auto Quest checks its takeoff position, charge and landing more carefully on short or consecutive jumps.

## Dryreach Rescue and looting

- After Dansha-Ki’s warning, Auto Quest checks upstairs and outside for the Tumerok guard. It can follow the guard to another floor or find the corpse if the guard is already dead. If the search fails, it retries the conversation once and reports when it cannot confirm the drop.
- With combat enabled, UCM can pause a blocked corpse approach to deal with nearby threats and retry sooner after a stalled walk. Open containers and pending item transfers are left alone.

Auto Quest remains a preview. The ordered run and prior rewards were tested with simulated server replies. An uninterrupted live run through all 22 assignments is still unverified. Bring supplies and pack space. Runs can consume items and portal gems.
