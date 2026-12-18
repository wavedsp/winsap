param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [ValidateSet('x64', 'x86', 'ARM64', 'All')]
    [string]$Platform = 'All'
)

# Builds WinSap with MSBuild from Visual Studio. -Platform All (the default)
# builds bin\x64\<Configuration>\winsap.exe, bin\x86\<Configuration>\winsap32.exe
# and, when the MSVC ARM64 build tools are installed, bin\arm64\<Configuration>\winsap.exe.
$ErrorActionPreference = 'Stop'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path -LiteralPath $vswhere) {
    & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vs) { throw 'Visual Studio with the C++ desktop workload (MSVC x86/x64) is required.' }
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
if (-not (Test-Path -LiteralPath $msbuild)) { throw "MSBuild was not found: $msbuild" }
$solution = Join-Path $PSScriptRoot 'src\winsap.sln'
$platforms = if ($Platform -eq 'All') { @('x64', 'x86', 'ARM64') } else { @($Platform) }

# The newest installed MSVC with a compiler for $arch. MSBuild otherwise takes the
# toolset named by VC\Auxiliary\Build's default files, which can point at an older
# side-by-side MSVC that lacks that compiler.
function Find-Msvc([string]$arch) {
    Get-ChildItem (Join-Path $vs 'VC\Tools\MSVC') -Directory |
        Where-Object { Test-Path (Join-Path $_.FullName "bin\Host*\$arch\cl.exe") } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
}

# The newest platform toolset (v143 for Visual Studio 2022, v145 for 2026, ...) for an
# MSBuild platform, so a newer Visual Studio without the project's v143 still builds it.
function Find-PlatformToolset([string]$msbuildPlatform) {
    Get-ChildItem (Join-Path $vs "MSBuild\Microsoft\VC\*\Platforms\$msbuildPlatform\PlatformToolsets\*") -Directory -ErrorAction SilentlyContinue |
        Where-Object Name -Match '^v\d+$' | Sort-Object { [int]$_.Name.Substring(1) } -Descending |
        Select-Object -First 1 -ExpandProperty Name
}

foreach ($target in $platforms) {
    $msvc = Find-Msvc $target.ToLowerInvariant()
    if (-not $msvc) {
        $message = "The MSVC $target compiler is not installed; add it in the Visual Studio Installer" +
            $(if ($target -eq 'ARM64') { ' ("MSVC C++ ARM64/ARM64EC build tools (Latest)").' } else { '.' })
        if ($Platform -eq 'All' -and $target -eq 'ARM64') { Write-Warning "Skipping ARM64: $message"; continue }
        throw $message
    }
    $toolset = Find-PlatformToolset $(if ($target -eq 'x86') { 'Win32' } else { $target })
    if (-not $toolset) { throw "Visual Studio has no MSBuild platform toolset for $target." }
    & $msbuild $solution /m /nologo /v:minimal "/p:Configuration=$Configuration" "/p:Platform=$target" "/p:PlatformToolset=$toolset" "/p:VCToolsVersion=$msvc"
    if ($LASTEXITCODE -ne 0) { throw "WinSap $Configuration $target build failed." }
    $folder = $target.ToLowerInvariant()
    $name = if ($target -eq 'x86') { 'winsap32.exe' } else { 'winsap.exe' }
    $executable = Join-Path $PSScriptRoot "bin\$folder\$Configuration\$name"
    if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) { throw "The build did not produce $executable" }
    Write-Output "Executable ($target, $toolset, MSVC $msvc): $executable"
}
