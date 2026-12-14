# Wrong Systems authoring tools

Install the Windows x64 CLIs from the repository root in PowerShell.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/wrong-systems/setup.ps1
```

Setup needs Git, Windows curl and a Visual Studio installation with the C++ x64 build tools and Windows SDK. It installs pinned Rust and Cargo into this checkout without changing the system PATH. The executables and upstream license files go under `external/wrong-systems/`. Source checkouts and build outputs go under `artifacts/wrong-systems/`. The game build does not use these tools.

| CLI | Authoring use | Upstream |
| --- | --- | --- |
| `sculta.exe` (formerly Forma) | Create temporary static mesh pieces and export GLB | [Sculta source](https://github.com/wrong-nebula/sculta/tree/00e82449f6bc806a746f0d839e329c84250fed1c) |
| `hullyeah.exe` | Inspect and condition scratch meshes, generate LODs and collision hulls | [Hullyeah Windows release](https://github.com/wrong-nebula/hullyeah/releases/tag/v0.4.0) |
| `bonedry.exe` | Evaluate procedural rigs and animation on scratch meshes | [BoneDry source](https://github.com/wrong-nebula/bonedry/tree/336d4b4876caeeb7813a79639697c00359a92f07) |
| `jolteon.exe` | Render scratch previews with the CPU backend | [Jolteon source](https://github.com/wrong-nebula/jolteon/tree/211fdc43be42782a6597f5432a77b14f6e5b5b29) |

Setup verifies the Hullyeah archive against the upstream release SHA-256 and builds the other three from the exact commits and Cargo lockfiles tracked in [pins.json](pins.json). Each CLI exposes its syntax with `spec`. Use the compiled tools on scratch assets and follow the [model editing workflow](../../AGENTS.md#models) when bringing the results into the authoritative GLB in headless Blender.

The pinned Sculta source declares GPL-3.0-or-later. Hullyeah and BoneDry declare MIT or Apache-2.0, and Jolteon declares MIT. Setup keeps each distribution's license files beside the installed tools.

Run this from the root in Git Bash to generate and inspect a scratch bracket.

```bash
mkdir -p artifacts
echo 'bracket = box(2,1,0.3) | cut(cyl(0.2,1))' |
  ./external/wrong-systems/sculta.exe eval --strict --out artifacts/bracket.glb -
./external/wrong-systems/hullyeah.exe inspect --json artifacts/bracket.glb
```

When invoking BoneDry with a script file, pass an absolute `--out` path to write outside the script's directory.
