@echo off
setlocal
cd /d "%~dp0"
echo ==========================================================
echo   Compiling Tetris OOP Beamer Slides with pdfLaTeX (Pass 1)
echo ==========================================================
pdflatex -interaction=nonstopmode -halt-on-error main.tex
if errorlevel 1 exit /b 1

echo ==========================================================
echo   Compiling Tetris OOP Beamer Slides with pdfLaTeX (Pass 2)
echo ==========================================================
pdflatex -interaction=nonstopmode -halt-on-error main.tex
if errorlevel 1 exit /b 1

copy /Y main.pdf Tetris_OOP_Slides.pdf >nul
echo Done! Output: Tetris_OOP_Slides.pdf
