param([Parameter(Mandatory=$true)][string]$OutputDir)
$ErrorActionPreference='Stop'
Import-Module Microsoft.PowerShell.Utility
Import-Module Microsoft.PowerShell.Management
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Split-Path -Parent $PSScriptRoot
$cache=Join-Path $root 'build/_deps/webview2'
$archive=Join-Path $cache 'sdk.zip'
$sdk=Join-Path $cache 'sdk'
$expected='5EA526BBD728ADDA0DA4D31219267E96460494A427E4894C4E09D9F320F4B9AA'
New-Item -ItemType Directory -Force -Path $cache,$OutputDir | Out-Null
if (!(Test-Path -LiteralPath $archive)) {
    Invoke-WebRequest -Uri 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3537.50/microsoft.web.webview2.1.0.3537.50.nupkg' -OutFile $archive
}
$mgsSdkStream = [IO.File]::OpenRead($archive)
$mgsSdkHash = [Security.Cryptography.SHA256]::Create()
try {
    $mgsSdkDigest = [BitConverter]::ToString($mgsSdkHash.ComputeHash($mgsSdkStream)).Replace('-','')
} finally { $mgsSdkHash.Dispose(); $mgsSdkStream.Dispose() }
if ($mgsSdkDigest -ne $expected) { throw 'WebView2 SDK hash does not match the pinned release.' }
# Windows PowerShell can inherit a newer Archive module whose overwrite
# overload requires .NET Core. Extract the four pinned inputs on both hosts.
$package=[IO.Compression.ZipFile]::OpenRead($archive)
try {
    foreach ($name in @('lib/net462/Microsoft.Web.WebView2.Core.dll',
                        'lib/net462/Microsoft.Web.WebView2.WinForms.dll',
                        'runtimes/win-x64/native/WebView2Loader.dll','LICENSE.txt')) {
        $entry=$package.GetEntry($name)
        if (!$entry) { throw "WebView2 SDK is missing $name" }
        $destination=Join-Path $sdk $name
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$destination,$true)
    }
} finally { $package.Dispose() }
$core=Join-Path $sdk 'lib/net462/Microsoft.Web.WebView2.Core.dll'
$forms=Join-Path $sdk 'lib/net462/Microsoft.Web.WebView2.WinForms.dll'
$exe=Join-Path $OutputDir 'MGS5VR-FieldKit.exe'
$csc=Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$savedLib=$env:LIB
try {
    Remove-Item Env:LIB -ErrorAction SilentlyContinue
    & $csc /nologo /target:winexe /platform:x64 /optimize+ /warnaserror+ /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Web.Extensions.dll "/r:$core" "/r:$forms" "/win32icon:$(Join-Path $PSScriptRoot 'icons/mgs5vr-config.ico')" "/out:$exe" (Join-Path $PSScriptRoot 'launcher-3d.cs')
    if($LASTEXITCODE -ne 0){throw 'Embedded launcher compilation failed.'}
} finally { $env:LIB=$savedLib }
Copy-Item -LiteralPath $core,$forms -Destination $OutputDir -Force
Copy-Item -LiteralPath (Join-Path $sdk 'runtimes/win-x64/native/WebView2Loader.dll') -Destination $OutputDir -Force
Copy-Item -LiteralPath (Join-Path $sdk 'LICENSE.txt') -Destination (Join-Path $OutputDir 'WebView2-LICENSE.txt') -Force
[IO.File]::WriteAllText(($exe+'.config'),'<?xml version="1.0"?><configuration><startup><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.6.2"/></startup></configuration>')
Write-Output "Built $exe"
