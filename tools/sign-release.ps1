#requires -Version 5.1
# Local Windows release build. No certificate, PIN or private key is exported.
[CmdletBinding(DefaultParameterSetName='Sign')]
param(
    [Parameter(Mandatory,ParameterSetName='Sign')]
    [ValidatePattern('^[a-fA-F0-9]{40}$')][string]$Thumbprint,
    [Parameter(ParameterSetName='Sign')]
    [ValidatePattern('^https?://[^\s]+$')][string]$TimestampUrl='http://timestamp.digicert.com',
    [Parameter(Mandatory,ParameterSetName='Test')][switch]$BuildOnly
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sign = $PSCmdlet.ParameterSetName -eq 'Sign'

if ($sign) {
    $cert = Get-Item -LiteralPath "Cert:\CurrentUser\My\$Thumbprint" -ErrorAction Stop
    $now = Get-Date
    if (-not $cert.HasPrivateKey -or $cert.NotBefore -gt $now -or $cert.NotAfter -le $now -or
        $cert.Subject -eq $cert.Issuer -or
        '1.3.6.1.5.5.7.3.3' -notin @($cert.Extensions | Where-Object { $_.Oid.Value -eq '2.5.29.37' } | ForEach-Object { $_.EnhancedKeyUsages } | ForEach-Object { $_.Value })) {
        throw 'Expected a current CA-issued Code Signing certificate with an accessible private key.'
    }
    $chain = New-Object System.Security.Cryptography.X509Certificates.X509Chain
    try {
        $chain.ChainPolicy.RevocationMode = 'Online'
        $chain.ChainPolicy.RevocationFlag = 'ExcludeRoot'
        $null = $chain.ChainPolicy.ApplicationPolicy.Add(
            [System.Security.Cryptography.Oid]::new('1.3.6.1.5.5.7.3.3'))
        if (-not $chain.Build($cert)) { throw 'Windows could not verify the certificate chain.' }
    } finally { $chain.Dispose() }
    Write-Host "Signing with $($cert.Subject) [$Thumbprint]"
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$install = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $install) { throw 'Visual Studio C++ build tools are required.' }
$dev = Join-Path $install 'Common7\Tools\VsDevCmd.bat'
$sdk = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
$tool = Get-ChildItem -Path "$sdk\10.*\x64\signtool.exe" -File |
    Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1
if (-not $tool) { throw 'Install the Windows SDK Signing Tools.' }

function Build-Stage([string]$Arch, [string]$Stage) {
    $line = 'call "{0}" -no_logo -arch={1} -host_arch=x64 && call build.cmd {2}' -f $dev,$Arch,$Stage
    & $env:ComSpec /d /c $line
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $Arch $Stage" }
}

function Sign-Artifact([string]$File) {
    # /sha1 identifies the exact certificate. Both digests use SHA-256.
    & $tool.FullName sign /s My /sha1 $Thumbprint /fd SHA256 /tr $TimestampUrl /td SHA256 /d 'CVNSS4.0 Unicode' $File
    if ($LASTEXITCODE -ne 0) { throw "Signing failed: $File" }
    & $tool.FullName verify /pa /all /tw /v $File
    if ($LASTEXITCODE -ne 0) { throw "Trust or timestamp check failed: $File" }
    $sig = Get-AuthenticodeSignature -LiteralPath $File
    if ($sig.Status -ne 'Valid' -or $sig.SignatureType -ne 'Authenticode' -or
        $sig.SignerCertificate.Thumbprint -ne $Thumbprint -or -not $sig.TimeStamperCertificate) {
        throw "Unexpected publisher or missing timestamp: $File"
    }
}

Push-Location $root
try {
    foreach ($arch in 'x64','x86') {
        Build-Stage $arch core
        if ($sign) { Sign-Artifact "bin\$arch\CvnssCore.dll" }
        Build-Stage $arch tray
        if ($sign) { Sign-Artifact "bin\$arch\CVNSS4.exe" }
    }
    if (-not $sign) {
        Write-Host 'Build-only check complete. Nothing signed or published.'
        return
    }
    $id = [guid]::NewGuid().ToString('N')
    $staging = "dist\pending-$id"
    & python package.py --out $staging
    if ($LASTEXITCODE -ne 0) { throw 'Packaging failed.' }
    & python tools/verify_release.py --folder $staging --compare-build bin --defender --require-signer $Thumbprint
    if ($LASTEXITCODE -ne 0) { throw 'Packaged file verification failed. Do not distribute.' }
    Move-Item -LiteralPath $staging -Destination "dist\signed-$id"
    Write-Host "Verified packages: dist\signed-$id"
} finally { Pop-Location }
