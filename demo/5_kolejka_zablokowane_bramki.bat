@echo off
chcp 65001 >nul
title Scenariusz 5 - kolejka
cd /d "%~dp0.."
wsl bash demo/sh/scenariusz5.sh
echo.
pause
