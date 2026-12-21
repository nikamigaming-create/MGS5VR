param([string]$PackageRoot = (Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference = 'Stop'
Import-Module Microsoft.PowerShell.Utility
Import-Module Microsoft.PowerShell.Management
$mgsPackage = (Resolve-Path -LiteralPath $PackageRoot).Path
$mgsFixtureParent = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\build'))
$mgsFixtureRoot = Join-Path $mgsFixtureParent ('mgs5vr-installer-test-' + [guid]::NewGuid().ToString('N'))
$mgsAllowedExes = @()
$mgsRunning = $false
$mgsFixtureAssetHashes = @{}

# Only authored, non-executable fixture files receive the supported hash.
# No game process is started or real game installation altered by this test.
function Get-FileHash {
    [CmdletBinding()]param([string]$LiteralPath, [string]$Algorithm)
    if ($mgsFixtureAssetHashes.ContainsKey($LiteralPath)) { return [pscustomobject]@{Hash=$mgsFixtureAssetHashes[$LiteralPath]} }
    if ($LiteralPath -in $mgsAllowedExes) {
        if ([IO.Path]::GetFileName($LiteralPath) -ieq 'MgsGroundZeroes.exe') {
            return [pscustomobject]@{Hash='7460d9dba9b6fe34893b5d330aca201983bb1734844f3688acffcc0ab22a1815'}
        }
        return [pscustomobject]@{Hash='085c2f82d1c963c40b3d2d55786661dfee2b18cbbf388a710c00fa76c5e9bb45'}
    }
    # Compute the real hash independently of this mock and PowerShell's module
    # auto-loader (CTest may inherit a different PSModulePath from its host).
    $mgsStream=[IO.File]::OpenRead($LiteralPath)
    $mgsHasher=[Security.Cryptography.SHA256]::Create()
    try { return [pscustomobject]@{Hash=[BitConverter]::ToString($mgsHasher.ComputeHash($mgsStream)).Replace('-','')} }
    finally { $mgsHasher.Dispose(); $mgsStream.Dispose() }
}
function Get-Process {
    [CmdletBinding()]param([string]$Name)
    if ($Name -notin @('mgsvtpp','MgsGroundZeroes')) { throw 'Unexpected process lookup.' }
    if ($mgsRunning) {
        $mgsProcess = New-Object PSObject
        $mgsProcess | Add-Member -MemberType ScriptMethod -Name WaitForExit -Value { param($Milliseconds) return $false }
        return $mgsProcess
    }
}
function Assert-Installer([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw $Message }
}
function Assert-Refused([scriptblock]$Action, [string]$Pattern) {
    $mgsRejected = $false
    try { & $Action } catch {
        if ($_.Exception.Message -notlike $Pattern) { throw }
        $mgsRejected = $true
    }
    Assert-Installer $mgsRejected "Expected refusal: $Pattern"
}
try {
    # Exercise the real installer and archive transaction against authored
    # fixture bytes. The native parser's exact executable/asset checks are
    # tested separately; it must never accept these fake game files.
    $mgsOriginalPackage=$mgsPackage
    $mgsPackage=Join-Path $mgsFixtureRoot 'package'
    [IO.Directory]::CreateDirectory((Join-Path $mgsPackage 'tools'))|Out-Null
    foreach($mgsScript in @('setup.ps1','install.ps1','uninstall.ps1','install-cabin-actors.ps1','launcher-maintenance.ps1')) {
        Copy-Item -LiteralPath (Join-Path $mgsOriginalPackage ('tools\'+$mgsScript)) -Destination (Join-Path $mgsPackage ('tools\'+$mgsScript))
    }
    foreach($mgsFile in @('dinput8.dll','mgs5vr_controls.exe')) {
        $mgsSource=Join-Path $mgsOriginalPackage $mgsFile
        if(-not (Test-Path -LiteralPath $mgsSource)){$mgsSource=Join-Path $mgsOriginalPackage ('build\Release\'+$mgsFile)}
        Copy-Item -LiteralPath $mgsSource -Destination (Join-Path $mgsPackage $mgsFile)
    }
    foreach($mgsFile in @('mgs5vr.ini','mgs5vr-controls.ini')) {
        $mgsSource=Join-Path $mgsOriginalPackage $mgsFile
        if(-not (Test-Path -LiteralPath $mgsSource)){$mgsSource=Join-Path $mgsOriginalPackage ('config\'+$mgsFile)}
        Copy-Item -LiteralPath $mgsSource -Destination (Join-Path $mgsPackage $mgsFile)
    }
    [IO.Directory]::CreateDirectory((Join-Path $mgsPackage 'assets'))|Out-Null
    Copy-Item -LiteralPath (Join-Path $mgsOriginalPackage 'assets\controls') -Destination (Join-Path $mgsPackage 'assets') -Recurse
    $mgsMockSource=Join-Path $mgsFixtureRoot 'fixture-importer.cs'
    Copy-Item -LiteralPath (Join-Path $mgsOriginalPackage 'tools/pouch-assets.json') -Destination (Join-Path $mgsPackage 'tools')
    [IO.Directory]::CreateDirectory((Join-Path $mgsPackage 'profiles')) | Out-Null
    Copy-Item -LiteralPath (Join-Path $mgsOriginalPackage 'profiles/gz-1.0.0.5.json') -Destination (Join-Path $mgsPackage 'profiles')
    [IO.File]::WriteAllText($mgsMockSource,@'
using System;
using System.IO;
class FixtureImporter {
 static int Main(string[] args) {
  if(args.Length!=3 || (args[0]!="--prepare-cabin" && args[0]!="--remove-cabin"))return 9;
  string marker=Path.Combine(args[1],"mgsvtpp.exe");
  if(File.ReadAllText(marker)!="Installer fixture only; not executable.")return 10;
  File.WriteAllText(args[2],args[0]=="--prepare-cabin"?"augmented authored archive fixture":"original authored archive fixture");
  return 0;
 }
}
'@)
    $mgsMockExe=Join-Path $mgsPackage 'mgs5vr_import.exe'
    & (Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe') /nologo /target:exe /platform:x64 ('/out:'+$mgsMockExe) $mgsMockSource
    if($LASTEXITCODE -ne 0){throw 'Unable to compile authored installer dependency fixture.'}
    foreach ($mgsCase in @("Player's game [test]",'legacy','defaults','unsupported','running')) {
        $mgsCaseDir = Join-Path $mgsFixtureRoot $mgsCase
        New-Item -ItemType Directory -Path $mgsCaseDir | Out-Null
        $mgsCaseExe = Join-Path $mgsCaseDir 'mgsvtpp.exe'
        [IO.File]::WriteAllText($mgsCaseExe,'Installer fixture only; not executable.')
        [IO.Directory]::CreateDirectory((Join-Path $mgsCaseDir 'master\0'))|Out-Null
        [IO.File]::WriteAllText((Join-Path $mgsCaseDir 'master\0\00.dat'),'original authored archive fixture')
        if ($mgsCase -ne 'unsupported') { $mgsAllowedExes += $mgsCaseExe }
        if ($mgsCase -in @("Player's game [test]",'legacy')) {
            # Existing, unchanged local imports are reused, never claimed by
            # this installer. Only these authored fixtures get synthetic hashes.
            $mgsAssets = @{
                'retail-assets\Assets\tpp\chara\sna\Scenes\sna0_face0_cov.fmdl'='7FD7F6E5C981A957EDE9F8113D334C67F5EF706766BE7F84A79A41E6FB9BFDD5'
                'retail-assets\Assets\tpp\chara\sna\Pictures\sna0_face1_def_bsm.dds'='ADF9BCEE7DD55B3D5EBE524F0AA6E0D060CFCA8DEC540223014F9DF5C4299ADE'
                'retail-assets\Assets\tpp\item\tel\Scenes\tel0_main0_def.fmdl'='935739377E6E0B14EB7186E778E265E65C8E2F66D97B8909D74725800EB21011'
                'retail-assets\Assets\tpp\item\tel\Pictures\tel0_main0_def_c00_bsm.dds'='7CB40D536F37FAA66D8153EF04AFE6A23331D5BCE45908DC7AA3F63558F566B3'
                'retail-assets\Assets\tpp\item\tel\Pictures\tel0_main0_def_nrm.dds'='285C9A61B02B5798E79A5013B49CE3344B1F196AE2A56814AB7DB6BFB9028EB4'
                'retail-assets\Assets\tpp\item\tel\Pictures\tel0_main0_def_srm.dds'='20F1D6B3C6E13C149A79FC3526A524F442FC3457BCEAA5CE775579BD0D43B61D'
                'retail-assets\Assets\tpp\item\tel\Pictures\tel0_main0_def_mtm.dds'='88C9679A783ECE860F6182D4444B0AD07B59771BE2D1B0EEDAB166E4F18B3E13'
                'retail-assets\Assets\tpp\item\cct\Scenes\cct0_main1_def.fmdl'='58512A084176BBBC4A2F496D7D36D70AA1F33F4B67455120BB2328BFF7EE1A98'
                'retail-assets\Assets\tpp\item\cct\Pictures\cct0_main1_def_c00_bsm.dds'='7199B3148526AC7A4DB75051762CD80808A678910A880198B381291D350D7F51'
                'retail-assets\Assets\tpp\item\rdi\Scenes\rdi0_main0_def.fmdl'='3681E86A1B611CC33BC67D756B815D4899147532A3417D78E510CD20EDA54028'
                'retail-assets\Assets\tpp\item\rdi\Pictures\rdi0_main0_def_c00_bsm.dds'='F8B62E027451DED9864E70C0F189F753C9EA4B85AE6F9F9C9124EAA8C6896F09'
                'retail-assets\Assets\tpp\item\idr\Scenes\idr0_main0_def.fmdl'='6E450F67A423F83F9D42717FB6ED7A464AA7B914C4524FE7DD762FE9DFFC3F50'
                'retail-assets\Assets\tpp\item\idr\Pictures\idr0_main0_def_c00_bsm.dds'='6129BF4BF7AB5A43F0180465356BE4735B5591C0FA77A96172377662A45E18E7'
                'retail-assets\shaders\dx11\fox3ddf_blin_4mt-ps.dxbc'='CABC964687CD259E0189B33968B090980AAB7E12A9C603E8560536AE2A9E64FE'
            }
            $pouchManifest = Get-Content -Raw -LiteralPath (Join-Path $mgsPackage 'tools/pouch-assets.json') | ConvertFrom-Json
            foreach ($entry in $pouchManifest.PSObject.Properties) { $mgsAssets[$entry.Name.Replace('/','\')] = $entry.Value.ToUpperInvariant() }
            foreach ($mgsAsset in $mgsAssets.Keys) {
                $mgsAssetPath=Join-Path $mgsCaseDir $mgsAsset
                [IO.Directory]::CreateDirectory((Split-Path -Parent $mgsAssetPath)) | Out-Null
                [IO.File]::WriteAllText($mgsAssetPath,'Authored parser-independent installer fixture; not game content.')
                $mgsFixtureAssetHashes[$mgsAssetPath]=$mgsAssets[$mgsAsset]
            }
        }
    }
    $mgsSetup = Join-Path $mgsPackage 'tools\setup.ps1'
    $mgsInstall = Join-Path $mgsPackage 'tools\install.ps1'
    $mgsUninstall = Join-Path $mgsPackage 'tools\uninstall.ps1'
    foreach ($mgsScript in @($mgsSetup,$mgsInstall,$mgsUninstall)) {
        $mgsParseErrors = $null
        [Management.Automation.Language.Parser]::ParseFile($mgsScript,[ref]$null,[ref]$mgsParseErrors) | Out-Null
        Assert-Installer ($mgsParseErrors.Count -eq 0) "Parse failed: $mgsScript"
    }
    $mgsPlayer = Join-Path $mgsFixtureRoot "Player's game [test]"
    $mgsPlayerExe = Join-Path $mgsPlayer 'mgsvtpp.exe'
    $mgsShader = Join-Path $mgsPlayer 'retail-assets\shaders\dx11\fox3ddf_blin_4mt-ps.dxbc'
    $mgsShaderHash = $mgsFixtureAssetHashes[$mgsShader]
    $mgsFixtureAssetHashes.Remove($mgsShader)
    Assert-Refused { & $mgsInstall -GameDir $mgsPlayer -EnableVR } 'Existing modified owned asset was preserved:*fox3ddf_blin_4mt-ps.dxbc'
    Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsPlayer 'dinput8.dll'))) 'Modified owned shader allowed a partial mod installation.'
    $mgsFixtureAssetHashes[$mgsShader] = $mgsShaderHash
    & $mgsSetup -Mode Install -GameExe $mgsPlayerExe
    $mgsConfigPath = Join-Path $mgsPlayer 'mgs5vr.ini'
    $mgsEnabled = [IO.File]::ReadAllText($mgsConfigPath)
    foreach ($mgsKey in @('enabled','camera_observer','head_camera_experiment','controller_rig_experiment','wrist_hud_experiment')) {
        Assert-Installer ($mgsEnabled -match "(?m)^$mgsKey=1\r?$") "Setup failed to enable $mgsKey"
    }
    Assert-Refused { & $mgsSetup -Mode Install -GameExe $mgsPlayerExe } 'Existing dinput8.dll was preserved.*'
    [IO.File]::WriteAllText($mgsConfigPath,$mgsEnabled + "`n; player changes")
    Assert-Refused { & $mgsSetup -Mode Uninstall -GameExe $mgsPlayerExe } 'Modified mgs5vr.ini was preserved.*'
    Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsPlayer 'dinput8.dll')) 'Modified install was partially removed.'
    [IO.File]::WriteAllText($mgsConfigPath,$mgsEnabled,[Text.UTF8Encoding]::new($false))
    $mgsControlsPath = Join-Path $mgsPlayer 'mgs5vr-controls.ini'
    $mgsControlsOriginal = [IO.File]::ReadAllText($mgsControlsPath)
    Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsPlayer 'mgs5vr_controls.exe')) 'Controls checker not installed.'
    [IO.File]::WriteAllText($mgsControlsPath,$mgsControlsOriginal + "`n; custom controller layout")
    Assert-Refused { & $mgsSetup -Mode Uninstall -GameExe $mgsPlayerExe } 'Modified mgs5vr-controls.ini was preserved.*'
    Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsPlayer 'dinput8.dll')) 'Modified controls install was partially removed.'
    [IO.File]::WriteAllText($mgsControlsPath,$mgsControlsOriginal,[Text.UTF8Encoding]::new($false))

    $mgsLegacy = Join-Path $mgsFixtureRoot 'legacy'
    & $mgsInstall -GameDir $mgsLegacy -EnableTheatrePreview -EnableCameraObserver -EnableHeadCameraExperiment -EnableControllerRigExperiment -EnableWristHudExperiment
    Assert-Installer ($mgsEnabled -ceq [IO.File]::ReadAllText((Join-Path $mgsLegacy 'mgs5vr.ini'))) 'Setup differs from established VR configuration.'
    $mgsDefault = Join-Path $mgsFixtureRoot 'defaults'
    & $mgsInstall -GameDir $mgsDefault
    $mgsDisabled = [IO.File]::ReadAllText((Join-Path $mgsDefault 'mgs5vr.ini'))
    foreach ($mgsKey in @('enabled','camera_observer','head_camera_experiment','controller_rig_experiment','wrist_hud_experiment')) {
        Assert-Installer ($mgsDisabled -match "(?m)^$mgsKey=0\r?$") "Raw installer default changed for $mgsKey"
    }
    $mgsUnsupported = Join-Path $mgsFixtureRoot 'unsupported'
    $mgsGzDir = Join-Path $mgsFixtureRoot 'Ground Zeroes'
    New-Item -ItemType Directory -Path $mgsGzDir | Out-Null
    $mgsGzExe = Join-Path $mgsGzDir 'MgsGroundZeroes.exe'
    [IO.File]::WriteAllText($mgsGzExe,'Ground Zeroes fixture only; not executable.')
    $mgsAllowedExes += $mgsGzExe
    $mgsGzAssets = @{
        'retail-assets\Assets\tpp\item\bin\Scenes\bin0_main0_def.fmdl'='D559B632CF3255FC45D62289D712EED6E02BA8CB6DB0A8FC8E0C96FB526C5F19'
        'retail-assets\Assets\tpp\item\bin\Pictures\bin0_main0_def_c00_bsm.dds'='7CB40D536F37FAA66D8153EF04AFE6A23331D5BCE45908DC7AA3F63558F566B3'
        'retail-assets\Assets\tpp\item\bin\Pictures\bin0_main0_def_nrm.dds'='285C9A61B02B5798E79A5013B49CE3344B1F196AE2A56814AB7DB6BFB9028EB4'
        'retail-assets\Assets\tpp\item\bin\Pictures\bin0_main0_def_srm.dds'='20F1D6B3C6E13C149A79FC3526A524F442FC3457BCEAA5CE775579BD0D43B61D'
        'retail-assets\Assets\tpp\item\bin\Pictures\bin0_main0_def_mtm.dds'='88C9679A783ECE860F6182D4444B0AD07B59771BE2D1B0EEDAB166E4F18B3E13'
    }
    foreach ($mgsAsset in $mgsGzAssets.Keys) {
        $mgsAssetPath=Join-Path $mgsGzDir $mgsAsset
        [IO.Directory]::CreateDirectory((Split-Path -Parent $mgsAssetPath)) | Out-Null
        [IO.File]::WriteAllText($mgsAssetPath,'Authored installer fixture; not game content.')
        $mgsFixtureAssetHashes[$mgsAssetPath]=$mgsGzAssets[$mgsAsset]
    }
    $mgsGzModel=Join-Path $mgsGzDir 'retail-assets\Assets\tpp\item\bin\Scenes\bin0_main0_def.fmdl'
    $mgsGzModelHash=$mgsFixtureAssetHashes[$mgsGzModel]
    $mgsFixtureAssetHashes.Remove($mgsGzModel)
    Assert-Refused { & $mgsSetup -Mode Install -GameExe $mgsGzExe } 'Existing modified owned asset was preserved:*bin0_main0_def.fmdl'
    Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsGzDir 'dinput8.dll'))) 'Modified GZ owned asset allowed a partial installation.'
    $mgsFixtureAssetHashes[$mgsGzModel]=$mgsGzModelHash
    & $mgsSetup -Mode Install -GameExe $mgsGzExe
    $mgsGzVrConfig=[IO.File]::ReadAllText((Join-Path $mgsGzDir 'mgs5vr.ini'))
    foreach ($mgsKey in @('enabled','camera_observer','head_camera_experiment','wrist_hud_experiment')) {
        Assert-Installer ($mgsGzVrConfig -match "(?m)^$mgsKey=1\r?$") "GZ setup failed to enable $mgsKey"
    }
    Assert-Installer ($mgsGzVrConfig -match '(?m)^controller_rig_experiment=0\r?$') 'GZ setup selected TPP rig hooks.'
    Assert-Installer ($mgsGzVrConfig.Contains('binocular_fmdl=retail-assets\Assets\tpp\item\bin\Scenes\bin0_main0_def.fmdl')) 'GZ model path missing.'
    Assert-Installer ($mgsGzVrConfig.Contains('binocular_normal_dds=retail-assets\Assets\tpp\item\bin\Pictures\bin0_main0_def_nrm.dds')) 'GZ material path missing.'
    & $mgsSetup -Mode Uninstall -GameExe $mgsGzExe
    Assert-Installer (Test-Path -LiteralPath $mgsGzModel) 'Existing GZ import was claimed by uninstall.'
    & $mgsSetup -Mode Install -GameExe $mgsGzExe -TheatrePreview
    $mgsGzConfig = [IO.File]::ReadAllText((Join-Path $mgsGzDir 'mgs5vr.ini'))
    Assert-Installer ($mgsGzConfig -match '(?m)^enabled=1\r?$') 'GZ explicit preview not enabled.'
    foreach ($mgsKey in @('camera_observer','head_camera_experiment','controller_rig_experiment','wrist_hud_experiment')) {
        Assert-Installer ($mgsGzConfig -match "(?m)^$mgsKey=0\r?$") "GZ must not enable TPP $mgsKey"
    }
    $mgsRunning = $true
    Assert-Refused { & $mgsSetup -Mode Uninstall -GameExe $mgsGzExe } 'Close Ground Zeroes*'
    $mgsRunning = $false
    & $mgsSetup -Mode Uninstall -GameExe $mgsGzExe
    Assert-Installer (Test-Path -LiteralPath $mgsGzExe) 'GZ executable was removed.'
    & $mgsInstall -GameDir $mgsGzDir -EnableTheatrePreview -EnableCameraObserver -EnableHeadCameraExperiment
    $mgsSceneConfig=[IO.File]::ReadAllText((Join-Path $mgsGzDir 'mgs5vr.ini'))
    Assert-Installer ($mgsSceneConfig -match '(?m)^head_camera_experiment=1\r?$') 'GZ explicit scene experiment not enabled.'
    Assert-Installer ($mgsSceneConfig -match '(?m)^controller_rig_experiment=0\r?$') 'GZ scene experiment enabled the TPP rig.'
    Assert-Installer ($mgsSceneConfig -match '(?m)^wrist_hud_experiment=0\r?$') 'GZ scene experiment enabled the TPP wrist.'
    & $mgsSetup -Mode Uninstall -GameExe $mgsGzExe
    & $mgsInstall -GameDir $mgsGzDir -EnableVR
    Assert-Installer ($mgsGzVrConfig -ceq [IO.File]::ReadAllText((Join-Path $mgsGzDir 'mgs5vr.ini'))) 'GZ setup and direct VR installation differ.'
    & $mgsSetup -Mode Uninstall -GameExe $mgsGzExe
    Assert-Refused { & $mgsSetup -Mode Install -GameExe (Join-Path $mgsUnsupported 'mgsvtpp.exe') } '*baselined against executable version*'
    Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsUnsupported 'dinput8.dll'))) 'Unsupported game was modified.'
    $mgsWrong = Join-Path $mgsUnsupported 'another.exe'
    [IO.File]::WriteAllText($mgsWrong,'Not a game.')
    Assert-Refused { & $mgsSetup -Mode Install -GameExe $mgsWrong } 'Select mgsvtpp.exe*'
    $mgsRunning = $true
    $mgsBusyDir = Join-Path $mgsFixtureRoot 'running'
    Assert-Refused { & $mgsSetup -Mode Install -GameExe (Join-Path $mgsBusyDir 'mgsvtpp.exe') } 'Close The Phantom Pain*'
    Assert-Refused { & $mgsSetup -Mode Uninstall -GameExe $mgsPlayerExe } 'Close The Phantom Pain*'
    Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsBusyDir 'dinput8.dll'))) 'Running game was modified.'
    $mgsRunning = $false

    $mgsMaintenance=Join-Path $mgsPackage 'tools\launcher-maintenance.ps1'
    $mgsCustomControls=$mgsControlsOriginal+"`n; keep this custom controller layout"
    $mgsCustomConfig=$mgsEnabled+"`n; keep these custom VR settings"
    [IO.File]::WriteAllText($mgsControlsPath,$mgsCustomControls,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText($mgsConfigPath,$mgsCustomConfig,[Text.UTF8Encoding]::new($false))
    & $mgsMaintenance -Mode Update -GameExe $mgsPlayerExe
    Assert-Installer ([IO.File]::ReadAllText($mgsControlsPath) -ceq $mgsCustomControls) 'Launcher update lost custom controls.'
    Assert-Installer ([IO.File]::ReadAllText($mgsConfigPath) -ceq $mgsCustomConfig) 'Launcher update lost VR settings.'
    $mgsBackupFolders=@(Get-ChildItem -LiteralPath (Join-Path $mgsPlayer 'mgs5vr-launcher-backups') -Directory)
    Assert-Installer ($mgsBackupFolders.Count -eq 1) 'Launcher update did not retain exactly one backup.'
    Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsBackupFolders[0].FullName 'dinput8.dll')) 'Previous DLL not recoverable.'
    $mgsNewRecord=Get-Content -Raw -LiteralPath (Join-Path $mgsPlayer 'mgs5vr-install.json') | ConvertFrom-Json
    Assert-Installer ($mgsNewRecord.files.'mgs5vr-controls.ini' -eq (Get-FileHash -LiteralPath $mgsControlsPath -Algorithm SHA256).Hash) 'Updated manifest does not match preserved controls.'
    $mgsRunning=$true
    Assert-Refused { & $mgsMaintenance -Mode Update -GameExe $mgsPlayerExe } 'Close The Phantom Pain*'
    $mgsRunning=$false
    & $mgsMaintenance -Mode Install -GameExe $mgsGzExe
    $mgsGzControlsPath=Join-Path $mgsGzDir 'mgs5vr-controls.ini'
    $mgsGzRuntimePath=Join-Path $mgsGzDir 'mgs5vr.ini'
    $mgsGzPersonalControls=[IO.File]::ReadAllText($mgsGzControlsPath)+"`n; GZ personal bindings"
    $mgsGzPersonalRuntime=[IO.File]::ReadAllText($mgsGzRuntimePath)+"`n; GZ personal runtime"
    [IO.File]::WriteAllText($mgsGzControlsPath,$mgsGzPersonalControls,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText($mgsGzRuntimePath,$mgsGzPersonalRuntime,[Text.UTF8Encoding]::new($false))
    & $mgsMaintenance -Mode Update -GameExe $mgsGzExe
    Assert-Installer ([IO.File]::ReadAllText($mgsGzControlsPath) -ceq $mgsGzPersonalControls) 'GZ update changed personal bindings.'
    Assert-Installer ([IO.File]::ReadAllText($mgsGzRuntimePath) -ceq $mgsGzPersonalRuntime) 'GZ update changed personal runtime.'
    $mgsRunning=$true
    Assert-Refused { & $mgsMaintenance -Mode Update -GameExe $mgsGzExe } 'Close Ground Zeroes*'
    $mgsRunning=$false
    & $mgsMaintenance -Mode Remove -GameExe $mgsGzExe
    Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsGzDir 'dinput8.dll'))) 'GZ launcher removal left the mod active.'
    Assert-Installer (Test-Path -LiteralPath $mgsGzModel) 'GZ launcher removal changed owned data.'

    # An installer failure after the old mod is moved must restore every file.
    $mgsBrokenPackage=Join-Path $mgsFixtureRoot 'broken package'
    New-Item -ItemType Directory -Path (Join-Path $mgsBrokenPackage 'tools') | Out-Null
    Copy-Item -LiteralPath $mgsMaintenance -Destination (Join-Path $mgsBrokenPackage 'tools\launcher-maintenance.ps1')
    $mgsSourceChecker=Join-Path $mgsPackage 'mgs5vr_controls.exe'
    if (-not (Test-Path -LiteralPath $mgsSourceChecker)) { $mgsSourceChecker=Join-Path $mgsPackage 'build\Release\mgs5vr_controls.exe' }
    Copy-Item -LiteralPath $mgsSourceChecker -Destination (Join-Path $mgsBrokenPackage 'mgs5vr_controls.exe')
    [IO.File]::WriteAllText((Join-Path $mgsBrokenPackage 'tools\install.ps1'),"throw 'fixture installation failure'")
    $mgsPreviousHashes=@{}
    foreach ($mgsName in @('dinput8.dll','mgs5vr.ini','mgs5vr-controls.ini','mgs5vr_controls.exe','mgs5vr-install.json')) {
        $mgsPreviousHashes[$mgsName]=(Get-FileHash -LiteralPath (Join-Path $mgsPlayer $mgsName) -Algorithm SHA256).Hash
    }
    Assert-Refused { & (Join-Path $mgsBrokenPackage 'tools\launcher-maintenance.ps1') -Mode Update -GameExe $mgsPlayerExe } 'Previous installation restored.*fixture installation failure*'
    foreach ($mgsName in $mgsPreviousHashes.Keys) {
        Assert-Installer ((Get-FileHash -LiteralPath (Join-Path $mgsPlayer $mgsName) -Algorithm SHA256).Hash -eq $mgsPreviousHashes[$mgsName]) "Rollback changed $mgsName"
    }

    # Recoverable removal retains custom settings, diagnostics and owned data.
    [IO.File]::WriteAllText((Join-Path $mgsPlayer 'mgs5vr.log'),'Keep diagnostic log.')
    [IO.File]::WriteAllText((Join-Path $mgsPlayer 'player-data.txt'),'Keep unrelated data.')
    & $mgsMaintenance -Mode Remove -GameExe $mgsPlayerExe
    foreach ($mgsName in $mgsPreviousHashes.Keys) {
        Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsPlayer $mgsName))) "Launcher removal retained active $mgsName"
        $mgsRecovered=@(Get-ChildItem -LiteralPath (Join-Path $mgsPlayer 'mgs5vr-launcher-backups') -Directory | Where-Object {
            $mgsCandidate=Join-Path $_.FullName $mgsName
            (Test-Path -LiteralPath $mgsCandidate) -and
                (Get-FileHash -LiteralPath $mgsCandidate -Algorithm SHA256).Hash -eq $mgsPreviousHashes[$mgsName]
        })
        Assert-Installer ($mgsRecovered.Count -ge 1) "Launcher removal lost recoverable $mgsName"
    }
    foreach ($mgsKept in @('mgsvtpp.exe','mgs5vr.log','player-data.txt')) {
        Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsPlayer $mgsKept)) "Launcher removal changed $mgsKept"
    }
    & $mgsMaintenance -Mode Install -GameExe $mgsPlayerExe

    foreach ($mgsInstalled in @($mgsPlayer,$mgsLegacy,$mgsDefault)) {
        [IO.File]::WriteAllText((Join-Path $mgsInstalled 'mgs5vr.log'),'Keep diagnostic log.')
        [IO.File]::WriteAllText((Join-Path $mgsInstalled 'player-data.txt'),'Keep unrelated data.')
        & $mgsSetup -Mode Uninstall -GameExe (Join-Path $mgsInstalled 'mgsvtpp.exe')
        foreach ($mgsRemoved in @('dinput8.dll','mgs5vr.ini','mgs5vr-controls.ini','mgs5vr_controls.exe','mgs5vr-install.json')) {
            Assert-Installer (-not (Test-Path -LiteralPath (Join-Path $mgsInstalled $mgsRemoved))) "Uninstall retained $mgsRemoved"
        }
        foreach ($mgsKept in @('mgsvtpp.exe','mgs5vr.log','player-data.txt')) {
            Assert-Installer (Test-Path -LiteralPath (Join-Path $mgsInstalled $mgsKept)) "Uninstall removed $mgsKept"
        }
    }
    Write-Output "Installer checks passed on PowerShell $($PSVersionTable.PSVersion): setup, VR preset, unusual paths, modified-file protection, unsupported/running-game refusal, removal, launcher update/settings backup and failed-update rollback. File-picker UI was not automated."
} finally {
    $mgsResolvedFixture = [IO.Path]::GetFullPath($mgsFixtureRoot)
    $mgsTempParent = $mgsFixtureParent.TrimEnd('\')
    if ((Split-Path -Parent $mgsResolvedFixture) -ne $mgsTempParent -or
        (Split-Path -Leaf $mgsResolvedFixture) -notmatch '^mgs5vr-installer-test-[a-f0-9]{32}$') {
        throw 'Refusing cleanup outside the unique installer fixture directory.'
    }
    if (Test-Path -LiteralPath $mgsResolvedFixture) { Remove-Item -LiteralPath $mgsResolvedFixture -Recurse -Force }
}
