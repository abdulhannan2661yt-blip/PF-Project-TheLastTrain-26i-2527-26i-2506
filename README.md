# The Last Train

CS-1002 Programming Fundamentals (AI & DS), FAST-NUCES Islamabad, Fall 2026
Group: 26i-2527, 26i-2506

A deterministic, console-based rescue game in a 5-floor, 20-room building. Rescue the injured passenger and the cat, find the cabinet code (4-2-7), take the Train Key and board the train at F5-R2 before Energy or Time runs out.

## Build

Run from the project root (the folder that contains `include/`, `src/`, `data/`, `out/`):

```
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

The project compiles with no warnings under `-Wall -Wextra`.

## Run

Interactive:

```
./last_train
```

Scripted (commands read from a test file instead of the keyboard):

```
./last_train < data/test_win.txt
```

The program reads `data/building.txt` and `data/initial-state.txt`, and writes `out/savegame.txt` (on `save`) and `out/game_summary.txt` (when the game ends).

## Commands

<!-- Update this table to match the exact command words used in simulator.cpp -->

| Command | Meaning |
|---|---|
| `move <floor> <room>` | go to a connected room (door, window, stairs or lift) |
| `inspect` | search the current room; reveals clue digits |
| `collect <symbol>` | pick up an item, e.g. `collect %` |
| `use <symbol>` | use an item, e.g. `use *` (fuse at F3-R4), `use %` (medical kit at F4-R1), `use ^` (train key at F5-R2) |
| `unlock <code>` | open the cabinet in F5-R1 (needs all three clues) |
| `save` / `load` | write / read `out/savegame.txt` |
| `quit` | end the session and write the summary |

Invalid or rejected actions cost no Energy or Time.

## Verifying determinism

The same input file must always give the same output and the same summary. Run a test twice and compare:

```
./last_train < data/test_win.txt > run1.txt
cp out/game_summary.txt summary1.txt
./last_train < data/test_win.txt > run2.txt
diff run1.txt run2.txt && diff summary1.txt out/game_summary.txt && echo "Deterministic: outputs identical"
```

## Test files

| File | What it shows |
|---|---|
| `data/test_win.txt` | a complete winning run |
| `data/test_fail.txt` | a run where Energy or Time reaches 0 |
| `data/test_rejected_and_save.txt` | rejected moves (wall, locked door, wrong code, unknown commands) and save/load; no crash, no resource cost |

A completed sample run is committed in `out/` (`savegame.txt`, `game_summary.txt`).

## Project structure

| Path | Contents |
|---|---|
| `include/` | headers: `config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h` |
| `src/core/main_core.cpp` | entry point: loads the map and state, starts the simulation |
| `src/core/level.cpp` | ASCII map parsing, initial state loading, room and item names |
| `src/core/simulator.cpp` | game loop and command handlers |
| `src/core/physics.cpp` | room connections (doors, windows, stairs, lifts), inventory, resources |
| `src/core/switches.cpp` | lifts, locked door, fuse panel, cabinet code |
| `src/core/logger.cpp` | save/load, session audit, final summary |
| `src/core/viewer_iface_core.cpp` | dashboard, building map, room details, objectives |
| `src/core/util.cpp` | clamping, trimming, string comparison, parsing helpers |
| `data/` | `building.txt`, `initial-state.txt`, test input files |
| `out/` | `savegame.txt`, `game_summary.txt` from a sample run |
| `docs/` | `Project_Diagram.jpg`, `Flowchart.png`, `ConsoleUI.png` |

## Design notes

- **No structs or classes.** Game state is kept in primitive variables and arrays passed between modules, following the provided skeleton.
- **Map parsing.** `loadBuildingMap` reads every line of `building.txt` into heap memory (`new char[]`), finds the room borders (`+` columns) and the `F<f>-R<r>` labels, reads the connector after each label (D, W, L, #; `L1` marks the Lift 1 shaft), and assigns item symbols to rooms by column. All lines are freed with `delete[]` before returning.
- **Reachability.** `validateStartingRoom` runs a breadth-first search (`countReachableRooms`) from the start room using a fixed-size queue array, and checks that all 20 rooms can be reached.
- **Vertical links** (stairs S1-S3, Lift 1, Lift 2) are fixed by the specification and handled in `physics.cpp`.
- **Save format** uses the same `KEY: VALUE` style as `initial-state.txt`, so the same parsing helpers read both. A save is loaded into temporary variables first and only applied if the whole file is valid.
- **Energy and Time** are clamped with `MAX_ENERGY` and `MAX_TIME` from `config.h`.

## Team

| Member | Files |
|---|---|
| abdulhannan2661yt-blip | `util.cpp`, `level.cpp`, `logger.cpp`, `switches.cpp` |
| Ezdawg009 | `simulator.cpp`, `physics.cpp`, `viewer_iface_core.cpp` |
