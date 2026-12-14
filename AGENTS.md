# The Worst Game in the World

A streamer-friendly kusoge. The joke is that anyone can make a good game now, so we went to considerable effort to make a terrible one. Aim for moments that read on a stream and make the player want to show someone what just happened. See [DESIGN.md](DESIGN.md) for the apple tribute, controls, world, writing and intended jokes.

The full game has a working Play button. The `--demo` title stamps DEMO over GAME. Play is deliberately greyed out. Preserve that gag. Use F6 → New Game or `--new-game` to bypass it during development. Keep intentional annoyances reproducible and confined to the game. Pause, quit, developer controls, saves, builds and tests should always work reliably. Keep a clean baseline for comparing each new gag.

## Working here

- Work on master unless Eddie asks for another branch. Keep changes small and easy to review. Prefer plain data, explicit behavior and short C17 functions. Keep C++ in the Dear ImGui bridge (`src/gui.cpp`) and vendored libraries.
- Never install npm modules without explicit user confirmation naming the modules.
- Follow the [README](README.md) for commands. Build with `./build.sh` from Git Bash or `.\build.cmd` from PowerShell. Keep the pinned Zig compiler local and ignored under `external/toolchain/`. No sibling checkout should be needed.
- Keep sources, runtime assets, vendor licenses and tests in Git. Ship the entire `build/` folder. Keep caches, logs, captures, temporary scripts and experiments in `artifacts/`. Both directories are disposable. Future player data belongs in the user's application data directory.
- Run `./build.sh test` for logic changes. Use `./build.sh render` and inspect relevant captures for visual changes. For movement and timing changes review actual gameplay at normal speed. Keep automated launches silent.
- Commit coherent, verified changes regularly. Stage only intended paths. Push each verified commit to the current branch's upstream unless Eddie asks to keep it local. If upstream advances, preserve local work, integrate both sides, recheck and retry. Never force-push to recover. Report any unresolved conflict or sync failure.

## Engine conventions

Use raylib for the native window, input and rendering, Box3D for fixed-step physics, and Dear ImGui for developer tools. Keep F3 for the profiler, F4 for free camera, F6 for the debug menu and backtick for the MMOA-style console. Keep test commands and keyboard shortcuts using the same game functions. Keep controls and navigation legible even when the writing is deliberately verbose.

## Models

The committed GLB is the authoritative source for each model. Edit it with headless Blender. Duplicate the GLB for variants. Preserve materials, rigs and named animation Actions on export. Reopen the exported file and check it in the game at gameplay distance. Keep generators, scratch meshes and working .blend files under `artifacts/`.

Use the optional [Wrong Systems tools](tools/wrong-systems/README.md) for mesh construction, inspection, collision hulls, motion studies and previews. Keep installed executables under `external/wrong-systems/`.
