@echo off
chcp 65001 >nul
title Scenariusz 2 - ten sam numer przy dwoch bramkach
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz2.sh
echo.
pause
