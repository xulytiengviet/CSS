# Scan only temporary copies prepared by verify_release.py. Never execute them.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ScanPath,
    [ValidatePattern('^[a-fA-F0-9]{40}$')][string]$RequireSigner
)
$ErrorActionPreference = 'Stop'
# The parent shell can be PowerShell 7, whose module path also contains
# incompatible versions of Windows PowerShell's built-in modules.
Import-Module "$PSHOME\Modules\Microsoft.PowerShell.Security\Microsoft.PowerShell.Security.psd1"
$root = (Resolve-Path -LiteralPath $ScanPath).ProviderPath
$status = Get-MpComputerStatus
if (-not $status.AMServiceEnabled -or -not $status.AntivirusEnabled -or
    $status.AMRunningMode -ne 'Normal' -or $status.DefenderSignaturesOutOfDate -or
    -not $status.AntivirusSignatureVersion) {
    throw 'Microsoft Defender must be active with up-to-date signatures. No verdict.'
}
Write-Output "Defender engine $($status.AMEngineVersion), definitions $($status.AntivirusSignatureVersion)"
$files = @(Get-ChildItem -LiteralPath $root -Recurse -File)
if ($files.Count -ne 6) { throw 'Missing or unexpected scan input. Check Protection history.' }
$verifiedCount = 0
foreach ($file in $files) {
    if ($file.Extension -in '.exe', '.dll') {
        $sig = Get-AuthenticodeSignature -LiteralPath $file.FullName
        Write-Output "$($file.Directory.Name)/$($file.Name) Authenticode $($sig.Status)"
        if ($sig.Status -notin 'Valid', 'NotSigned') { throw 'Invalid or unverifiable signature.' }
        if ($RequireSigner) {
            if ($sig.Status -ne 'Valid' -or $sig.SignatureType -ne 'Authenticode' -or
                $sig.SignerCertificate.Thumbprint -ne $RequireSigner -or
                -not $sig.TimeStamperCertificate) {
                throw "Expected a valid, timestamped publisher signature on $($file.Name)."
            }
            $verifiedCount++
        }
    }
}
if ($RequireSigner -and $verifiedCount -ne 4) { throw 'Expected four verified signatures.' }
$scanner = Join-Path $env:ProgramFiles 'Windows Defender\MpCmdRun.exe'
if (-not (Test-Path -LiteralPath $scanner -PathType Leaf)) {
    throw 'Defender CLI unavailable. No verdict.'
}
& $scanner -Scan -ScanType 3 -File $root
$result = $LASTEXITCODE
# A successfully remediated detection can also produce exit code zero.
$leaf = Split-Path -Leaf $root
$alerts = @(Get-MpThreatDetection | Where-Object {
    @($_.Resources | Where-Object { $_ -like "*$leaf*" }).Count -gt 0
})
foreach ($alert in $alerts) {
    $name = (Get-MpThreatCatalog -ThreatID $alert.ThreatID).ThreatName
    Write-Output "Defender alert $($alert.ThreatID) $name"
}
if ($result -ne 0 -or $alerts.Count -ne 0) {
    throw "Defender scan failed or detected a threat. Exit code $result. Check Protection history."
}
foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath $file.FullName -PathType Leaf)) {
        throw 'Scan input no longer present. Check Protection history.'
    }
}
Write-Output 'Defender returned no alert for the supplied folder. This is not a safety guarantee.'
