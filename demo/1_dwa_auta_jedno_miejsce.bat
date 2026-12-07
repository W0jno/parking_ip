@echo off
chcp 65001 >nul
title Scenariusz 1 - dwa auta, jedno miejsce
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz1.sh
echo.
pause
