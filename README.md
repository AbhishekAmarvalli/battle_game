# Battle Game

Two C++ builds of the same turn-based RPG, written as a second-year Object-Oriented
Programming project: a console edition and a graphical pixel edition.

| Build | Source | UI | Save data |
| --- | --- | --- | --- |
| Console edition | `battle.cpp` | terminal menus | `save.txt` |
| Pixel edition | `pixel_battle.cpp` | Win32 GDI window (Windows only) | `pixel_save.dat` |

Both share the same domain model — player, three enemy tiers, attack/defend/special/heal
turn loop — and differ only in presentation.

## What it demonstrates

- Inheritance and polymorphism: a `Character` base class with `Player`, `NewbieEnemy`,
  `MediumEnemy` and `BossEnemy` overrides
- A factory (`createEnemy(level)`) so the battle loop never depends on concrete enemy types
- RAII and `std::unique_ptr` ownership, so no manual `new`/`delete`
- Input validation that survives non-numeric and out-of-range input
- Win32 window procedure, GDI double-buffered frame loop, mouse hit-testing and
  procedural pixel-art sprites (the pixel edition draws its characters from code)

## Build and run

Console edition (any platform with a C++17 compiler):

```bash
g++ -O2 -std=c++17 battle.cpp -o battle
./battle
```

Pixel edition (Windows, links against GDI):

```bash
g++ -O2 -std=c++17 pixel_battle.cpp -o pixel_battle.exe -mwindows
./pixel_battle.exe
```

## How to play

Console edition: pick a mode (creative free play or the three-level progression), then use
the numbered menu — `1` attack, `2` defend, `3` special attack, `4` heal, `5` quit — and
save or load at the prompt.

Pixel edition: click the on-screen buttons; `Esc` closes the window.

## Repository layout

```
battle.cpp           console edition (OOP battle logic, save/load)
pixel_battle.cpp     pixel edition (Win32 window, GDI rendering, animations)
design.md            class hierarchy, factory pattern, memory-management notes
main_c/ medium/ noob/ final_boss/   concept art the procedural sprites are based on
docs/screenshots/    victory and defeat captures from the pixel edition
```

Compiled binaries and save files are deliberately not tracked; `.gitignore` covers `*.exe`
and `*.dat`.

## Team

A three-person course project. The work was split by module: player logic and OOP design,
enemy logic and battle mechanics, file save and menu flow.

## License

MIT — see [LICENSE](./LICENSE).
