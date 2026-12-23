# Build the release profile and package a player zip for Windows x64 (no ROM inside).
# Usage: tools\package.ps1 -Rom "C:\path\Friday the 13th (USA).nes" -Version X.Y.Z
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][string]$Version,
    [string]$OutputDirectory,
    [int]$Jobs = 8
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $root 'release' }
$buildDir = Join-Path $root 'build_release'

# Check the ROM (size, header, mapper, CRC32, SHA-256) before anything is generated.
& python (Join-Path $PSScriptRoot 'verify_rom.py') $Rom
if ($LASTEXITCODE -ne 0) {
    throw 'ROM check failed: use your own Friday the 13th (USA).nes (65,552 bytes, CRC32 DF4D7414).'
}

# MinGW toolchain (MSYS2 UCRT64 or MINGW64) and its SDL2 CMake package.
if (-not $env:NESRECOMP_MINGW_BIN) {
    foreach ($candidate in 'C:\msys64\ucrt64\bin', 'C:\msys64\mingw64\bin') {
        if (Test-Path -LiteralPath (Join-Path $candidate 'gcc.exe')) { $env:NESRECOMP_MINGW_BIN = $candidate; break }
    }
}
if (-not $env:NESRECOMP_MINGW_BIN) {
    throw 'MinGW was not found: install MSYS2 UCRT64 (gcc, g++, ninja, SDL2) or set NESRECOMP_MINGW_BIN.'
}
$mingwPrefix = Split-Path -Parent $env:NESRECOMP_MINGW_BIN
$sdl2Dir = Join-Path $mingwPrefix 'lib/cmake/SDL2'
if (-not (Test-Path -LiteralPath $sdl2Dir)) {
    throw "SDL2 CMake package not found at $sdl2Dir (install the SDL2 package for your MSYS2 environment)."
}
$cmakeArgs = @(
    "-DSDL2_DIR=$($sdl2Dir -replace '\\', '/')",
    "-DNESRECOMP_GAME_VERSION:STRING=$Version",
    '-DNESRECOMP_BUILD_INPUT_PATHS=OFF',
    '-DNESRECOMP_NET_ICE=ON'
)

