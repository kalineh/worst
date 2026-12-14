"""Build the standalone Windows x64 game with the checkout's pinned Zig."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess

from bootstrap_zig import compiler

os.chdir(Path(__file__).resolve().parents[1])
OBJ = Path("artifacts/zig")
TARGET = ["-target", "x86_64-windows-gnu"]
RAY = Path("third_party/raylib/src")
BOX = Path("third_party/box3d")
IMGUI = Path("third_party/imgui/1.92.7")
BRIDGE = Path("third_party/rlimgui/raylib-5.5")
INCLUDES = ["-DBOX3D_DISABLE_SIMD"] + [f"-I{p}" for p in ("src", RAY, RAY / "external/glfw/include", BOX / "include", IMGUI, BRIDGE)]
LIBS = "-lopengl32 -lgdi32 -lwinmm -lshell32 -luser32 -limm32 -ldwmapi".split()


def compile_group(name, sources, *flags):
    def unit(source):
        obj = OBJ / f"{name}-{source.stem}.o"
        cpp = source.suffix == ".cpp"
        # Zig caches the result against included headers and compiler flags.
        subprocess.run([zig, "c++" if cpp else "cc", *TARGET, "-std=gnu++17" if cpp else "-std=gnu17",
                        "-O2", "-UNDEBUG", *INCLUDES, *flags, "-c", source, "-o", obj], check=True)
        return obj

    with ThreadPoolExecutor(max_workers=min(8, os.cpu_count() or 1)) as pool:
        return list(pool.map(unit, sources))


def dependencies():
    ray = compile_group("ray", [RAY / f"{name}.c" for name in
                        "rcore rshapes rtextures rtext rmodels raudio rglfw".split()],
                        "-w", "-DPLATFORM_DESKTOP_GLFW", "-DGRAPHICS_API_OPENGL_33",
                        "-DSUPPORT_GPU_SKINNING=1", "-DSUPPORT_SCREEN_CAPTURE=0")
    box = compile_group("box", sorted((BOX / "src").glob("*.c")), "-w", "-DNDEBUG")
    imgui = compile_group("imgui", sorted(IMGUI.glob("*.cpp")), "-w")
    bridge = compile_group("bridge", [BRIDGE / "rlImGui.cpp"], "-DNO_FONT_AWESOME")
    return ray + box + imgui + bridge


def bundle(exe):
    output = Path("build")
    licenses = output / "licenses"
    licenses.mkdir(parents=True, exist_ok=True)
    for name, path in {"raylib": RAY.parent / "LICENSE", "imgui": IMGUI / "LICENSE.txt",
                       "rlimgui": BRIDGE / "LICENSE", "box3d": BOX / "LICENSE"}.items():
        shutil.copy2(path, licenses / f"{name}.txt")
    shutil.copytree("assets", output / "assets", dirs_exist_ok=True)
    shutil.copy2(exe, output / exe.name)
    print("Built", (output / exe.name).resolve(), flush=True)


def build(mode):
    deps = dependencies()
    if mode == "deps":
        return
    game = compile_group("game", sorted(Path("src").glob("*.c")), "-Wall", "-Wextra")
    gui = compile_group("gui", [Path("src/gui.cpp")], "-DNO_FONT_AWESOME", "-Wall", "-Wextra")
    exe = OBJ / "worst.exe"
    subprocess.run([zig, "c++", *TARGET, "-static", "-Wl,--stack,8388608", "-Wl,--subsystem,windows",
                    "-o", exe, *game, *gui, *deps, *LIBS], check=True)
    bundle(exe)
    if mode == "test":
        tests = compile_group("test", [Path("tests/test.c")], "-Wall", "-Wextra")
        test = OBJ / "test.exe"
        logic = [OBJ / f"game-{name}.o" for name in ("game", "console", "kingdom", "apples", "quests", "save", "lessons", "shop")]
        subprocess.run([zig, "c++", *TARGET, "-static", "-o", test, *tests, *logic, *deps, *LIBS], check=True)
        subprocess.run([*runner, test], check=True)
    if mode == "render":
        subprocess.run([*runner, "build/worst.exe", "--capture"], check=True, timeout=30)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["build", "deps", "test", "render"], nargs="?", default="build")
    args = parser.parse_args()
    OBJ.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault("ZIG_GLOBAL_CACHE_DIR", str((OBJ / "cache").resolve()))
    zig = compiler(os.environ.get("ZIG"))
    runner = [] if os.name == "nt" else ["wine"]
    build(args.mode)
