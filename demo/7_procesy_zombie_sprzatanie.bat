@echo off
chcp 65001 >nul
title Scenariusz 7 - procesy i sprzatanie
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz7.sh
echo.
pause
