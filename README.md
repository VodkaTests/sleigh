<p align="center"><img src="art/banner.png" alt="SLEIGH, a Christmas mod menu for GTA VI story mode" width="100%"></p>

<p align="center"><b>Snow, fairy lights, presents and a flying sleigh, plus everything VICE Menu can do.</b><br>
For Vodka (Xbox Series build 1.0.2.1). Offline story mode only.</p>

<p align="center"><a href="../../releases/latest"><b>Download the latest version</b></a></p>

> **Early release.** SLEIGH has been tested in a simulated game, not yet in every part of the real one. Rows marked
> **EXP** may do nothing. Back up your save first, and please open an issue if something breaks.

## What's in it

| Jason & Lucia | Gifts | Advent calendar |
|:---:|:---:|:---:|
| <img src="art/story.png" width="270" alt="The relationship and criminal profile page"> | <img src="art/gifts.png" width="270" alt="The gifts page"> | <img src="art/advent.png" width="270" alt="The advent calendar page"> |

- **Jason & Lucia:** nine relationship statuses from Broken Up to Ride or Die, a lock, and slow drift over time. Set, swap or
  lock both criminal profiles.
- **Christmas:** snowfall, on-screen flakes, lights and frost, a countdown, festive car paint, and Santa's flying sleigh.
- **Gifts:** Secret Santa, the Twelve Days, falling presents with cash inside, Naughty or Nice, and street parties.
- **Advent calendar:** 25 doors that open by date, each with a gift.
- **Seven Christmas themes.**
- **Everything from VICE Menu 1.1.0:** player, weapons, vehicles and mod shop, handling, world, teleports, wardrobe, NPCs,
  bodyguards, ESP, freecam, Spooner, Sandbox and more.

*The pictures show the real menu, drawn outside the game.*

## Install

Everything you need is in the zip. No other mods required.

1. Back up your save and close the game.
2. Open the folder that has `vodka.exe` in it.
3. If you have VICE Menu or Kerosene, move `mods\Kerosene.asi` out: only one of these menus can run. If you have VISE, remove
   it first.
4. Copy `xinput1_4.dll` and the `mods` folder from the zip into that folder.
5. Start the game from the Vodka launcher and press **F4** (RB + d-pad left on a controller).

| Key | Does |
|---|---|
| F4 | Open or close the menu |
| Arrows, Enter, Backspace | Move, select, go back |
| Q / E | Change tab |
| / | Search |
| F | Pin a row to Favourites |

**No menu?** Look in the `mods` folder. If there's no `ViceHookLoader.log`, `xinput1_4.dll` isn't next to `vodka.exe`.
Otherwise, attach `ViceHook.log` to an issue.

**Uninstall:** delete `mods\Sleigh.asi` and `mods\Sleigh`. If no other mod uses ViceHook, also delete `mods\ViceHook.dll`
and `xinput1_4.dll`.

## Build it

On Linux or WSL: `apt install clang-20 lld-20 g++-mingw-w64-x86-64`, then `./build-linux.sh` makes `build/Sleigh.asi`.
SLEIGH's own pages are in [`src/noel.cpp`](src/noel.cpp).

## Credits

SLEIGH is a modified version of other people's open-source work, and most of what it can do is theirs:

- **[VICE Menu](https://github.com/Exanety/vice-menu)** by Exanety, which is based on
- **[Kerosene](https://github.com/ACDevkit/Kerosene)** by ACDevkit and its contributors
- **[ViceHook](https://github.com/0x000NULL/vicehook)** by Ethan Aldrich, the script hook it runs on
- **KLVS and Z-ROX**, and **Modmee**, for the Body Shape method

Everyone else is in [THIRD-PARTY.txt](THIRD-PARTY.txt). Please report SLEIGH's bugs here, not to them.

## Licence

[MIT](LICENSE). Not affiliated with Rockstar Games or Take-Two Interactive. No game files are included.
