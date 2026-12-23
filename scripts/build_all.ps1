$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location $projectRoot

Write-Host "=== [1/5] Building C++20 TetrisOOP & TetrisTests ==="
$vsDevCmd = "D:\Visual Studio\Community\Common7\Tools\VsDevCmd.bat"
$cmakeExe = "D:\Visual Studio\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$ninjaExe = "D:\Visual Studio\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

if (Test-Path $vsDevCmd) {
    cmd /c "`"$vsDevCmd`" -arch=x64 -host_arch=x64 && `"$cmakeExe`" -S `"$projectRoot`" -B `"$projectRoot\build`" -G Ninja -DCMAKE_MAKE_PROGRAM=`"$ninjaExe`" -DCMAKE_BUILD_TYPE=Release && `"$cmakeExe`" --build `"$projectRoot\build`" --parallel"
} else {
    cmake -S "$projectRoot" -B "$projectRoot\build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$projectRoot\build" --config Release --parallel
}
if ($LASTEXITCODE -ne 0) { throw "CMake build failed!" }

Write-Host "=== [2/5] Running 25-TC Automated Test Suite ==="
& "$projectRoot\build\TetrisTests.exe"
if ($LASTEXITCODE -ne 0) { throw "Automated test suite failed!" }

New-Item -ItemType Directory -Force "$projectRoot\slides\figures" | Out-Null
Copy-Item -Force "$projectRoot\tests\results\screenshots\*.png" "$projectRoot\slides\figures\"
New-Item -ItemType Directory -Force "$projectRoot\releases" | Out-Null

Write-Host "=== [3/5] Building Windows Installer (TetrisOOP_Setup.exe) ==="
$iscc = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) { $iscc = "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" }
& $iscc "$projectRoot\installer\TetrisOOP.iss"
if ($LASTEXITCODE -ne 0) { throw "Inno Setup packaging failed!" }

Write-Host "=== [4/5] Compiling LaTeX Beamer Slides with pdfLaTeX ==="
$miktexBin = "$env:LOCALAPPDATA\Programs\MiKTeX\miktex\bin\x64"
if (Test-Path $miktexBin) { $env:PATH = "$miktexBin;$env:PATH" }
Push-Location "$projectRoot\slides"
pdflatex --enable-installer -interaction=nonstopmode -halt-on-error main.tex
if ($LASTEXITCODE -ne 0) { Pop-Location; throw "pdflatex pass 1 failed!" }
pdflatex --enable-installer -interaction=nonstopmode -halt-on-error main.tex
if ($LASTEXITCODE -ne 0) { Pop-Location; throw "pdflatex pass 2 failed!" }
Copy-Item -Force "main.pdf" "Tetris_OOP_Slides.pdf"
Pop-Location

Write-Host "=== [5/5] Creating Portable, Clean Source Code & LaTeX Slide ZIP Archives ==="
$portableDir = "$projectRoot\releases\TetrisOOP_Portable"
if (Test-Path $portableDir) { Remove-Item -Recurse -Force $portableDir }
New-Item -ItemType Directory -Force "$portableDir\data" | Out-Null
Copy-Item -Force "$projectRoot\build\TetrisOOP.exe" "$portableDir\TetrisOOP.exe"
Copy-Item -Recurse -Force "$projectRoot\data\*" "$portableDir\data\"
if (Test-Path "$projectRoot\releases\TetrisOOP_Portable.zip") { Remove-Item -Force "$projectRoot\releases\TetrisOOP_Portable.zip" }
Compress-Archive -Path "$portableDir\*" -DestinationPath "$projectRoot\releases\TetrisOOP_Portable.zip" -Force

$stagingSrc = Join-Path $env:TEMP "TetrisOOP_Source_Staging"
if (Test-Path $stagingSrc) { Remove-Item -Recurse -Force $stagingSrc }
New-Item -ItemType Directory -Force "$stagingSrc\TetrisOOP_SourceCode" | Out-Null

foreach ($item in @("CMakeLists.txt", "README.md", "BAO_CAO_UI_BACH_KHOA.md", "include", "src", "data", "tests", "installer", "scripts")) {
    if (Test-Path "$projectRoot\$item") {
        Copy-Item -Recurse -Force "$projectRoot\$item" "$stagingSrc\TetrisOOP_SourceCode\$item"
    }
}
if (Test-Path "$projectRoot\releases\TetrisOOP_SourceCode.zip") { Remove-Item -Force "$projectRoot\releases\TetrisOOP_SourceCode.zip" }
Compress-Archive -Path "$stagingSrc\TetrisOOP_SourceCode\*" -DestinationPath "$projectRoot\releases\TetrisOOP_SourceCode.zip" -Force
Remove-Item -Recurse -Force $stagingSrc

$stagingSlides = Join-Path $env:TEMP "TetrisOOP_Slides_Staging"
if (Test-Path $stagingSlides) { Remove-Item -Recurse -Force $stagingSlides }
New-Item -ItemType Directory -Force "$stagingSlides\TetrisOOP_Slides_LaTeX" | Out-Null
foreach ($sItem in @("main.tex", "build_slides.bat", "Tetris_OOP_Slides.pdf", "theme", "sections", "figures")) {
    if (Test-Path "$projectRoot\slides\$sItem") {
        Copy-Item -Recurse -Force "$projectRoot\slides\$sItem" "$stagingSlides\TetrisOOP_Slides_LaTeX\$sItem"
    }
}
if (Test-Path "$projectRoot\releases\TetrisOOP_Slides_LaTeX.zip") { Remove-Item -Force "$projectRoot\releases\TetrisOOP_Slides_LaTeX.zip" }
Compress-Archive -Path "$stagingSlides\TetrisOOP_Slides_LaTeX\*" -DestinationPath "$projectRoot\releases\TetrisOOP_Slides_LaTeX.zip" -Force
Remove-Item -Recurse -Force $stagingSlides

Write-Host "=== ALL DELIVERABLES BUILT SUCCESSFULLY IN releases/ ==="
Get-ChildItem "$projectRoot\releases" | Select-Object Name, Length
