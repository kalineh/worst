# The Worst Game in the World

The Demon King wants 2,000 apples. The kingdom has put you in charge.

Start **build/worst.exe** and select **Play**. Speak to Oswald, the town crier on your left, to hear the decree. Head west to find fallen apples. Bring them to the horned altar in the village square. Press **E** once per apple and watch it land. If it misses, walk up to the apple and press **E** to recover it. Each successful offering pays one coin. Walk over the coins to collect them. Morris sells the Advanced Backpack for 12 coins at the striped stall to the right of the altar. Follow the gold diamond for an errand or keep harvesting on your own. Open **J** for directions. The western orchard grows more fruit every 24 seconds.

## Controls

| Input | Action |
| --- | --- |
| W / S | Walk forwards / backwards |
| A / D | Turn. Steering reverses when pulling the cart. |
| Mouse | Orbit the camera |
| Hold Shift or the left mouse button | Run forwards. Release to walk. Empty the bar above his head and he stops to catch his breath. |
| Space | Jump. Get a running start for the southern ruins. |
| E | Get, offer or interact. With an apple in the bag and no other target, E eats one. Hold to advance dialogue. |
| Up / Down, E, Esc | Browse, buy and leave the shop |
| J, left / right | Open the journal and turn pages |
| R | Take the handles, let go, or right a tipped cart |
| Q | Load one apple from your bag when near the cart |
| T | After inspecting the well, travel between it and the centre of the ordinary orchard |
| Esc | Close an overlay, pause or resume |

Hold E for half a second to continue, or two seconds for the decree, Greg's longer stories and the king's recollections. The first offering earns an eight-second tutorial. The others require a random one to eight seconds. Release E between holds. Review questions vary in wording and button order. Choose with the indicated arrows and press E to confirm. Some lessons ask for a repeat count or give you a few seconds to reflect. Each press of E during reflection adds two seconds. Menus support mouse, arrows and Enter. The map has west at the top and a gold N on the right.

Greg waits in the grove northeast of the altar. Walk him home to get his cart. Stay within 1.25 metres, even during breaks. Greg stops the moment you stray. You can complete the entire tribute on foot. Park the cart near the altar and offer the apples one at a time. Spilled apples stay in the kingdom. Drowning returns you to safe ground with your inventory intact.

Bert guards the only bridge. Ask him about the closure, then collect his letter at the western windmill post office. Carry it back with both hands. E puts it down, lifts it again or delivers it to Bert. Swimming lessons are across the river, near the far eastern shore. Speak to the king after offering 50 apples for access to the royal orchard.

## Saves

Progress is saved to `%LOCALAPPDATA%\TheWorstGame` on Windows. **Continue** loads the autosave. **Save Game** in the pause menu writes a separate manual slot. **Load Save** resumes that slot and replaces the autosave after confirmation. Starting over through the menus asks before replacing progress. Developer commands that start a new game bypass that prompt.

## Build and run

Use Python 3.9+ on Windows x64. The first build downloads and verifies Zig 0.13.0 under `external/toolchain/` if needed. Libraries are [vendored](third_party/PROVENANCE.md). Close the running game before rebuilding. For distribution copy the entire `build/` directory including assets and licences.

```powershell
.\build.cmd
.\build\worst.exe
.\build\worst.exe --demo
.\build\worst.exe --new-game
```

The demo stamps DEMO over GAME and locks the Play button. The full game is the default. Use F6 and New Game to bypass the demo gag during development. In Git Bash use `./build.sh` with the same build arguments.

| Command | Result |
| --- | --- |
| `build.cmd deps` | Compile raylib, Box3D, Dear ImGui and rlImGui |
| `build.cmd test` | Run headless game, progression, movement, persistence and console tests |
| `build.cmd render` | Capture title, HUD, world, reward, ending and developer views under `artifacts/` |
| `build\worst.exe --replay` | Silent 60 Hz movement, conversation and toss replay with half-second captures under `artifacts/` |

Captures and replay run in a hidden window without touching player saves. The accelerated tribute test skips walking between pickup points, advances harvest timers and steps through all 2,000 individual deliveries. The ruins test uses actual movement inputs for five consecutive jumps.

## Developer tools

F3 toggles frame timings. F4 switches to a free camera with WASD, mouse, Q/E and Shift. F6 opens the debug menu. F12 writes `artifacts/screenshot.png`. Backtick opens the console, Shift + backtick expands it, Ctrl + backtick repeats the last command. Type `help` to list commands. Tab completes, a second Tab lists alternatives, and Up/Down browse history.

## Source

- `src/main.c` runs the game, input and captures. `src/game.c` handles the fixed step, controller, travel and cameras.
- `src/kingdom.c` builds the landscape and its collision queries. `src/cast.c` animates characters and props. `src/scene.c` stages them.
- `src/apples.c` handles Box3D fruit, harvests and the cart. `src/shop.c` handles the coin payouts, wallet and purchases. `src/quests.c` handles progression, dialogue and the journal. `src/lessons.c` holds the tutorial essays.
- `src/menu.c`, `src/hud.c`, `src/save.c` and `src/sound.c` handle presentation and persistence.
- `src/console.c` and `src/gui.cpp` provide developer tools.

See [DESIGN.md](DESIGN.md) for the game's intent, [AGENTS.md](AGENTS.md) for project conventions and [Wrong Systems](tools/wrong-systems/README.md) for optional GLB tools.
