$ErrorActionPreference = 'Stop'

function Invoke-Checked {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed (exit $LASTEXITCODE)"
    }
}

function Get-VerifiedFile {
    param([string]$Url, [string]$Path, [string]$Sha256)
    if (!(Test-Path -LiteralPath $Path) -or (Get-FileHash -LiteralPath $Path).Hash -ne $Sha256) {
        Invoke-Checked curl.exe @('--fail', '--location', '--silent', '--show-error', $Url, '--output', $Path)
    }
    if ((Get-FileHash -LiteralPath $Path).Hash -ne $Sha256) {
        throw "SHA-256 mismatch for $Url"
    }
}

$pins = Get-Content -LiteralPath "$PSScriptRoot/pins.json" -Raw | ConvertFrom-Json
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$scratch = "$root/artifacts/wrong-systems"
$install = "$root/external/wrong-systems"
$licenses = "$install/licenses"
$target = 'x86_64-pc-windows-msvc'
New-Item -ItemType Directory -Force $scratch, $licenses | Out-Null

$archive = "$scratch/hullyeah.zip"
Get-VerifiedFile $pins.hullyeah.archive $archive $pins.hullyeah.sha256
Expand-Archive -LiteralPath $archive -DestinationPath $scratch -Force
$release = "$scratch/$($pins.hullyeah.directory)"
Copy-Item -LiteralPath "$release/hullyeah.exe" -Destination $install
Copy-Item -LiteralPath "$release/LICENSE" -Destination "$licenses/hullyeah-LICENSE"
Invoke-Checked "$install/hullyeah.exe" @('--version')

$env:RUSTUP_HOME = "$install/rustup"
$env:CARGO_HOME = "$install/cargo"
$cargo = "$env:CARGO_HOME/bin/cargo.exe"
$toolchain = $pins.rust.toolchain
if (!(Test-Path -LiteralPath $cargo)) {
    $installer = "$scratch/rustup-init.exe"
    Get-VerifiedFile $pins.rust.installer $installer $pins.rust.sha256
    Invoke-Checked $installer @('-y', '--no-modify-path', '--profile', 'minimal', '--default-host', $target, '--default-toolchain', $toolchain)
}
elseif (!(Test-Path -LiteralPath "$env:RUSTUP_HOME/toolchains/$toolchain/bin/cargo.exe")) {
    Invoke-Checked "$env:CARGO_HOME/bin/rustup.exe" @('toolchain', 'install', $toolchain, '--profile', 'minimal')
}

foreach ($source in $pins.sources) {
    $name = $source.name
    $checkout = "$scratch/$name-$($source.revision)"
    $build = "$scratch/target/$name"
    if (!(Test-Path -LiteralPath "$checkout/.git")) {
        Invoke-Checked git.exe @('init', '--quiet', $checkout)
    }
    Invoke-Checked git.exe @('-C', $checkout, 'fetch', '--quiet', '--depth', '1',
        "https://github.com/wrong-nebula/$name.git", $source.revision)
    Invoke-Checked git.exe @('-C', $checkout, '-c', 'core.autocrlf=false',
        'checkout', '--quiet', '--detach', $source.revision)
    Invoke-Checked git.exe @('-C', $checkout, 'diff', '--quiet', 'HEAD')
    Invoke-Checked $cargo @("+$toolchain", 'build', '--locked', '--release', '--target', $target,
        '--manifest-path', "$checkout/Cargo.toml", '--target-dir', $build,
        '--package', "$name-cli", '--bin', $name)
    Copy-Item -LiteralPath "$build/$target/release/$name.exe" -Destination $install
    Get-ChildItem -LiteralPath $checkout -Filter 'LICENSE*' -File | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination "$licenses/$name-$($_.Name)"
    }
    Invoke-Checked "$install/$name.exe" @('spec') | Out-Null
    Write-Host "Installed $name at $($source.revision)"
}
