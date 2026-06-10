param(
    [string]$MsysRoot = "C:\msys64"
)

$ErrorActionPreference = "Stop"

$bash = Join-Path $MsysRoot "usr\bin\bash.exe"
if (-not (Test-Path -LiteralPath $bash)) {
    throw "MSYS2 bash not found at $bash"
}

$pacmanConf = Join-Path $MsysRoot "etc\pacman.conf"
if (-not (Test-Path -LiteralPath $pacmanConf)) {
    throw "MSYS2 pacman.conf not found at $pacmanConf"
}

$conf = Get-Content -LiteralPath $pacmanConf -Raw
if ($conf -notmatch "\[dkp-libs\]") {
    Add-Content -LiteralPath $pacmanConf -Value "`n[dkp-libs]`nServer = https://pkg.devkitpro.org/packages`n"
}

if ($conf -notmatch "\[dkp-windows\]") {
    Add-Content -LiteralPath $pacmanConf -Value "`n[dkp-windows]`nServer = https://pkg.devkitpro.org/packages/windows/`$arch/`n"
}

function Invoke-Msys([string]$Command) {
    & $bash -lc $Command
    if ($LASTEXITCODE -ne 0) {
        throw "MSYS2 command failed with exit code ${LASTEXITCODE}: $Command"
    }
}

Invoke-Msys "pacman-key --init"
Invoke-Msys "pacman-key --populate msys2"
Invoke-Msys "pacman-key --recv-key BC26F752D25B92CE272E0F44F7FD5492264BB9D0 --keyserver keyserver.ubuntu.com"
Invoke-Msys "pacman-key --lsign-key BC26F752D25B92CE272E0F44F7FD5492264BB9D0"
Invoke-Msys "pacman -Sy --needed --noconfirm"
Invoke-Msys "pacman -U --needed --noconfirm https://pkg.devkitpro.org/devkitpro-keyring.pkg.tar.xz"
Invoke-Msys "pacman -S --needed --noconfirm devkit-env dkp-toolchain-vars switch-dev make git python"

"devkitPro/MSYS2 setup completed. Open a new shell or source /etc/profile.d/devkit-env.sh before building."
