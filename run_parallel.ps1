
# ==============================================
# MINI JVM - PARALLEL EXECUTION
# ==============================================

$ErrorActionPreference = "Stop"

$root = $PSScriptRoot
$compiler = Join-Path $root "javacc.exe"
$samples = Join-Path $root "samples"
$output = Join-Path $root "output"
$logFolder = Join-Path $output "parallel_logs"

$maxThreads = 4

# Check project files
if (!(Test-Path $compiler)) {
    Write-Host "ERROR: javacc.exe not found!" -ForegroundColor Red
    exit 1
}

if (!(Test-Path $samples)) {
    Write-Host "ERROR: samples folder not found!" -ForegroundColor Red
    exit 1
}

New-Item -ItemType Directory -Force -Path $logFolder |
    Out-Null

$files = @(Get-ChildItem $samples -Filter "*.java" |
    Sort-Object Name)

if ($files.Count -eq 0) {
    Write-Host "No Java files found!"
    exit 1
}

$total = $files.Count
$passed = 0
$failed = 0

Write-Host ""
Write-Host "============================================"
Write-Host "    MINI JVM PARALLEL EXECUTION"
Write-Host "============================================"
Write-Host "Total programs : $total"
Write-Host "Worker threads : $maxThreads"
Write-Host ""

# Execute files in batches
for ($i = 0; $i -lt $total; $i += $maxThreads) {

    $batch = @(
        $files | Select-Object -Skip $i -First $maxThreads
    )

    $jobs = @()

    # Start concurrent compiler jobs
    foreach ($file in $batch) {

        $name = $file.BaseName
        $source = "samples/$($file.Name)"

        $stdout = Join-Path $logFolder "$name.log"
        $stderr = Join-Path $logFolder "$name.error.log"

        Write-Host "[START] $($file.Name)" -ForegroundColor Cyan

        $job = Start-Job -ArgumentList @(
            $compiler,
            $source,
            $root,
            $stdout,
            $stderr
        ) -ScriptBlock {

            param($exe, $src, $directory, $outLog, $errLog)

            Set-Location $directory

            & $exe $src --brief 1> $outLog 2> $errLog

            $exitCode = $LASTEXITCODE

            [PSCustomObject]@{
                Source = $src
                ExitCode = $exitCode
            }
        }

        $jobs += $job
    }

    # Wait for all jobs in this batch
    $jobs | Wait-Job | Out-Null

    foreach ($job in $jobs) {

        $result = Receive-Job $job
        $jobState = $job.State

        if ($jobState -eq "Completed" -and
            $null -ne $result -and
            $result.ExitCode -eq 0) {

            $name = [IO.Path]::GetFileNameWithoutExtension(
                $result.Source
            )

            $runtimeFile = Join-Path $output "$name\$name.output"
            $reportFile = Join-Path $output "$name\$name.combined.txt"

            if ((Test-Path $runtimeFile) -and
                (Test-Path $reportFile)) {

                $report = Get-Content $reportFile -Raw

                if ($report -match "Mini JVM Status:\s*SUCCESS") {
                    Write-Host "[PASS] $($result.Source)" `
                        -ForegroundColor Green
                    $passed++
                }
                else {
                    Write-Host "[FAIL] $($result.Source) - Runtime not successful" `
                        -ForegroundColor Red
                    $failed++
                }
            }
            else {
                Write-Host "[FAIL] $($result.Source) - Output missing" `
                    -ForegroundColor Red
                $failed++
            }
        }
        else {
            Write-Host "[FAIL] Compiler process failed" `
                -ForegroundColor Red
            $failed++
        }

        Remove-Job $job -Force
    }

    Write-Host ""
}

# Final summary
Write-Host ""
Write-Host "============================================"
Write-Host "          EXECUTION SUMMARY"
Write-Host "============================================"

Write-Host "Total programs : $total"
Write-Host "Passed         : $passed" -ForegroundColor Green
Write-Host "Failed         : $failed" -ForegroundColor Red

Write-Host "Maximum workers: $maxThreads"
Write-Host "Log directory  : $logFolder"

Write-Host "============================================"

if ($failed -gt 0) {
    exit 1
}
else {
    Write-Host "ALL PROGRAMS EXECUTED SUCCESSFULLY!" `
        -ForegroundColor Green
    exit 0
}
