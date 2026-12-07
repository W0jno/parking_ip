@echo off
chcp 65001 >nul
title Wszystkie scenariusze
cd /d "%~dp0.."
wsl bash demo/sh/wszystkie.sh
echo.
pause
