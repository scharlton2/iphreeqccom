#
# IPhreeqcCOM distribution build for Visual Studio 2026 / GitHub Actions.
# Optional environment overrides: DATE, VER, REL, NAME
#

$ErrorActionPreference = "Stop"

function Get-PythonCommand {
  if (Get-Command py -ErrorAction SilentlyContinue) {
    return @("py", "-3")
  }
  if (Get-Command python -ErrorAction SilentlyContinue) {
    return @("python")
  }
  if (Get-Command python3 -ErrorAction SilentlyContinue) {
    return @("python3")
  }
  throw "Python is required to compute REL from rel.py"
}

function Get-MSBuildPath {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  if (-not (Test-Path $vswhere)) {
    throw "vswhere.exe was not found"
  }
  $msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" |
    Select-Object -First 1
  if ([string]::IsNullOrEmpty($msbuild) -or -not (Test-Path $msbuild)) {
    throw "MSBuild.exe was not found"
  }
  return $msbuild
}

function Get-VSInstallPath {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  $installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath |
    Select-Object -First 1
  if ([string]::IsNullOrEmpty($installPath)) {
    throw "Visual Studio installation path was not found"
  }
  return $installPath
}

function Get-MergeModuleDir {
  param([string]$InstallPath)

  $candidates = @()
  $redistRoot = Join-Path $InstallPath "VC\Redist\MSVC"
  if (Test-Path $redistRoot) {
    $candidates += Join-Path $redistRoot "v145\MergeModules"
    $candidates += Get-ChildItem $redistRoot -Directory |
      Sort-Object Name -Descending |
      ForEach-Object { Join-Path $_.FullName "MergeModules" }
  }

  foreach ($candidate in $candidates) {
    if (Test-Path (Join-Path $candidate "Microsoft_VC145_CRT_x64.msm")) {
      return $candidate
    }
  }
  throw "VC145 CRT merge modules were not found under $redistRoot"
}

