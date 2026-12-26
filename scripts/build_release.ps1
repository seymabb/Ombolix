param(
    [string]$Version = "v1.0.0-rc2",
    [string]$RepoRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = "Stop"

$PackageSrc = Join-Path $RepoRoot "Saved\OmbolixPackage"
$BackendSrc = Join-Path $RepoRoot "OmbolixBackend"
$ReleasesDir = Join-Path $RepoRoot "Saved\Releases"
$StagingDir = Join-Path $ReleasesDir ("staging_Ombolix_" + $Version)
$ZipName = "Ombolix_${Version}_UE5.8_Win64.zip"
$ZipPath = Join-Path $ReleasesDir $ZipName
$ShaPath = "${ZipPath}.sha256"

if (-not (Test-Path $PackageSrc)) {
    Write-Error "BuildPlugin output not found at '$PackageSrc'. Run RunUAT.bat BuildPlugin first."
    exit 1
}

if (Test-Path $StagingDir) { Remove-Item -Recurse -Force $StagingDir }
New-Item -ItemType Directory -Force -Path $StagingDir | Out-Null
New-Item -ItemType Directory -Force -Path $ReleasesDir | Out-Null

# 1. Copy packaged UE 5.8 plugin (excluding HostProject temp build artifacts if present)
$PluginDst = Join-Path $StagingDir "Ombolix"
New-Item -ItemType Directory -Force -Path $PluginDst | Out-Null
Get-ChildItem -Path $PackageSrc -Force | Where-Object { $_.Name -ne "HostProject" } | ForEach-Object {
    Copy-Item -Path $_.FullName -Destination $PluginDst -Recurse -Force
}

# 2. Copy clean OmbolixBackend (strictly excluding .env, .venv, caches, pyc, budget ledger)
$BackendDst = Join-Path $StagingDir "OmbolixBackend"
New-Item -ItemType Directory -Force -Path $BackendDst | Out-Null
$ExcludeDirs = @(".venv", "venv", "__pycache__", ".pytest_cache")
$ExcludeFiles = @(".env", "daily_ledger.json")

Get-ChildItem -Path $BackendSrc -Recurse -Force | ForEach-Object {
    $rel = $_.FullName.Substring($BackendSrc.Length).TrimStart('\', '/')
    $parts = $rel -split '[\\/]'
    if ($parts | Where-Object { $ExcludeDirs -contains $_ }) { return }
    if (-not $_.PSIsContainer) {
        if ($ExcludeFiles -contains $_.Name -or $_.Extension -eq ".pyc") { return }
        $destFile = Join-Path $BackendDst $rel
        $destParent = Split-Path -Parent $destFile
        if (-not (Test-Path $destParent)) { New-Item -ItemType Directory -Force -Path $destParent | Out-Null }
        Copy-Item -Path $_.FullName -Destination $destFile -Force
    }
}

# 3. Copy root docs & studio guides
Copy-Item -Path (Join-Path $RepoRoot "LICENSE") -Destination $StagingDir -Force
Copy-Item -Path (Join-Path $RepoRoot "README.md") -Destination $StagingDir -Force
if (Test-Path (Join-Path $RepoRoot "CHANGELOG.md")) {
    Copy-Item -Path (Join-Path $RepoRoot "CHANGELOG.md") -Destination $StagingDir -Force
}
if (Test-Path (Join-Path $RepoRoot "docs")) {
    Copy-Item -Path (Join-Path $RepoRoot "docs") -Destination $StagingDir -Recurse -Force
}

# 3b. Integrity Gate: Ensure precompiled DLL, rule profiles, and docs exist in release package
$RequiredRelPaths = @(
    "Ombolix\Ombolix.uplugin",
    "Ombolix\Binaries\Win64\UnrealEditor-Ombolix.dll",
    "Ombolix\Config\OmbolixRules.default.json",
    "Ombolix\Config\Profiles\PC_AAA.json",
    "Ombolix\Config\Profiles\Mobile_VR.json",
    "Ombolix\Config\Profiles\Indie_Strict.json",
    "docs\ARCHITECTURE.md",
    "docs\CI_CD_INTEGRATION.md",
    "docs\CUSTOM_RULES_GUIDE.md",
    "docs\MEGAGRANTS_APPLICATION_PACK.md",
    "docs\DEMO_VIDEO_SCRIPT.md"
)
foreach ($reqRel in $RequiredRelPaths) {
    $reqFull = Join-Path $StagingDir $reqRel
    if (-not (Test-Path $reqFull)) {
        Write-Error "PACKAGING INTEGRITY ERROR: Missing required file in release staging: $reqRel"
        Remove-Item -Recurse -Force $StagingDir
        exit 1
    }
}
Write-Output "INTEGRITY_GATE_PASSED=True"

# 4. Automated Secret & .env Leak Scan on staging tree
$EnvLeaks = Get-ChildItem -Path $StagingDir -Recurse -File -Force | Where-Object { $_.Name -eq ".env" }
if ($EnvLeaks) {
    Write-Error ("SECURITY BLOCK: .env file found in release staging: " + ($EnvLeaks.FullName -join ", "))
    Remove-Item -Recurse -Force $StagingDir
    exit 1
}

$SecretPattern = 'AQ\.Ab8RN6|AIzaSy[A-Za-z0-9_-]{20,}|sk-ant-[A-Za-z0-9_-]{20,}|sk-proj-[A-Za-z0-9_-]{20,}'
$TextExts = @(".py", ".json", ".md", ".txt", ".bat", ".ps1", ".uplugin", ".ini", ".h", ".cpp", ".cs", ".example", ".yml")
$Leaks = @()
Get-ChildItem -Path $StagingDir -Recurse -File -Force | Where-Object { $TextExts -contains $_.Extension.ToLower() } | ForEach-Object {
    $hit = Select-String -Path $_.FullName -Pattern $SecretPattern -Quiet
    if ($hit) { $Leaks += $_.FullName }
}
if ($Leaks.Count -gt 0) {
    Write-Error ("SECURITY BLOCK: Potential secret detected in release staging: " + ($Leaks -join ", "))
    Remove-Item -Recurse -Force $StagingDir
    exit 1
}

# 5. Build Zip + SHA256
if (Test-Path $ZipPath) { Remove-Item -Force $ZipPath }
Compress-Archive -Path (Join-Path $StagingDir "*") -DestinationPath $ZipPath -CompressionLevel Optimal
$HashObj = Get-FileHash -Path $ZipPath -Algorithm SHA256
$ShaLine = "{0}  {1}" -f $HashObj.Hash.ToLower(), $ZipName
Set-Content -Path $ShaPath -Value $ShaLine -Encoding ASCII

$ZipInfo = Get-Item $ZipPath
Remove-Item -Recurse -Force $StagingDir

Write-Output "SECRET_SCAN_CLEAN=True"
Write-Output ("RELEASE_ZIP=" + $ZipPath)
Write-Output ("RELEASE_SIZE_BYTES=" + $ZipInfo.Length)
Write-Output ("RELEASE_SHA256=" + $HashObj.Hash.ToLower())
Write-Output ("RELEASE_SHA_FILE=" + $ShaPath)
