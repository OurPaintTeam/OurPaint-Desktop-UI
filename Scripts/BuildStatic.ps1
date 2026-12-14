param(
    [string] $MingwBin,
    [string] $NinjaPath,
    [ValidateRange(1, 64)]
    [int] $Jobs = [Math]::Min(4, [Environment]::ProcessorCount),
    [switch] $RunTests
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$QT_VERSION = '6.11.0'
$DOWNLOAD_BASE = "https://ftp.fau.de/qtproject/archive/qt/6.11/$QT_VERSION/submodules"
$SOURCE_HASHES = [ordered]@{
    qtbase = '231ad85979864d914dc9568a1b71c91d6cf20d7b2021d059103bf0eb51cb755e'
    qtsvg = 'dfa8d653be07087d9407ed4a4ebae847f8953e0b7abd829f089803ab652a30e6'
    qttools = 'cfb1993d7a10848965b01b9cf33a54b8a4ba4e5e3a6d28d59483e73f10d9fc76'
}
$projectRoot = Split-Path -Parent $PSScriptRoot
$buildRoot = Join-Path $projectRoot 'Build/Static'
$dependencies = Join-Path $buildRoot 'Dependencies'
$archives = Join-Path $dependencies 'Archives'
$sources = Join-Path $dependencies 'Source'
$qtInstall = Join-Path $dependencies "Qt/$QT_VERSION"
$appBuild = Join-Path $buildRoot 'AppBuild'
$distribution = Join-Path $buildRoot 'Standalone'

function runCommand([string] $program, [string[]] $arguments) {
    & $program @arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$program failed with exit code $LASTEXITCODE."
    }
}

# Prefer the MinGW kit shipped with Qt when it is available.
$qmake = Get-Command qmake.exe -ErrorAction SilentlyContinue
if ($qmake) {
    $qtKit = Split-Path -Parent (Split-Path -Parent $qmake.Source)
    $qtTools = [IO.Path]::GetFullPath((Join-Path $qtKit '../../Tools'))
    if (-not $MingwBin -and (Test-Path -LiteralPath $qtTools)) {
        $compiler = Get-ChildItem -LiteralPath $qtTools -Directory -Filter 'mingw*_64' |
            Sort-Object Name -Descending | Select-Object -First 1
        if ($compiler) {
            $MingwBin = Join-Path $compiler.FullName 'bin'
        }
    }
    if (-not $NinjaPath) {
        $qtNinja = Join-Path $qtTools 'Ninja/ninja.exe'
        if (Test-Path -LiteralPath $qtNinja) {
            $NinjaPath = $qtNinja
        }
    }
}
if (-not $MingwBin) {
    $MingwBin = Split-Path -Parent (Get-Command g++.exe -ErrorAction Stop).Source
}
if (-not $NinjaPath) {
    $NinjaPath = (Get-Command ninja.exe -ErrorAction Stop).Source
}
$MingwBin = (Resolve-Path -LiteralPath $MingwBin).Path
$NinjaPath = (Resolve-Path -LiteralPath $NinjaPath).Path
$cmake = (Get-Command cmake.exe -ErrorAction Stop).Source
$ctest = (Get-Command ctest.exe -ErrorAction Stop).Source
$curl = (Get-Command curl.exe -ErrorAction Stop).Source
$tar = (Get-Command tar.exe -ErrorAction Stop).Source
$cCompiler = Join-Path $MingwBin 'gcc.exe'
$cxxCompiler = Join-Path $MingwBin 'g++.exe'
$objdump = Join-Path $MingwBin 'objdump.exe'
foreach ($tool in @($cCompiler, $cxxCompiler, $objdump)) {
    if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) {
        throw "Missing MinGW tool: $tool"
    }
}

