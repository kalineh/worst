"""Install the project's pinned host compiler into the checkout on first use."""
import hashlib
import os
import platform
import subprocess
import tarfile
import tempfile
from pathlib import Path
from urllib.request import urlopen
from zipfile import ZipFile

VERSION = "0.13.0"
CHECKSUMS = {
    "windows-x86_64": "d859994725ef9402381e557c60bb57497215682e355204d754ee3df75ee3c158",
    "windows-aarch64": "95ff88427af7ba2b4f312f45d2377ce7a033e5e3c620c8caaa396a9aba20efda",
    "linux-x86_64": "d45312e61ebcc48032b77bc4cf7fd6915c11fa16e4aad116b66c9468211230ea",
    "linux-aarch64": "041ac42323837eb5624068acd8b00cd5777dac4cf91179e8dad7a7e90dd0c556",
    "macos-x86_64": "8b06ed1091b2269b700b3b07f8e3be3b833000841bae5aa6a09b1a8b4773effd",
    "macos-aarch64": "46fae219656545dfaf4dce12fb4e8685cec5b51d721beee9389ab4194d43394c",
}


def compiler(override=None):
    if override:
        version = subprocess.check_output([override, "version"], text=True).strip()
        if version != VERSION:
            raise SystemExit(f"Expected Zig {VERSION}, found {version} at {override}")
        return override

    system = platform.system().lower().replace("darwin", "macos")
    arch = platform.machine().lower()
    arch = {"amd64": "x86_64", "arm64": "aarch64"}.get(arch, arch)
    host = f"{system}-{arch}"
    if host not in CHECKSUMS:
        raise SystemExit(f"No pinned Zig download for {host}")
    name = f"zig-{host}-{VERSION}"
    cache = Path(__file__).resolve().parents[1] / "external" / "toolchain"
    target = cache / name
    exe = target / ("zig.exe" if system == "windows" else "zig")
    if exe.is_file():
        return str(exe)

    suffix = ".zip" if system == "windows" else ".tar.xz"
    url = f"https://ziglang.org/download/{VERSION}/{name}{suffix}"
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=cache) as workspace:
        tmp = Path(workspace)
        archive = tmp / (name + suffix)
        print(f"Downloading Zig {VERSION} for {host}", flush=True)
        digest = hashlib.sha256()
        with urlopen(url, timeout=120) as source, archive.open("wb") as output:
            while chunk := source.read(1024 * 1024):
                digest.update(chunk)
                output.write(chunk)
        if digest.hexdigest() != CHECKSUMS[host]:
            raise SystemExit(f"Checksum mismatch for {url}")
        if system == "windows":
            with ZipFile(archive) as package:
                package.extractall(tmp)
        else:
            with tarfile.open(archive) as package:
                package.extractall(tmp)
        try:
            os.rename(tmp / name, target)
        except OSError:
            if not exe.is_file():
                raise
    return str(exe)
