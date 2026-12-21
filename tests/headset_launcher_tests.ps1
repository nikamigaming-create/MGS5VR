$ErrorActionPreference='Stop'
$mgsTool=Join-Path (Split-Path -Parent $PSScriptRoot) 'tools\launch-headset.ps1'
$mgsFixture=Join-Path ([IO.Path]::GetTempPath()) ('mgs5vr-headset-'+[guid]::NewGuid().ToString('N'))
$mgsNames=@('XR_RUNTIME_JSON','XR_API_LAYER_PATH','XR_ENABLE_API_LAYERS','OPENXR_SIMULATOR_HEADLESS','SteamAppId','SteamGameId')
$mgsOriginal=@{}
foreach ($mgsName in $mgsNames) { $mgsOriginal[$mgsName]=[Environment]::GetEnvironmentVariable($mgsName,'Process') }
$mgsLaunches=[Collections.Generic.List[object]]::new()
$mgsRunning=$false; $mgsFailLaunch=$false
$mgsSavedHeadset=$null
function Assert([bool]$mgsOk,[string]$mgsWhy) { if (-not $mgsOk) { throw $mgsWhy } }
function Refuses([scriptblock]$mgsAction,[string]$mgsPattern) {
    try { & $mgsAction } catch { if ($_.Exception.Message -notlike $mgsPattern) { throw }; return }
    throw ('Expected rejection: '+$mgsPattern)
}
function Get-Process {
    [CmdletBinding()]param([string]$Name)
    if ($Name -eq 'steam') { return [pscustomobject]@{Id=123} }
    if ($mgsRunning) { $mgsProcess=New-Object PSObject; $mgsProcess | Add-Member ScriptMethod WaitForExit { param($ms) $false }; return $mgsProcess }
}
function Get-ItemProperty {
    [CmdletBinding()]param([string]$LiteralPath)
    return [pscustomobject]@{ActiveRuntime=$mgsSim; PreviousActiveRuntime=$mgsPhysical; HeadsetRuntime=$mgsSavedHeadset; TppExe=(Join-Path $mgsFixture 'mgsvtpp.exe')}
}
function Start-Process {
    param([string]$FilePath,[string]$WorkingDirectory,[string]$WindowStyle,[switch]$PassThru)
    Assert ($FilePath -eq (Join-Path $mgsFixture $expectedExe)) 'Must launch the selected game, never restart Steam.'
    Assert ($WorkingDirectory -eq $mgsFixture) 'Game working directory changed.'
    $mgsLaunches.Add(@{runtime=$env:XR_RUNTIME_JSON; layers=$env:XR_ENABLE_API_LAYERS; paths=$env:XR_API_LAYER_PATH; headless=$env:OPENXR_SIMULATOR_HEADLESS; appid=$env:SteamAppId; gameid=$env:SteamGameId})
    if ($mgsFailLaunch) { throw 'Authored launch failure' }
    return [pscustomobject]@{Id=456}
}
try {
    $expectedExe='mgsvtpp.exe'
    New-Item -ItemType Directory -Path $mgsFixture | Out-Null
    $mgsOperator=Join-Path $mgsFixture 'operator'; $mgsOther=Join-Path $mgsFixture 'other'
    New-Item -ItemType Directory -Path $mgsOperator,$mgsOther | Out-Null
    [IO.File]::WriteAllText((Join-Path $mgsFixture 'mgsvtpp.exe'),'Authored non-executable test fixture')
    [IO.File]::WriteAllText((Join-Path $mgsOperator 'XrApiLayer_METAX_operator.json'),'{}')
    $mgsSim=Join-Path $mgsFixture 'sim.json'; $mgsPhysical=Join-Path $mgsFixture 'physical.json'
    [IO.File]::WriteAllText($mgsSim,'{"runtime":{"name":"Meta XR Simulator","library_path":"sim.dll"}}')
    [IO.File]::WriteAllText($mgsPhysical,'{"runtime":{"name":"Fixture physical XR","library_path":"physical.dll"}}')
    $env:XR_RUNTIME_JSON=$mgsSim; $env:XR_ENABLE_API_LAYERS='XR_APILAYER_METAX_operator;XR_APILAYER_other'
    $env:XR_API_LAYER_PATH=$mgsOperator+';'+$mgsOther; $env:OPENXR_SIMULATOR_HEADLESS='1'
    [Environment]::SetEnvironmentVariable('SteamAppId',$null,'Process')
    [Environment]::SetEnvironmentVariable('SteamGameId',$null,'Process')
    & $mgsTool -CheckOnly
    Assert ($mgsLaunches.Count -eq 0) 'CheckOnly launched a process.'
    & $mgsTool
    Assert ($mgsLaunches.Count -eq 1) 'Expected exactly one game process.'
    $mgsLaunch=$mgsLaunches[0]
    Assert ($mgsLaunch.runtime -eq $mgsPhysical) 'Inherited simulator runtime reached the game.'
    Assert ($mgsLaunch.appid -eq '287700' -and $mgsLaunch.gameid -eq '287700') 'Direct launch omitted the TPP Steam identity.'
    Assert ($mgsLaunch.layers -eq 'XR_APILAYER_other' -and $mgsLaunch.paths -eq $mgsOther -and -not $mgsLaunch.headless) 'Operator inputs leaked or unrelated layers were removed.'
    Assert ($env:XR_RUNTIME_JSON -eq $mgsSim -and $env:OPENXR_SIMULATOR_HEADLESS -eq '1') 'Calling environment was changed.'
    Assert (-not $env:SteamAppId -and -not $env:SteamGameId) 'Game identity leaked into the caller.'
    Assert (-not (Test-Path -LiteralPath (Join-Path $mgsFixture 'steam_appid.txt'))) 'Launcher must not create or replace Steam identity files.'
    $env:SteamAppId='892970'; $env:SteamGameId='892970'
    & $mgsTool
    $mgsLaunch=$mgsLaunches[1]
    Assert ($mgsLaunch.appid -eq '287700' -and $mgsLaunch.gameid -eq '287700') 'Another game identity reached TPP.'
    Assert ($env:SteamAppId -eq '892970' -and $env:SteamGameId -eq '892970') 'Parent game identity was not restored.'
    # An uninstalled simulator can leave a registry path that no longer exists.
    # The recorded physical runtime must still work without changing the registry.
    $mgsPresentSim=$mgsSim; $mgsSim=Join-Path $mgsFixture 'missing-simulator.json'
    $mgsBeforeMissing=$mgsLaunches.Count
    & $mgsTool -CheckOnly
    Assert ($mgsLaunches.Count -eq $mgsBeforeMissing) 'Missing-runtime dry run launched a process.'
    & $mgsTool
    Assert ($mgsLaunches.Count -eq ($mgsBeforeMissing+1)) 'Stale active runtime blocked the physical launch.'
    Assert ($mgsLaunches[$mgsBeforeMissing].runtime -eq $mgsPhysical) 'Stale active runtime did not select the recorded headset.'
    Assert ($env:XR_RUNTIME_JSON -eq $mgsPresentSim) 'Stale-runtime recovery changed the caller environment.'
    Refuses { & $mgsTool -RuntimeManifest $mgsSim } '*Select your physical headset OpenXR runtime*'
    $mgsPresentPhysical=$mgsPhysical; $mgsPhysical=Join-Path $mgsFixture 'missing-physical.json'
    Refuses { & $mgsTool } '*Select your physical headset OpenXR runtime*'
    Assert ($mgsLaunches.Count -eq ($mgsBeforeMissing+1)) 'No valid headset runtime still launched the game.'
    $mgsPhysical=$mgsPresentPhysical; $mgsSim=$mgsPresentSim
    # A valid global provider can still be wrong for this user's wired Link.
    # Honor the saved headset independently; an explicit argument wins.
    $mgsGlobalProvider=Join-Path $mgsFixture 'global-provider.json'
    [IO.File]::WriteAllText($mgsGlobalProvider,'{"runtime":{"name":"Other physical XR","library_path":"other.dll"}}')
    $mgsSim=$mgsGlobalProvider; $mgsSavedHeadset=$mgsPhysical
    & $mgsTool
    Assert ($mgsLaunches[$mgsLaunches.Count-1].runtime -eq $mgsPhysical) 'Saved headset lost to the global runtime.'
    & $mgsTool -RuntimeManifest $mgsGlobalProvider
    Assert ($mgsLaunches[$mgsLaunches.Count-1].runtime -eq $mgsGlobalProvider) 'Explicit headset did not override the saved preference.'
    $mgsBeforeInvalid=$mgsLaunches.Count
    $mgsSavedHeadset=Join-Path $mgsFixture 'missing-saved-headset.json'
    Refuses { & $mgsTool } '*Select your physical headset OpenXR runtime*'
    $mgsSavedHeadset=$mgsPresentSim
    Refuses { & $mgsTool } '*simulator is not a headset runtime*'
    Assert ($mgsLaunches.Count -eq $mgsBeforeInvalid) 'Invalid saved headset silently fell back to another provider.'
    $mgsSavedHeadset=$null; $mgsSim=$mgsPresentSim
    Refuses { & $mgsTool -RuntimeManifest $mgsSim } '*simulator is not a headset runtime*'
    $mgsRunning=$true
    Refuses { & $mgsTool } '*Close the current MGSV session*'
    $mgsRunning=$false; $mgsFailLaunch=$true
    Refuses { & $mgsTool -RuntimeManifest $mgsPhysical } '*Authored launch failure*'
    Assert ($env:XR_RUNTIME_JSON -eq $mgsSim -and $env:XR_ENABLE_API_LAYERS -eq 'XR_APILAYER_METAX_operator;XR_APILAYER_other') 'Failure did not restore the calling environment.'
    Assert ($env:SteamAppId -eq '892970' -and $env:SteamGameId -eq '892970') 'Failed launch did not restore Steam identity.'
    $mgsFailLaunch=$false
    $expectedExe='MgsGroundZeroes.exe'
    $gzPath=Join-Path $mgsFixture $expectedExe
    [IO.File]::WriteAllText($gzPath,'Ground Zeroes test fixture')
    Refuses { & $mgsTool -GameDir $mgsFixture } '*exactly one*'
    Refuses { & $mgsTool -GameExe $mgsPhysical } '*Choose mgsvtpp*'
    Refuses { & $mgsTool -GameExe $gzPath -RestartSteam } '*already running*'
    & $mgsTool -GameExe $gzPath -RuntimeManifest $mgsPhysical
    Assert ($mgsLaunches[-1].appid -eq '311340' -and $mgsLaunches[-1].gameid -eq '311340') 'Wrong GZ identity.'
    Assert ($env:SteamAppId -eq '892970' -and $env:SteamGameId -eq '892970') 'GZ leaked Steam identity.'
    Write-Output 'Headset launcher: saved-provider precedence, explicit override, invalid-preference refusal, simulator isolation, missing-runtime fallback, Steam identity isolation, unrelated layers, dry run, live-game refusal and failure cleanup passed.'
} finally {
    foreach ($mgsName in $mgsNames) { [Environment]::SetEnvironmentVariable($mgsName,$mgsOriginal[$mgsName],'Process') }
    $mgsResolved=[IO.Path]::GetFullPath($mgsFixture); $mgsTemp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($mgsResolved.StartsWith($mgsTemp,[StringComparison]::OrdinalIgnoreCase) -and [IO.Path]::GetFileName($mgsResolved).StartsWith('mgs5vr-headset-')) {
        if (Test-Path -LiteralPath $mgsResolved) { Remove-Item -LiteralPath $mgsResolved -Recurse -Force }
    }
}
