param(
    [string]$SourceBundle = 'build-release\SHIFISVox_artefacts\Release\VST3\SHIFIS-Vox.vst3',
    [string]$OutputDirectory = 'build-installer'
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$source = [IO.Path]::GetFullPath((Join-Path $repo $SourceBundle))
$output = [IO.Path]::GetFullPath((Join-Path $repo $OutputDirectory))
$staging = Join-Path $output 'staging'
$binary = Join-Path $source 'Contents\x86_64-win\SHIFIS-Vox.vst3'
$moduleInfo = Join-Path $source 'Contents\Resources\moduleinfo.json'
if (-not (Test-Path -LiteralPath $binary -PathType Leaf) -or
    -not (Test-Path -LiteralPath $moduleInfo -PathType Leaf)) {
    throw "The Release VST3 bundle is missing or incomplete: $source"
}
$contents = @(Get-ChildItem -LiteralPath $source -Recurse -File)
if ($contents.Count -ne 2) {
    throw 'Unexpected files in the VST3 bundle. Review the package before building an installer.'
}

New-Item -ItemType Directory -Path $staging -Force | Out-Null
$payload = Join-Path $staging 'SHIFIS-Vox.vst3.zip'
$manifestPath = Join-Path $staging 'payload.json'
if (Test-Path -LiteralPath $payload) { Remove-Item -LiteralPath $payload -Force }
Compress-Archive -LiteralPath $source -DestinationPath $payload -CompressionLevel Optimal
$manifest = [ordered]@{
    version = '0.1.3-internal'
    binarySha256 = (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
    archiveSha256 = (Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Install-Test.ps1') -Destination (Join-Path $staging 'Install-Test.ps1') -Force

$exe = Join-Path $output 'SHIFIS-Vox-0.1.3-INTERNAL-Test-Setup.exe'
$resourceFile = Join-Path $staging 'payload.rc'
@'
101 RCDATA "SHIFIS-Vox.vst3.zip"
102 RCDATA "payload.json"
103 RCDATA "Install-Test.ps1"
'@ | Set-Content -LiteralPath $resourceFile -Encoding ASCII
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'TestSetup.cpp') -Destination (Join-Path $staging 'TestSetup.cpp') -Force
$vsDev = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat'
if (-not (Test-Path -LiteralPath $vsDev -PathType Leaf)) {
    throw 'Visual Studio 2022 Build Tools are required to make the native test installer.'
}
Push-Location $staging
try {
    $build = '"' + $vsDev + '" -arch=x64 && rc /nologo /fo payload.res payload.rc && cl /nologo /std:c++20 /EHsc /MT /W4 /Fe:"' + $exe + '" TestSetup.cpp payload.res /link /SUBSYSTEM:CONSOLE user32.lib'
    cmd /c $build
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $exe -PathType Leaf)) {
        throw "Native installer build failed with exit code $LASTEXITCODE."
    }
} finally {
    Pop-Location
}
Write-Host "Installer: $exe"
Write-Host "SHA-256: $((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash)"
Write-Host "VST3 binary SHA-256: $($manifest.binarySha256)"
