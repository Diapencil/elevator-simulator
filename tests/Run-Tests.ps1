$ErrorActionPreference = 'Stop'
$project = Join-Path (Split-Path -Parent $PSScriptRoot) 'OOPFinal'
$testSource = Join-Path $PSScriptRoot 'SimulationTests.cpp'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $installation) {
    throw 'Visual Studio with the C++ desktop tools is required.'
}
$devCommand = Join-Path $installation 'Common7\Tools\VsDevCmd.bat'
$buildDirectory = Join-Path ([IO.Path]::GetTempPath()) ('OOPFinal-tests-' + [guid]::NewGuid())
New-Item -Path $buildDirectory -ItemType Directory | Out-Null
Push-Location -LiteralPath $buildDirectory
try {
    @"
@echo off
call "$devCommand" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
cl.exe /nologo /EHsc /std:c++20 /utf-8 /I"$project" "$testSource" "$project\Elevator.cpp" "$project\Passenger.cpp" "$project\Simulation.cpp" "$project\StatisticsAnalyzer.cpp" "$project\AssignmentStrategies.cpp" "$project\InputHandler.cpp" "$project\ConsoleRenderer.cpp" /Fe:SimulationTests.exe
if errorlevel 1 exit /b 1
SimulationTests.exe
exit /b %errorlevel%
"@ | Set-Content -LiteralPath 'build-tests.cmd' -Encoding OEM
    & cmd.exe /d /c build-tests.cmd
    if ($LASTEXITCODE -ne 0) {
        throw "Simulation tests failed with exit code $LASTEXITCODE."
    }
}
finally {
    Pop-Location
    foreach ($file in 'build-tests.cmd', 'SimulationTests.exe', 'SimulationTests.obj',
        'Elevator.obj', 'Passenger.obj', 'Simulation.obj', 'StatisticsAnalyzer.obj', 'AssignmentStrategies.obj', 'InputHandler.obj', 'ConsoleRenderer.obj') {
        $path = Join-Path $buildDirectory $file
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path
        }
    }
    Remove-Item -LiteralPath $buildDirectory
}
