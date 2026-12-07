@echo off
chcp 65001 >nul
title Scenariusz 6 - admin zmienia pojemnosc
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz6.sh
echo.
pause
