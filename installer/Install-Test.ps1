param(
    [ValidateSet('Install', 'Uninstall')][string]$Mode = 'Install',
    [ValidateSet('Machine', 'User')][string]$Scope = 'Machine',
    [string]$TargetPath,
    [switch]$NoElevation
)

$ErrorActionPreference = 'Stop'
$pluginName = 'SHIFIS-Vox.vst3'
$receiptName = 'SHIFIS-Vox.internal-install.json'
$uninstallKeyName = 'SHIFIS-Vox-Internal-0.1.3'

function Get-Sha256([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $sha = [Security.Cryptography.SHA256]::Create()
        try { return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '') }
        finally { $sha.Dispose() }
    } finally { $stream.Dispose() }
}

if (-not [Environment]::Is64BitOperatingSystem -or -not [Environment]::Is64BitProcess) {
    throw 'This test installer needs 64-bit Windows and 64-bit PowerShell.'
}

if ([string]::IsNullOrWhiteSpace($TargetPath)) {
    $root = if ($Scope -eq 'Machine') { $env:CommonProgramFiles } else {
        Join-Path $env:LOCALAPPDATA 'Programs\Common'
    }
    $TargetPath = Join-Path (Join-Path $root 'VST3') $pluginName
} else {
    $TargetPath = [IO.Path]::GetFullPath($TargetPath)
    if ([IO.Path]::GetFileName($TargetPath) -ne $pluginName) {
        throw "The target folder must be named $pluginName."
    }
}

$customTarget = $PSBoundParameters.ContainsKey('TargetPath')
if (-not $customTarget -and $Scope -eq 'Machine' -and -not $NoElevation) {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $admin = (New-Object Security.Principal.WindowsPrincipal($identity)).IsInRole(
        [Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) {
        $args = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Mode {1} -Scope Machine -NoElevation' -f $PSCommandPath, $Mode
        $child = Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -ArgumentList $args -Verb RunAs -Wait -PassThru
        if ($child.ExitCode -ne 0) { throw "Elevated installer exited with code $($child.ExitCode)." }
        exit 0
    }
}

$parent = [IO.Path]::GetDirectoryName($TargetPath)
$receiptPath = Join-Path $parent $receiptName
$binaryPath = Join-Path $TargetPath 'Contents\x86_64-win\SHIFIS-Vox.vst3'
$registryRoot = if ($Scope -eq 'Machine') {
    'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall'
} else {
    'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall'
}
$registryKey = Join-Path $registryRoot $uninstallKeyName
$supportRoot = if ($Scope -eq 'Machine') {
    Join-Path $env:ProgramData 'SHIFIS-Vox\Internal-0.1.3'
} else {
    Join-Path $env:LOCALAPPDATA 'SHIFIS-Vox\Internal-0.1.3'
}

if ($Mode -eq 'Uninstall') {
    if (-not (Test-Path -LiteralPath $receiptPath -PathType Leaf)) {
        throw "No test-installer receipt at $receiptPath. Nothing was removed."
    }
    $receipt = Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
    if ($receipt.target -ne $TargetPath -or -not (Test-Path -LiteralPath $binaryPath -PathType Leaf)) {
        throw 'The installed bundle does not match the receipt. Nothing was removed.'
    }
    $actualHash = Get-Sha256 $binaryPath
    if ($actualHash -ne $receipt.binarySha256) {
        throw 'The installed binary changed since installation. Nothing was removed.'
    }
    Remove-Item -LiteralPath $TargetPath -Recurse -Force
    Remove-Item -LiteralPath $receiptPath -Force
    if (-not $customTarget) {
        Remove-Item -LiteralPath $registryKey -Recurse -Force -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath $supportRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
    Write-Host "Removed $TargetPath"
    exit 0
}

$manifestPath = Join-Path $PSScriptRoot 'payload.json'
$payloadPath = Join-Path $PSScriptRoot 'SHIFIS-Vox.vst3.zip'
if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf) -or
    -not (Test-Path -LiteralPath $payloadPath -PathType Leaf)) {
    throw 'The installer payload is incomplete.'
}
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if ((Get-Sha256 $payloadPath) -ne $manifest.archiveSha256) {
    throw 'The VST3 archive hash does not match the installer manifest.'
}
foreach ($runtime in @('MSVCP140.dll', 'VCRUNTIME140.dll', 'VCRUNTIME140_1.dll')) {
    if (-not (Test-Path -LiteralPath (Join-Path "$env:WINDIR\System32" $runtime) -PathType Leaf)) {
        throw "Missing 64-bit Microsoft Visual C++ runtime file $runtime. Install the current Microsoft Visual C++ Redistributable (x64), then retry."
    }
}
if (Test-Path -LiteralPath $TargetPath) {
    if ((Test-Path -LiteralPath $receiptPath -PathType Leaf) -and
        (Test-Path -LiteralPath $binaryPath -PathType Leaf) -and
        (Get-Sha256 $binaryPath) -eq $manifest.binarySha256) {
        Write-Host "Already installed: $TargetPath"
        exit 0
    }
    throw "A different SHIFIS-Vox bundle already exists at $TargetPath. Nothing was replaced."
}

$scratch = Join-Path $env:TEMP ('shifis-install-' + [guid]::NewGuid().ToString('N'))
try {
    New-Item -ItemType Directory -Path $scratch -Force | Out-Null
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($payloadPath, $scratch)
    $source = Join-Path $scratch $pluginName
    $sourceBinary = Join-Path $source 'Contents\x86_64-win\SHIFIS-Vox.vst3'
    if (-not (Test-Path -LiteralPath (Join-Path $source 'Contents\Resources\moduleinfo.json') -PathType Leaf) -or
        -not (Test-Path -LiteralPath $sourceBinary -PathType Leaf) -or
        (Get-Sha256 $sourceBinary) -ne $manifest.binarySha256) {
        throw 'The extracted VST3 bundle failed verification.'
    }
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    Move-Item -LiteralPath $source -Destination $TargetPath
    @{ target = $TargetPath; binarySha256 = $manifest.binarySha256; version = $manifest.version } |
        ConvertTo-Json | Set-Content -LiteralPath $receiptPath -Encoding UTF8
    if (-not $customTarget) {
        New-Item -ItemType Directory -Path $supportRoot -Force | Out-Null
        Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $supportRoot 'Install-Test.ps1') -Force
        New-Item -Path $registryKey -Force | Out-Null
        $uninstallScript = Join-Path $supportRoot 'Install-Test.ps1'
        $uninstallCommand = '"{0}" -NoProfile -ExecutionPolicy Bypass -File "{1}" -Mode Uninstall -Scope {2}' -f
            (Join-Path $PSHOME 'powershell.exe'), $uninstallScript, $Scope
        New-ItemProperty -Path $registryKey -Name DisplayName -Value 'SHIFIS-Vox 0.1.3 (internal test)' -PropertyType String -Force | Out-Null
        New-ItemProperty -Path $registryKey -Name DisplayVersion -Value $manifest.version -PropertyType String -Force | Out-Null
        New-ItemProperty -Path $registryKey -Name Publisher -Value 'SHIFIS' -PropertyType String -Force | Out-Null
        New-ItemProperty -Path $registryKey -Name UninstallString -Value $uninstallCommand -PropertyType String -Force | Out-Null
    }
    Write-Host "Installed $TargetPath"
    Write-Host 'Restart the VST3 host to rescan plugins.'
} finally {
    if (Test-Path -LiteralPath $scratch) { Remove-Item -LiteralPath $scratch -Recurse -Force }
}
