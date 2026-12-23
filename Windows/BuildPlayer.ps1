# Run in PowerShell with the path to an unpacked Prison Manor v1.0.0 and UE 5.8.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)] [string] $Project,
    [Parameter(Mandatory=$true)] [string] $EngineRoot,
    [Parameter(Mandatory=$true)] [string] $OutputRoot,
    [switch] $Resume
)
$ErrorActionPreference = 'Stop'
$Project = (Resolve-Path -LiteralPath $Project).Path
$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
$OutputRoot = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
$Editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$UAT = Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
$Stage = Join-Path $OutputRoot 'PrisonManor'
$Descriptor = Join-Path $Stage 'PrisonManor.uproject'
$Marker = Join-Path $Stage '.manor-player-stage'
$Archive = Join-Path $OutputRoot 'Output'
$MapTool = Join-Path $PSScriptRoot 'Tools/PrepareMap.py'

$descriptors = @(Get-ChildItem -LiteralPath $Project -File -Filter *.uproject)
if ($descriptors.Count -ne 1) { throw 'Select the folder containing the single v1.0.0 .uproject file.' }
foreach ($file in @($Editor, $UAT, "$Project/Content/Manor/Manor.umap", "$Project/Content/Python/Paths.json", "$Project/Config/DefaultEngine.ini", "$Project/Config/DefaultInput.ini", "$Project/Config/DefaultScalability.ini")) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
if ($OutputRoot -match '\s' -or $MapTool -match '\s') {
    throw 'For commandlet compatibility use paths without spaces for the checkout and build output.'
}
if ($OutputRoot.StartsWith($Project + '\', [StringComparison]::OrdinalIgnoreCase) -or $Project -eq $Stage -or $Project -eq $OutputRoot) {
    throw 'Keep player builds separate from the source project.'
}

if (!$Resume) {
    $count = @(Get-ChildItem -LiteralPath "$Project/Content/Manor" -File -Recurse -Filter *.uasset).Count
    if ($count -lt 2653) { throw "Only $count assets found. Extract all four UE5 v1.0.0 archives into the same folder." }
    if (Test-Path -LiteralPath $Stage) { throw 'Choose a fresh output directory. To rebuild a prepared player use -Resume.' }
    New-Item -Path "$Stage/Content/Python" -ItemType Directory -Force | Out-Null
    New-Item -Path $Marker -ItemType File | Out-Null
    Copy-Item -LiteralPath $descriptors[0].FullName -Destination $Descriptor
    Copy-Item -LiteralPath "$Project/Content/Manor" -Destination "$Stage/Content" -Recurse
    Copy-Item -LiteralPath "$Project/Content/Python/Paths.json" -Destination "$Stage/Content/Python"
    New-Item -Path "$Stage/Config" -ItemType Directory | Out-Null
    foreach ($ini in 'DefaultEngine.ini','DefaultInput.ini','DefaultScalability.ini') {
        Copy-Item -LiteralPath "$Project/Config/$ini" -Destination "$Stage/Config"
    }
    $previousStage = $env:MANOR_PLAYER_STAGE
    try {
        $env:MANOR_PLAYER_STAGE = $Stage
        & $Editor $Descriptor -run=pythonscript "-script=$MapTool" -unattended -nosplash -nop4 -nullrhi -nosound -NoLiveCoding -stdout -FullStdOutLogOutput
        if ($LASTEXITCODE -ne 0) { throw 'Map preparation failed. Check the editor log.' }
    } finally {
        $env:MANOR_PLAYER_STAGE = $previousStage
    }
    Set-Content -LiteralPath $Marker -Value 'PrisonManor v1.0.0 prepared' -Encoding ascii
}
if (!(Test-Path -LiteralPath $Marker) -or (Get-Content -LiteralPath $Marker -TotalCount 1) -ne 'PrisonManor v1.0.0 prepared') {
    throw 'A prepared staging directory is required.'
}
& "$PSScriptRoot/Tools/StageRuntime.ps1" -Stage $Stage
& $UAT BuildCookRun "-project=$Descriptor" -noP4 -unattended -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -package -archive "-archivedirectory=$Archive" -map=/Game/Manor/Manor -prereqs -nodebuginfo -AdditionalCookerOptions=-CoreLimit=8 -UbtArgs=-MaxParallelActions=4
if ($LASTEXITCODE -ne 0) { throw 'Player packaging failed.' }
$exe = Join-Path $Archive 'Windows/PrisonManor.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'No Windows launcher produced.' }
Write-Output "Player ready at $exe"
