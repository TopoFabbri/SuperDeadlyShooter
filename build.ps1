param(
    [ValidateSet("Development", "DebugGame", "Shipping")]
    [string]$Configuration = "Development",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"

$ProjectRoot = "$PSScriptRoot\SuperDeadlyShooter"
$UProjectPath = "$ProjectRoot\SuperDeadlyShooter.uproject"
$TargetName = "SuperDeadlyShooterEditor"
$TargetPlatform = "Win64"

# Resolve Unreal Engine Build Batch File
$EngineBatchFile = "C:\Users\matuf\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat"

if (-not (Test-Path $EngineBatchFile)) {
    # Attempt to locate via registry or default paths if moved
    $Candidate = (Get-ChildItem -Path "C:\Program Files\Epic Games", "C:\Users\matuf\Epic Games" -Filter "Build.bat" -Recurse -Depth 4 -ErrorAction SilentlyContinue | Select-Object -First 1).FullName
    if ($Candidate) {
        $EngineBatchFile = $Candidate
    } else {
        Write-Error "Could not find Unreal Engine Build.bat. Please ensure UE 5.8 is installed."
        exit 1
    }
}

Write-Host "==> Building $TargetName ($TargetPlatform $Configuration)..." -ForegroundColor Cyan
Write-Host "    Project: $UProjectPath" -ForegroundColor DarkGray
Write-Host "    UBT:     $EngineBatchFile" -ForegroundColor DarkGray

$Arguments = @(
    $TargetName,
    $TargetPlatform,
    $Configuration,
    "-Project=`"$UProjectPath`"",
    "-WaitMutex",
    "-FromMsBuild"
)

if ($Clean) {
    Write-Host "==> Performing clean before build..." -ForegroundColor Yellow
    $CleanBatchFile = $EngineBatchFile -replace "Build\.bat$", "Clean.bat"
    if (Test-Path $CleanBatchFile) {
        & $CleanBatchFile @Arguments
    }
}

$Process = Start-Process -FilePath $EngineBatchFile -ArgumentList $Arguments -NoNewWindow -PassThru -Wait

if ($Process.ExitCode -eq 0) {
    Write-Host "==> Build SUCCEEDED!" -ForegroundColor Green
} else {
    Write-Host "==> Build FAILED with exit code $($Process.ExitCode)" -ForegroundColor Red
}

exit $Process.ExitCode
