# PowerShell 7. No automatic deployment, downloads of mod files or release packaging.
[CmdletBinding()]
param(
    [string]$LeanDll,
    [ValidateSet('releasedbg','release')][string]$Mode = 'releasedbg'
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$Target = 'LeanSF_DualSenseCompatibility'
$Xmake = (Get-Command xmake -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
function Invoke-LeanXmake {
    param([string[]]$Arguments)
    & $Xmake @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xmake $($Arguments -join ' ') failed ($LASTEXITCODE)" }
}
$Root = $PSScriptRoot
$CommonLib = Join-Path (Split-Path $Root -Parent) 'CommonLibSF-libxse'
foreach ($File in @('xmake.lua','include\SFSE\SFSE.h')) {
    if (!(Test-Path -LiteralPath (Join-Path $CommonLib $File) -PathType Leaf)) {
        throw "Missing CommonLibSF file $File under $CommonLib. Use the same checkout as v1.0.2."
    }
}
foreach ($File in @('src\main.cpp','src\LeanBuilds.h','src\MenuBridge.cpp','src\MenuPolicy.h',
        'src\PromptOverlay.cpp','tests\input.cpp','tests\menu.cpp','tests\sad_mapped_buttons.cpp',
        'tests\profiles.cpp','xmake.lua')) {
    if (!(Test-Path -LiteralPath (Join-Path $Root $File) -PathType Leaf)) { throw "Incomplete source overlay. Missing $File" }
}
if (!(Select-String -LiteralPath (Join-Path $Root 'xmake.lua') -SimpleMatch 'set_version("1.0.3")' -Quiet)) {
    throw 'The project still has an older xmake.lua. Apply the full v1.0.3 release source overlay.'
}
if (!(Select-String -LiteralPath (Join-Path $Root 'src\main.cpp') -SimpleMatch 'v1.0.3 verified LeanSF' -Quiet)) {
    throw 'The release copy of src\main.cpp is missing. Extract the full release source overlay.'
}
if ($LeanDll) {
    $LeanPath = (Resolve-Path -LiteralPath $LeanDll -ErrorAction Stop).Path
    $OriginalHash = (Get-FileHash -LiteralPath $LeanPath -Algorithm SHA256).Hash
    if (!(Select-String -LiteralPath (Join-Path $Root 'src\LeanBuilds.h') -SimpleMatch $OriginalHash -Quiet)) {
        throw "Unrecognized original LeanSF.dll SHA256 $OriginalHash"
    }
    Write-Host "Verified original LeanSF.dll SHA256 $OriginalHash"
}
$DLL = Join-Path $Root "build\windows\x64\$Mode\$Target.dll"
Push-Location -LiteralPath $Root
try {
    if (Test-Path -LiteralPath $DLL -PathType Leaf) {
        $Previous = (Get-FileHash -LiteralPath $DLL -Algorithm SHA256).Hash
        $BackupRoot = Join-Path $Root 'build-backups'
        New-Item -ItemType Directory -Force -Path $BackupRoot | Out-Null
        $Backup = Join-Path $BackupRoot "$Target-$Previous.dll"
        if (!(Test-Path -LiteralPath $Backup)) { Copy-Item -LiteralPath $DLL -Destination $Backup }
        if ((Get-FileHash -LiteralPath $Backup -Algorithm SHA256).Hash -ne $Previous) { throw 'DLL backup mismatch.' }
    }
    Invoke-LeanXmake -Arguments @('f','-c','-p','windows','-a','x64','-m',$Mode,'-y')
    foreach ($Test in @('lean-input-tests','lean-menu-tests','lean-sad-mapping-tests','lean-profile-tests')) {
        Invoke-LeanXmake -Arguments @('build','-y',$Test)
        Invoke-LeanXmake -Arguments @('run',$Test)
    }
    Invoke-LeanXmake -Arguments @('build','-y',$Target)
    $Result = Get-Item -LiteralPath $DLL -ErrorAction Stop
    if ($Result.Length -le 0) { throw 'The output DLL is empty.' }
    $Version = $Result.VersionInfo.FileVersion
    if ($Version -and $Version -notmatch '^1[., ]+0[., ]+3([., ]+0)?$') {
        throw "Unexpected build version $Version. Check the source overlay."
    }
    Write-Host "DLL    $DLL"
    Write-Host "SHA256 $((Get-FileHash -LiteralPath $DLL -Algorithm SHA256).Hash)"
    Write-Host "Bytes  $($Result.Length)   Version $Version"
} finally {
    Pop-Location
}
