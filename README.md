# The Worst Game in the World

A Windows x64 starter for a deliberately frustrating 3D platformer. Play is disabled on purpose. Press **F6 → New Game** to enter the single-platform test scene.

## Build and run

Use Python 3.9+ and Git Bash on Windows. The first build downloads and verifies Zig 0.13.0 in `external/toolchain/` if it is missing. The game libraries are [vendored](third_party/PROVENANCE.md). Nothing needs to be installed globally beyond Python and the shell.

```bash
./build.sh
./build/worst.exe
./build/worst.exe --new-game
```

PowerShell equivalents are `.\build.cmd` and `.\build\worst.exe`. The executable resolves assets relative to its own directory. Copy the whole `build/` folder to run elsewhere.

| Command | Result |
| --- | --- |
| `./build.sh deps` | Compile raylib, Box3D, Dear ImGui and rlImGui |
| `./build.sh test` | Build and run game and console tests without a window |
| `./build.sh render` | Capture seven PNGs under `artifacts/` using a hidden OpenGL window |

## Controls

| Input | Action |
| --- | --- |
| WASD, mouse, Space | Move, orbit, jump. Falling resets the scene. |
| Esc | Close an overlay or pause and resume |
| F3 | Show frame history and CPU timings |
| F4 | Switch cameras in play. Fly with WASD and the mouse, Q/E down and up, Shift for speed. |
| F6 | Open the debug menu, including New Game and a grid toggle |
| F12 | Overwrite `artifacts/screenshot.png` |
| Backtick | Toggle the console. Shift + backtick opens a full console. Ctrl + backtick repeats the last command. |

Type `help` for commands. Tab completes, a second Tab lists alternatives, and Up/Down browse history. Run `newgame` and close the console with Esc to play. The debug menu, console and free camera suspend the simulation.

Graphics buttons cycle display mode, V-sync, frame cap and field of view for the current session. The title camera uses fixed framing.

## Source

- `src/main.c` owns the loop, shortcuts and captures.
- `src/game.c` owns the session, fixed-step physics and cameras.
- `src/scene.c` and `src/menu.c` draw the world and player-facing menus.
- `src/console.c` handles commands, history and completion. `src/gui.cpp` draws the developer UI.

See [AGENTS.md](AGENTS.md) for project conventions and [Wrong Systems](tools/wrong-systems/README.md) for optional GLB tools.
