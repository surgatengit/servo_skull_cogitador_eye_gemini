# Build Cogitador's System Update bundle in a build folder without spaces.
#
# Why: since GSP 1.12.1, esp-gsp and espressif/usb generate linker fragments inside the build
# folder, and ESP-IDF (__ldgen_add_fragment_files -> spaces2list) splits their path at the space of
# "1 proyectos", so a build under the project folder fails to link. idf.py resolves junctions, so
# only a real space-free folder works. The bundle target needs ESP-Iris' host Python, which
# mosaico.py normally passes as ESP_IRIS_PYTHON.
#
# Usage (any folder):  pwsh -File tools/build_bundle.ps1 [-BuildDir C:\cogitador-build]
# Install afterwards (needs the owner's "autorizo"), from the workspace root:
#   python mosaico.py iris system-update --bundle C:\cogitador-build\servocraneo_gemini_direct-system-update.irisfw
param(
    [string]$BuildDir = "C:\cogitador-build",
    [string]$IdfPath = "C:\esp\esp-idf-master"
)
$ErrorActionPreference = "Stop"
if ($BuildDir -match " ") { throw "BuildDir must not contain spaces: $BuildDir" }

$project = Split-Path -Parent $PSScriptRoot
$workspace = Resolve-Path (Join-Path $project "..\..")
$tools = Join-Path $workspace "submodule\esp-mosaico-utils\mosaico-tools\tools"

$irisPython = & python -c @"
import sys; sys.path.insert(0, r'$tools')
from pathlib import Path
from mosaico_cli.gateway import iris_environment_root, virtual_environment_python
print(virtual_environment_python(iris_environment_root(Path(r'$workspace\submodule\esp-mosaico-utils\ESP-Iris').resolve())))
"@
if (-not (Test-Path $irisPython)) {
    throw "ESP-Iris host Python not found ($irisPython). Run any 'python mosaico.py iris ...' command once to create it."
}

# Native tools write progress to stderr; rely on exit codes from here on.
$ErrorActionPreference = "Continue"
Push-Location $IdfPath; . .\export.ps1 *> $null; Pop-Location
$env:IDF_CONFIGDEP_ENABLE = "0"
$env:IDF_CCACHE_ENABLE = "0"
Push-Location $project
try {
    idf.py -B $BuildDir "-DESP_IRIS_PYTHON=$irisPython" system-update-bundle
    if ($LASTEXITCODE -ne 0) { throw "idf.py failed with exit code $LASTEXITCODE" }
} finally { Pop-Location }

$bundle = Join-Path $BuildDir "servocraneo_gemini_direct-system-update.irisfw"
Write-Host "Bundle: $bundle"
Write-Host "SHA-256: $((Get-FileHash $bundle).Hash)"
