# AC:Unreal / AC:VR v178

Windows, PC VR, Linux, Quest and Android share version **2026.12.08.178**.

- On Android, switching back from another app and tapping Logout now gives the server time to return the character list. If the list goes missing, the client reconnects to character selection. It retries once if the server is still closing the previous session.
- Optional AC2 artwork imports recognize additional DAT layouts, including alternate IDs for Yaraq trees, cobblestone roads and lava cliffs. The import screen shows which artwork your files contain.
- AC2 artwork loading reuses archive directory reads and skips decoding terrain or grass assets you have turned off.
- The allegiance panel displays large XP Produced totals correctly, including values that previously appeared as negative numbers or `-1`.
