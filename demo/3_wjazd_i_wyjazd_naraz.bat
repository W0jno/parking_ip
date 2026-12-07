@echo off
chcp 65001 >nul
title Scenariusz 3 - wjazd i wyjazd naraz
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz3.sh
echo.
pause
