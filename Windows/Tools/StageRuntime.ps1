param([Parameter(Mandatory=$true)][string]$Stage)
$ErrorActionPreference = 'Stop'
if (!(Test-Path -LiteralPath (Join-Path $Stage '.manor-player-stage') -PathType Leaf)) {
    throw 'Not an isolated player build.'
}
$Root = Split-Path -Parent $PSScriptRoot
$cfg = Join-Path $Stage 'Config/DefaultEngine.ini'
$ini = [IO.File]::ReadAllText($cfg)
$ini = $ini -replace '(?im)^\s*SecurityToken\s*=.*\r?\n?', ''
$ini = $ini -replace '(?im)^GlobalDefaultGameMode=.*\r?\n?', ''
$ini = $ini.Replace('[/Script/EngineSettings.GameMapsSettings]', "[/Script/EngineSettings.GameMapsSettings]`r`nGlobalDefaultGameMode=/Script/PrisonManor.ManorMode")
if (!$ini.Contains('[DevOptions.Shaders]')) {
    $ini += @"

[DevOptions.Shaders]
NumUnusedShaderCompilingThreads=3
ShaderCompilerCoreCountThreshold=8
PercentageUnusedShaderCompilingThreads=75

"@
}
[IO.File]::WriteAllText($cfg, $ini, [Text.UTF8Encoding]::new($false))
foreach ($name in 'PrisonManor.uproject','Source','Config') {
    Copy-Item -LiteralPath (Join-Path $Root $name) -Destination $Stage -Recurse -Force
}
$runtimeData = @(Get-ChildItem -LiteralPath (Join-Path $Stage 'Content/Python') -Force)
if ($runtimeData.Count -ne 1 -or $runtimeData[0].Name -ne 'Paths.json') {
    throw 'Only Paths.json should be included as runtime data.'
}