# 1. Build the optimized release profile. The link-time build record carries
# the source commit, so relink when its snapshot is older than the current tree.
$buildScript = Join-Path $root 'nesrecomp\tools\build_cycle_windows.ps1'
$recordFile = Join-Path $buildDir 'nesrecomp-build-records\Friday13thRecomp-Release.json'
$exeFile = Join-Path $buildDir 'Friday13thRecomp.exe'
function Invoke-ReleaseBuild {
    & $buildScript -ProjectRoot $root -Rom $Rom -BuildDir $buildDir -Toolchain MinGW `
        -BuildProfile release -CMakeArgs $cmakeArgs -Jobs $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Release build failed.' }
}
function Get-TitleState {
    # A source zip has no .git folder. Skip the Git commit check there so a
    # plain extracted source tree can still build and package.
    if (-not (Test-Path -LiteralPath (Join-Path $root '.git'))) { return $null }
    $git = Get-Command git -ErrorAction SilentlyContinue
    if (-not $git) { return $null }
    $previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        $head = (& $git.Source -C $root rev-parse --verify HEAD 2>$null | Out-String).Trim()
        if ($LASTEXITCODE -ne 0 -or -not $head) { return $null }
        $status = & $git.Source -C $root status --porcelain --untracked-files=no 2>$null
        if ($LASTEXITCODE -ne 0) { return $null }
        return @{ Commit = $head; Dirty = [bool]$status }
    } finally {
        $ErrorActionPreference = $previous
    }
}
function Test-BuildRecord($State) {
    if (-not $State) { return $true }
    if (-not (Test-Path -LiteralPath $recordFile)) { return $false }
    $title = (Get-Content -LiteralPath $recordFile -Raw | ConvertFrom-Json).sources.title
    return ($title.commit -eq $State.Commit -and [bool]$title.dirty -eq $State.Dirty)
}
$titleState = Get-TitleState
Invoke-ReleaseBuild
if (-not (Test-BuildRecord $titleState) -and (Test-Path -LiteralPath $exeFile)) {
    # Ninja skips the link when only the commit changed, which leaves the old
    # BUILD.json. Remove the executable so the link runs and records the commit.
    Remove-Item -LiteralPath $exeFile -Force
    Invoke-ReleaseBuild
}
if (-not (Test-BuildRecord $titleState)) {
    throw 'Release build record does not match the current title commit.'
}

# 2. GNU runtime license files for the packager.
#    Newer MSYS2 gcc packages (gcc 16) moved these files out of
#    share/licenses/gcc-libs, which the engine packager expects. Build a small
#    prefix with the same layout from the files the toolchain has now, and
#    point the packager's compiler lookup at it for this run only.
$prefix = Join-Path $buildDir 'package-prefix'
$licRoot = Join-Path $prefix 'share/licenses'
$gccLibs = Join-Path $licRoot 'gcc-libs'
New-Item -ItemType Directory -Path $gccLibs -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $licRoot 'libwinpthread') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $licRoot 'SDL2') -Force | Out-Null
function Copy-FirstLicense([string[]]$Candidates, [string]$Destination) {
    foreach ($candidate in $Candidates) {
        if (Test-Path -LiteralPath $candidate) { Copy-Item -LiteralPath $candidate -Destination $Destination -Force; return }
    }
    throw "No license file found for $Destination (looked in: $($Candidates -join ', '))"
}
$src = Join-Path $mingwPrefix 'share/licenses'
Copy-FirstLicense @((Join-Path $src 'libiconv/COPYING.LIB'), (Join-Path $src 'libquadmath/COPYING.LIB')) (Join-Path $gccLibs 'COPYING.LIB')
Copy-FirstLicense @((Join-Path $src 'gcc/COPYING.RUNTIME'), (Join-Path $src 'libgcc/COPYING.RUNTIME')) (Join-Path $gccLibs 'COPYING.RUNTIME')
Copy-FirstLicense @((Join-Path $src 'gcc/COPYING3'), (Join-Path $src 'libgcc/COPYING3')) (Join-Path $gccLibs 'COPYING3')
Copy-FirstLicense @((Join-Path $src 'libwinpthread/COPYING'), (Join-Path $src 'winpthreads/COPYING')) (Join-Path $licRoot 'libwinpthread/COPYING')
Copy-FirstLicense @((Join-Path $src 'SDL2/LICENSE.txt'), (Join-Path $src 'sdl2-compat/LICENSE.txt'),
                   (Join-Path $src 'SDL3/LICENSE.txt'), (Join-Path $src 'sdl3/LICENSE.txt')) (Join-Path $licRoot 'SDL2/LICENSE.txt')
@"
GNU runtime libraries bundled with this program (MinGW-w64 / GCC):
  libgcc_s_seh-1.dll, libstdc++-6.dll, libwinpthread-1.dll

They are distributed under the GNU General Public License version 3 with the
GCC Runtime Library Exception (COPYING3, COPYING.RUNTIME), the GNU Lesser
General Public License version 2.1 (COPYING.LIB), and the MIT-style
libwinpthread license (see libwinpthread-COPYING.txt). The MinGW-w64 runtime
parts are under the Zope Public License 2.1 and other licenses listed in the
toolchain's share/licenses/crt directory.
"@ | Set-Content -LiteralPath (Join-Path $gccLibs 'README') -Encoding ASCII

$cacheFile = Join-Path $buildDir 'CMakeCache.txt'
$cacheOriginal = [IO.File]::ReadAllText($cacheFile)
$cachePatched = [regex]::Replace($cacheOriginal, '(?m)^CMAKE_CXX_COMPILER:[^=\r\n]+=.*$',
    'CMAKE_CXX_COMPILER:STRING=' + ((Join-Path $prefix 'bin/g++.exe') -replace '\\', '/'))
if ($cachePatched -eq $cacheOriginal) { throw 'Could not find CMAKE_CXX_COMPILER in the build cache.' }
try {
    [IO.File]::WriteAllText($cacheFile, $cachePatched)
    # 3. Stage, check and zip with the engine packager (no rebuild).
    & (Join-Path $root 'nesrecomp\tools\package_cycle_windows.ps1') `
        -ProjectRoot $root -Target Friday13thRecomp -Title "Friday the 13th Recomp" `
        -BuildDir $buildDir -Toolchain MinGW -OutputDirectory $OutputDirectory `
        -ArchiveName "Friday13thRecomp-v$Version-Windows-x64.zip" -SkipBuild `
        -AdditionalFiles @{ 'recomplauncher.json' = (Join-Path $root 'recomplauncher.json')
                            'README.md' = (Join-Path $root 'README.md')
                            'docs/VALIDATION.md' = (Join-Path $root 'docs/VALIDATION.md')
                            'LICENSE' = (Join-Path $root 'LICENSE')
                            'licenses/RecompAchievements-LICENSE.txt' = (Join-Path $root 'rl-achievements\LICENSE')
                            'licenses/rcheevos-LICENSE.txt' = (Join-Path $root 'rl-achievements\sdk\third_party\rcheevos\LICENSE')
                            'licenses/cJSON-LICENSE.txt' = (Join-Path $root 'rl-achievements\sdk\third_party\cjson\LICENSE') }
    if ($LASTEXITCODE -ne 0) { throw 'Packaging failed.' }
} finally {
    [IO.File]::WriteAllText($cacheFile, $cacheOriginal)
}
