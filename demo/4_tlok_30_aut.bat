@echo off
chcp 65001 >nul
title Scenariusz 4 - tlok 30 aut
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz4.sh
echo.
pause
