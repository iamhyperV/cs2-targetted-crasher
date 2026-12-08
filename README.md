# cs2-targetted-crasher

**NOTICE: VALVE HAS PATCHED THIS VULNERABILITY, IT WILL NOT WORK AS OF DEC 07 2026**

**RUN AS ADMIN**

**THIS PROGRAM MAY OR MAY NOT BE VAC SAFE, READS GAME DATA**


[my youtube](https://www.youtube.com/@prevexclamationpoint)


![Project Screenshot](https://i.imgur.com/pQ9yFS1.png)

## Info
A tool for CS2 that floods a target player's Steam ID directly over Steam's P2P networking (SteamNetworkingMessages), then sends a final malformed packet to trigger a crash in their client if necessary. Runs as a transparent, click-through overlay on top of the game — press INSERT to open the menu. It will utilize SteamApi64.dll and will get it from the default game path, otherwise you can put the dll in the same path as the executable since it has a fallback.

## Credits
Nobody — discovering the exploit (like seriously who fucking knows or cares who found it first)

[zxvnme](https://github.com/zxvnme/zgui) and contributors — zgui UI library

[a2x](https://github.com/a2x/cs2-dumper) — cs2-dumper for the memory offsets