$originalPath = $env:PATH
try {
    $env:PATH = "$MingwBin;$(Split-Path -Parent $NinjaPath);$originalPath"
    New-Item -ItemType Directory -Force -Path $archives, $sources | Out-Null
    foreach ($module in $SOURCE_HASHES.Keys) {
        $archiveName = "$module-everywhere-src-$QT_VERSION.tar.xz"
        $archive = Join-Path $archives $archiveName
        if (-not (Test-Path -LiteralPath $archive)) {
            runCommand $curl @('--fail', '--location', '--retry', '2', '--connect-timeout', '20',
                '--output', $archive, "$DOWNLOAD_BASE/$archiveName")
        }
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $SOURCE_HASHES[$module]) {
            throw "SHA-256 mismatch for $archiveName. Remove the archive and retry."
        }
        $source = Join-Path $sources "$module-everywhere-src-$QT_VERSION"
        $extracted = Join-Path $source '.OurPaintExtracted'
        if (-not (Test-Path -LiteralPath $extracted)) {
            runCommand $tar @('-xf', $archive, '-C', $sources)
            New-Item -ItemType File -Force -Path $extracted | Out-Null
        }
    }

    $commonArguments = @('-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM=$NinjaPath",
        "-DCMAKE_C_COMPILER=$cCompiler", "-DCMAKE_CXX_COMPILER=$cxxCompiler",
        '-DCMAKE_BUILD_TYPE=Release', "-DCMAKE_INSTALL_PREFIX=$qtInstall",
        '-DBUILD_SHARED_LIBS=OFF', '-DQT_BUILD_EXAMPLES=OFF', '-DQT_BUILD_TESTS=OFF')
    $baseBuild = Join-Path $dependencies 'QtBaseBuild'
    Write-Host 'Building static Qt Base...'
    runCommand $cmake (@('-S', (Join-Path $sources "qtbase-everywhere-src-$QT_VERSION"),
        '-B', $baseBuild) + $commonArguments + @(
        '-DFEATURE_static_runtime=ON', '-DINPUT_opengl=desktop',
        '-DFEATURE_network=OFF', '-DFEATURE_windeployqt=OFF',
        '-DFEATURE_sql=OFF', '-DFEATURE_dbus=OFF',
        '-DFEATURE_printsupport=OFF', '-DFEATURE_concurrent=OFF',
        '-DFEATURE_openssl=OFF', '-DFEATURE_icu=OFF', '-DFEATURE_zstd=OFF',
        '-DFEATURE_system_zlib=OFF', '-DFEATURE_system_pcre2=OFF',
        '-DFEATURE_system_freetype=OFF', '-DFEATURE_system_harfbuzz=OFF',
        '-DFEATURE_system_png=OFF', '-DFEATURE_system_jpeg=OFF',
        '-DFEATURE_system_doubleconversion=OFF'))
    runCommand $cmake @('--build', $baseBuild, '--parallel', "$Jobs")
    runCommand $cmake @('--install', $baseBuild)

    foreach ($module in @('qtsvg', 'qttools')) {
        Write-Host "Building static $module..."
        $moduleBuild = Join-Path $dependencies "$module-Build"
        $moduleArguments = @('-S', (Join-Path $sources "$module-everywhere-src-$QT_VERSION"),
            '-B', $moduleBuild) + $commonArguments + @("-DCMAKE_PREFIX_PATH=$qtInstall")
        if ($module -eq 'qttools') {
            $moduleArguments += @('-DFEATURE_assistant=OFF', '-DFEATURE_designer=OFF',
                '-DFEATURE_linguist=ON', '-DFEATURE_qdoc=OFF',
                '-DFEATURE_distancefieldgenerator=OFF', '-DFEATURE_pixeltool=OFF',
                '-DFEATURE_qdbus=OFF', '-DFEATURE_qev=OFF',
                '-DFEATURE_qtattributionsscanner=OFF', '-DFEATURE_qtdiag=OFF',
                '-DFEATURE_qtplugininfo=OFF')
        }
        runCommand $cmake $moduleArguments
        runCommand $cmake @('--build', $moduleBuild, '--parallel', "$Jobs")
        runCommand $cmake @('--install', $moduleBuild)
    }

    Write-Host 'Building OurPaint...'
    $testing = if ($RunTests) { 'ON' } else { 'OFF' }
    runCommand $cmake @('-S', $projectRoot, '-B', $appBuild, '-G', 'Ninja',
        "-DCMAKE_MAKE_PROGRAM=$NinjaPath", "-DCMAKE_CXX_COMPILER=$cxxCompiler",
        '-DCMAKE_BUILD_TYPE=Release', "-DCMAKE_PREFIX_PATH=$qtInstall",
        "-DQt6_DIR=$qtInstall/lib/cmake/Qt6", '-DOURPAINT_STATIC_BUILD=ON',
        "-DBUILD_TESTING=$testing", '-DCMAKE_INSTALL_BINDIR=.')
    runCommand $cmake @('--build', $appBuild, '--parallel', "$Jobs")
    if ($RunTests) {
        runCommand $ctest @('--test-dir', $appBuild, '--output-on-failure', '--no-tests=error')
    }
    runCommand $cmake @('--install', $appBuild, '--prefix', $distribution)

    $executable = Join-Path $distribution 'OurPaintApp.exe'
    $imports = & $objdump -p $executable
    if ($LASTEXITCODE -ne 0) {
        throw 'Could not inspect executable dependencies.'
    }
    $dllNames = @($imports | Select-String 'DLL Name:\s*(\S+)' |
        ForEach-Object { $_.Matches[0].Groups[1].Value })
    if ($dllNames.Count -eq 0) {
        throw 'No Windows DLL imports were found; dependency inspection failed.'
    }
    foreach ($dll in $dllNames) {
        if ($dll -match '^(Qt[56]|libgcc|libstdc\+\+|libwinpthread|vcruntime|msvcp)' -or
            -not (Test-Path -LiteralPath (Join-Path $env:SystemRoot "System32/$dll") -PathType Leaf)) {
            throw "The executable still requires an external DLL: $dll"
        }
    }
    $distributionFiles = @(Get-ChildItem -LiteralPath $distribution -Force)
    if ($distributionFiles.Count -ne 1 -or $distributionFiles[0].Name -ne 'OurPaintApp.exe') {
        throw 'The Standalone folder contains unexpected files. Use an empty folder and reinstall.'
    }
    Write-Host "Standalone executable: $executable"
    Write-Host "Windows system DLLs only: $($dllNames -join ', ')"
} finally {
    $env:PATH = $originalPath
}
