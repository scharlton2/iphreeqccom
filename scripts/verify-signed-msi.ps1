# Verify Authenticode signatures on IPhreeqcCOM MSI installers and the nested
# IPhreeqcCOM.dll. ZedGraph.dll and Microsoft CRT files are allowed to remain
# unsigned or Microsoft-signed.

[CmdletBinding()]
param(
  [Parameter(Mandatory = $true)]
  [string[]]$Path,

  [switch]$RequireSigned
)

$ErrorActionPreference = "Stop"

function Get-MsiProperty {
  param(
    [Parameter(Mandatory = $true)]$Database,
    [Parameter(Mandatory = $true)][string]$Name
  )

  $view = $Database.GetType().InvokeMember("OpenView", "InvokeMethod", $null, $Database, @(
      "SELECT Value FROM Property WHERE Property='$Name'"
    ))
  $view.GetType().InvokeMember("Execute", "InvokeMethod", $null, $view, $null) | Out-Null
  $record = $view.GetType().InvokeMember("Fetch", "InvokeMethod", $null, $view, $null)
  if ($null -eq $record) {
    return $null
  }
  return $record.GetType().InvokeMember("StringData", "GetProperty", $null, $record, 1)
}

function Assert-Signature {
  param(
    [Parameter(Mandatory = $true)][string]$FilePath,
    [Parameter(Mandatory = $true)][string]$Label
  )

  $signature = Get-AuthenticodeSignature -FilePath $FilePath
  Write-Output ("{0}: {1} ({2})" -f $Label, $signature.Status, $FilePath)
  if ($signature.SignerCertificate) {
    Write-Output ("  Signer: {0}" -f $signature.SignerCertificate.Subject)
  }
  if ($signature.TimeStamperCertificate) {
    Write-Output ("  Timestamp: {0}" -f $signature.TimeStamperCertificate.Subject)
  }

  if (-not $RequireSigned) {
    return
  }

  if ($signature.Status -ne "Valid") {
    throw "$Label is not validly signed: $($signature.Status)"
  }
  if (-not $signature.TimeStamperCertificate) {
    throw "$Label is missing an Authenticode timestamp"
  }
}

$installer = New-Object -ComObject WindowsInstaller.Installer
$msiPaths = @(
  $Path |
    ForEach-Object { $_ -split "," } |
    ForEach-Object { $_.Trim() } |
    Where-Object { $_ }
)

foreach ($item in $msiPaths) {
  $msi = Resolve-Path -Path $item
  Write-Output "==== $($msi.Path) ===="

  $database = $installer.GetType().InvokeMember(
    "OpenDatabase", "InvokeMethod", $null, $installer, @($msi.Path, 0)
  )
  $manufacturer = Get-MsiProperty -Database $database -Name "Manufacturer"
  $productName = Get-MsiProperty -Database $database -Name "ProductName"
  Write-Output "ProductName=$productName"
  Write-Output "Manufacturer=$manufacturer"
  if ($manufacturer -ne "U.S. Geological Survey") {
    throw "Unexpected MSI Manufacturer: $manufacturer"
  }

  Assert-Signature -FilePath $msi.Path -Label "MSI"

  $extractDir = Join-Path ([System.IO.Path]::GetTempPath()) ("iphreeqccom-msi-" + [guid]::NewGuid().ToString("N"))
  New-Item -ItemType Directory -Path $extractDir | Out-Null
  try {
    $arguments = @(
      "/a", "`"$($msi.Path)`"",
      "/qn",
      "TARGETDIR=`"$extractDir`""
    )
    $process = Start-Process -FilePath "$env:SystemRoot\System32\msiexec.exe" -ArgumentList $arguments -Wait -PassThru
    if ($process.ExitCode -ne 0) {
      throw "Administrative install of $($msi.Path) failed with exit code $($process.ExitCode)"
    }

    $dll = Get-ChildItem -Path $extractDir -Filter "IPhreeqcCOM.dll" -Recurse |
      Select-Object -First 1
    if (-not $dll) {
      throw "IPhreeqcCOM.dll was not found after extracting $($msi.Path)"
    }

    $versionInfo = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($dll.FullName)
    Write-Output ("IPhreeqcCOM.dll ProductName={0} ProductVersion={1}" -f $versionInfo.ProductName, $versionInfo.ProductVersion)
    if ($versionInfo.CompanyName -ne "U.S. Geological Survey") {
      throw "Unexpected IPhreeqcCOM.dll CompanyName: $($versionInfo.CompanyName)"
    }
    if ($versionInfo.OriginalFilename -ne "IPhreeqcCOM.dll") {
      throw "Unexpected IPhreeqcCOM.dll OriginalFilename: $($versionInfo.OriginalFilename)"
    }

    Assert-Signature -FilePath $dll.FullName -Label "IPhreeqcCOM.dll"
  }
  finally {
    if (Test-Path $extractDir) {
      Remove-Item -Path $extractDir -Recurse -Force -ErrorAction SilentlyContinue
    }
  }
}

Write-Output "MSI verification completed."