function Get-WixInstallPath {
  $roots = @()
  if (-not [string]::IsNullOrEmpty($env:WIX)) {
    $roots += $env:WIX
  }
  $roots += @(
    "${env:ProgramFiles(x86)}\WiX Toolset v3.14\",
    "${env:ProgramFiles}\WiX Toolset v3.14\",
    "${env:ProgramFiles(x86)}\WiX Toolset v3.11\",
    "${env:ProgramFiles}\WiX Toolset v3.11\"
  )
  foreach ($root in $roots) {
    $bin = Join-Path $root.TrimEnd('\') "bin"
    if (Test-Path (Join-Path $bin "WixTasks.dll")) {
      return $bin
    }
    if (Test-Path (Join-Path $root.TrimEnd('\') "WixTasks.dll")) {
      return $root.TrimEnd('\')
    }
  }
  throw "WiX Toolset v3.14 was not found"
}

function Get-WixTargetsPath {
  param([string]$WixInstallPath)

  $candidates = @(
    "${env:ProgramFiles(x86)}\MSBuild\Microsoft\WiX\v3.x\Wix.targets",
    "${env:ProgramFiles}\MSBuild\Microsoft\WiX\v3.x\Wix.targets",
    (Join-Path $WixInstallPath "Wix.targets"),
    (Join-Path $WixInstallPath "bin\Wix.targets")
  )
  foreach ($candidate in $candidates) {
    if (Test-Path $candidate) {
      return $candidate
    }
  }
  throw "Wix.targets was not found"
}

function Invoke-MSBuildChecked {
  param(
    [string]$MSBuild,
    [string[]]$Arguments
  )
  Write-Output "MSBuild $($Arguments -join ' ')"
  & $MSBuild @Arguments
  if ($LASTEXITCODE -ne 0) {
    throw "MSBuild failed with exit code $LASTEXITCODE"
  }
}

function Invoke-Hhc {
  $hhcCandidates = @(
    "${env:ProgramFiles(x86)}\HTML Help Workshop\hhc.exe",
    "${env:ProgramFiles}\HTML Help Workshop\hhc.exe"
  )
  $hhc = $hhcCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
  if ([string]::IsNullOrEmpty($hhc)) {
    throw "hhc.exe was not found. Install HTML Help Workshop."
  }

  Push-Location help
  try {
    & $hhc ".\IPhreeqcCOM.hhp"
    # hhc returns 1 on success
    if ($LASTEXITCODE -ne 1 -and $LASTEXITCODE -ne 0) {
      throw "hhc failed with exit code $LASTEXITCODE"
    }
    if (-not (Test-Path ".\IPhreeqcCOM.chm")) {
      throw "IPhreeqcCOM.chm was not produced"
    }
  }
  finally {
    Pop-Location
  }
}

#
# set DATE
#
$parsedDate = $null
if ([string]::IsNullOrEmpty($Env:DATE)) {
  $parsedDate = Get-Date
}
else {
  $parsedDate = [datetime]::Parse($Env:DATE)
}
$Env:DATE = $parsedDate.ToString("MM/dd/yyyy")
$Env:RELEASE_DATE = $parsedDate.ToString("MMMM d, yyyy")

# prep for calls to Invoke-WebRequest
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

if ([string]::IsNullOrEmpty($Env:NAME)) {
  $Env:NAME = "IPhreeqcCOM"
}

#
# set VER
#
if ([string]::IsNullOrEmpty($Env:VER)) {
  $request = Invoke-WebRequest https://raw.githubusercontent.com/usgs-coupled/phreeqc-version/main/phreeqc-version.txt -UseBasicParsing
  $v = ($request.Content.Trim()) -split "\."
  if ([string]::IsNullOrEmpty($v[2])) {
    $v += 0
  }
  else {
    $v[2] = 1 + [int]$v[2]
  }
  $Env:ver_major = $v[0]
  $Env:ver_minor = $v[1]
  $Env:ver_patch = $v[2]
  $Env:VER = $v -join "."
}
else {
  $v = ($Env:VER) -split "\."
  $Env:ver_major = $v[0]
  $Env:ver_minor = $v[1]
  $Env:ver_patch = $v[2]
}
if ([string]::IsNullOrEmpty($v[0]) -or [string]::IsNullOrEmpty($v[1]) -or [string]::IsNullOrEmpty($v[2])) {
  throw "Bad VER"
}

#
# set REL
#
$relPy = Join-Path $env:TEMP "phreeqc-rel.py"
Invoke-WebRequest https://raw.githubusercontent.com/usgs-coupled/phreeqc-version/main/rel.py -OutFile $relPy -UseBasicParsing
$pythonCmd = Get-PythonCommand
$pythonExe = $pythonCmd[0]
$pythonArgs = @()
if ($pythonCmd.Length -gt 1) {
  $pythonArgs = $pythonCmd[1..($pythonCmd.Length - 1)]
}
$HEAD = & $pythonExe @pythonArgs $relPy
if ($HEAD -is [array]) {
  $HEAD = $HEAD[-1]
}
$HEAD = "$HEAD".Trim()
if ([string]::IsNullOrEmpty($Env:REL)) {
  $Env:REL = $HEAD
}

${Env:MSI_PATCH} = $Env:REL -replace '-.*', ''
${Env:VER_TAG} = "r$Env:REL"
${Env:VER_NUMTAG} = "-$Env:REL"
${Env:VERSION_LONG} = "$Env:ver_major.$Env:ver_minor.$Env:ver_patch.$Env:REL"
${Env:VER_UC} = "$Env:ver_major.$Env:ver_minor.$Env:ver_patch.$Env:REL"
${Env:MSI_VERSION} = "$Env:ver_major.$Env:ver_minor.$Env:MSI_PATCH"
${Env:FULLPKG} = "$Env:NAME-$Env:VER-$Env:REL"
${Env:DOWNLOADS} = "${Env:PUBLIC}\Downloads"

Write-Output "HEAD=$HEAD"
Write-Output "Env:DATE=$Env:DATE"
Write-Output "Env:RELEASE_DATE=$Env:RELEASE_DATE"
Write-Output "Env:ver_major=$Env:ver_major"
Write-Output "Env:ver_minor=$Env:ver_minor"
Write-Output "Env:ver_patch=$Env:ver_patch"
Write-Output "Env:VER=$Env:VER"
Write-Output "Env:REL=$Env:REL"
Write-Output "Env:MSI_PATCH=$Env:MSI_PATCH"
Write-Output "Env:VER_TAG=$Env:VER_TAG"
Write-Output "Env:VER_NUMTAG=$Env:VER_NUMTAG"
Write-Output "Env:VERSION_LONG=$Env:VERSION_LONG"
Write-Output "Env:MSI_VERSION=$Env:MSI_VERSION"
Write-Output "Env:FULLPKG=$Env:FULLPKG"
Write-Output "Env:DOWNLOADS=${Env:DOWNLOADS}"

# duplicate build/dist.sh
$sed_files = @(
  'build/version.h',
  'msi/examples/c/advect/README.txt',
  'msi/examples/fortran/advect/README.txt',
  'phreeqc3-doc/RELEASE.TXT'
)

foreach ($file in $sed_files) {
  (Get-Content $file) | ForEach-Object {
    $_ -replace "(#define *VER_MAJOR\s*)[0-9]*", "`${1}$Env:ver_major" `
       -replace "(#define *VER_MINOR\s*)[0-9]*", "`${1}$Env:ver_minor" `
       -replace "(#define *VER_PATCH\s*)[0-9]*", "`${1}$Env:ver_patch" `
       -replace "(#define *VER_REVISION\s*)[0-9]*", "`${1}$Env:MSI_PATCH" `
       -replace "@RELEASE_DATE@", "$Env:RELEASE_DATE" `
       -replace "@PHREEQC_VER@", "$Env:VER" `
       -replace "@PHREEQC_DATE@", "$Env:RELEASE_DATE" `
       -replace "@VERSION_LONG@", "$Env:VERSION_LONG" `
       -replace "@VER_DATE@", "$Env:RELEASE_DATE" `
       -replace "@VERSION@", "$Env:VER" `
       -replace "@REVISION@", "$Env:REL"
  } | Set-Content $file
}

$MsBuild = Get-MSBuildPath
$vsInstall = Get-VSInstallPath
$mergeDir = Get-MergeModuleDir -InstallPath $vsInstall
$wixInstall = Get-WixInstallPath
$wixTargets = Get-WixTargetsPath -WixInstallPath $wixInstall
$wixExtDir = $wixInstall
if (-not (Test-Path (Join-Path $wixExtDir "WixUIExtension.dll"))) {
  throw "WixUIExtension.dll was not found in $wixExtDir"
}

$Env:MergeDir = $mergeDir
$Env:WIX = $wixInstall.TrimEnd('\')
$wixInstall = $Env:WIX
$wixExtDir = $wixExtDir.TrimEnd('\')
$wixTargets = $wixTargets.TrimEnd('\')

Write-Output "MSBuild=$MsBuild"
Write-Output "VSInstall=$vsInstall"
Write-Output "MergeDir=$mergeDir"
Write-Output "WIX=$wixInstall"
Write-Output "WixTargetsPath=$wixTargets"
Write-Output "WixExtDir=$wixExtDir"

# build IPhreeqcCOM.chm
Invoke-Hhc

# build IPhreeqcCOM.dll (32-bit)
Invoke-MSBuildChecked -MSBuild $MsBuild -Arguments @(
  "IPhreeqcCOM.2026.sln", "/t:IPhreeqcCOM", "/p:Configuration=Release", "/p:Platform=Win32", "/m", "/nologo"
)

# build IPhreeqcCOM.dll (64-bit)
Invoke-MSBuildChecked -MSBuild $MsBuild -Arguments @(
  "IPhreeqcCOM.2026.sln", "/t:IPhreeqcCOM", "/p:Configuration=Release", "/p:Platform=x64", "/m", "/nologo"
)

$msiProps = @(
  "/p:WixTargetsPath=$wixTargets",
  "/p:WixExtDir=$wixExtDir",
  "/p:WixInstallPath=$wixInstall",
  "/p:WixToolPath=$wixInstall",
  "/p:WixTasksPath=$(Join-Path $wixInstall 'WixTasks.dll')",
  "/p:Major=$Env:ver_major",
  "/p:Minor=$Env:ver_minor",
  "/p:Patch=$Env:ver_patch",
  "/p:Build=$Env:MSI_PATCH",
  "/p:ExampleDir=examples"
)

# Build MSI projects directly so TargetName/OutputName cannot rename IPhreeqcCOM.dll.
Invoke-MSBuildChecked -MSBuild $MsBuild -Arguments (@(
  "msi\msi.wixproj", "/p:Configuration=Release", "/p:Platform=x86"
) + $msiProps)

Invoke-MSBuildChecked -MSBuild $MsBuild -Arguments (@(
  "msi\msi.wixproj", "/p:Configuration=Release", "/p:Platform=x64"
) + $msiProps)

$win32Built = "msi\bin\Release\IPhreeqcCOM.msi"
$x64Built = "msi\bin\x64\Release\IPhreeqcCOM.msi"
$win32Msi = "msi\bin\Release\$Env:FULLPKG-win32.msi"
$x64Msi = "msi\bin\x64\Release\$Env:FULLPKG-x64.msi"
if (-not (Test-Path $win32Built)) {
  throw "Missing $win32Built"
}
if (-not (Test-Path $x64Built)) {
  throw "Missing $x64Built"
}
Copy-Item $win32Built $win32Msi -Force
Copy-Item $x64Built $x64Msi -Force
if (-not (Test-Path $win32Msi)) {
  throw "Missing $win32Msi"
}
if (-not (Test-Path $x64Msi)) {
  throw "Missing $x64Msi"
}

Write-Output "Built $win32Msi"
Write-Output "Built $x64Msi"
Write-Output "Built help\IPhreeqcCOM.chm"
