param(
    [string] $WorkDir = (Join-Path ([System.IO.Path]::GetTempPath()) 'ourpaint-static'),
    [string] $OutputDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'dist-standalone'),
    [ValidateRange(1, 64)] [int] $Jobs = 4
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repo = Split-Path -Parent $PSScriptRoot
$qtVersion = '6.4.3'
$qtSourceName = "qt-everywhere-src-$qtVersion"
$qtArchiveName = "$qtSourceName.tar.xz"
$qtArchiveHash = '29a7eebdbba0ea57978dea6083709c93593a60f0f3133a3de08b9571ee8eaab4'

function Invoke-Checked {
    param([string] $Program, [string[]] $Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    throw 'Open an x64 Visual Studio Developer PowerShell before running this script.'
}
foreach ($tool in @('cmake.exe', 'ninja.exe', 'ctest.exe', 'cl.exe', 'dumpbin.exe', 'tar.exe', 'curl.exe')) {
    Get-Command $tool -ErrorAction Stop | Out-Null
}

$WorkDir = (New-Item -ItemType Directory -Force -Path $WorkDir).FullName
$OutputDir = (New-Item -ItemType Directory -Force -Path $OutputDir).FullName
$archive = Join-Path $WorkDir $qtArchiveName
$source = Join-Path $WorkDir $qtSourceName
$qtBuild = Join-Path $WorkDir 'qt-build'
$prefix = Join-Path $WorkDir 'qt-install'
$appBuild = Join-Path $WorkDir 'app-build'
$staging = Join-Path $WorkDir 'install'
$stamp = Join-Path $prefix '.ourpaint-qt-static-v1'

if (!(Test-Path -LiteralPath $stamp -PathType Leaf)) {
    if (!(Test-Path -LiteralPath $archive -PathType Leaf)) {
        Invoke-Checked curl.exe @('--fail', '--location', '--retry', '3', '--output', $archive,
            "https://download.qt.io/archive/qt/6.4/$qtVersion/single/$qtArchiveName")
    }
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $qtArchiveHash) {
        throw 'Qt source archive SHA-256 mismatch; remove the archive and retry.'
    }
    if (!(Test-Path -LiteralPath (Join-Path $source 'configure.bat') -PathType Leaf)) {
        Invoke-Checked tar.exe @('-xf', $archive, '-C', $WorkDir)
    }
    New-Item -ItemType Directory -Force -Path $qtBuild | Out-Null
    Push-Location $qtBuild
    try {
        Invoke-Checked (Join-Path $source 'configure.bat') @(
            '-opensource', '-confirm-license', '-release', '-static', '-static-runtime',
            '-nomake', 'examples', '-nomake', 'tests', '-prefix', $prefix,
            '-submodules', 'qtbase,qtsvg,qttools', '--',
            '-DFEATURE_assistant=OFF', '-DFEATURE_designer=OFF',
            '-DFEATURE_clang=OFF', '-DFEATURE_clangcpp=OFF')
    } finally {
        Pop-Location
    }
    Invoke-Checked cmake.exe @('--build', $qtBuild, '--parallel', "$Jobs")
    Invoke-Checked cmake.exe @('--install', $qtBuild)
    New-Item -ItemType File -Force -Path $stamp | Out-Null
}

Invoke-Checked cmake.exe @('-S', $repo, '-B', $appBuild, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release', "-DCMAKE_PREFIX_PATH=$prefix",
    '-DOURPAINT_STATIC_BUILD=ON', '-DBUILD_TESTING=ON')
Invoke-Checked cmake.exe @('--build', $appBuild, '--parallel', "$Jobs")
Invoke-Checked ctest.exe @('--test-dir', $appBuild, '--output-on-failure', '--no-tests=error')
Invoke-Checked cmake.exe @('--install', $appBuild, '--prefix', $staging)

$exe = Join-Path $staging 'bin/OurPaintApp.exe'
$dependencies = & dumpbin.exe /DEPENDENTS $exe
if ($LASTEXITCODE -ne 0) { throw 'Could not inspect the standalone EXE imports.' }
$dependencies | Write-Output
$dlls = @($dependencies | ForEach-Object {
    if ($_ -match '^\s*([^\s]+\.dll)\s*$') { $Matches[1] }
})
if ($dlls.Count -eq 0) { throw 'No imports found in dumpbin output.' }
foreach ($dll in $dlls) {
    if ($dll -match '^(Qt[56]|vcruntime|msvcp|msvcr|concrt|libstdc\+\+|libgcc|libwinpthread)' -or
        ($dll -notmatch '^(api|ext)-ms-win-' -and
            !(Test-Path -LiteralPath (Join-Path "$env:SystemRoot/System32" $dll) -PathType Leaf))) {
        throw "Unexpected non-system DLL: $dll"
    }
}

$smoke = Join-Path $WorkDir ([guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $smoke | Out-Null
$smokeExe = Join-Path $smoke 'OurPaintApp.exe'
Copy-Item -LiteralPath $exe -Destination $smokeExe
$oldPath = $env:PATH
$process = $null
try {
    $env:PATH = "$env:SystemRoot/System32;$env:SystemRoot"
    $process = Start-Process -FilePath $smokeExe -WorkingDirectory $smoke -PassThru
    if ($process.WaitForExit(3500)) {
        throw "The isolated EXE quit early with code $($process.ExitCode)."
    }
    if ($process.CloseMainWindow()) { $null = $process.WaitForExit(3000) }
} finally {
    $env:PATH = $oldPath
    if ($process -and !$process.HasExited) { Stop-Process -Id $process.Id }
    Remove-Item -LiteralPath $smoke -Force -Recurse
}

Copy-Item -LiteralPath $exe -Destination (Join-Path $OutputDir 'OurPaint-windows-x64.exe') -Force
