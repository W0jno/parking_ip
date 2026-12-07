@echo off
chcp 65001 >nul
title Setup - kompilacja projektu parking
cd /d "%~dp0.."
where wsl >nul 2>&1
if errorlevel 1 (
  echo Nie znaleziono WSL. Zainstaluj go poleceniem w PowerShell jako administrator:
  echo     wsl --install
  echo a potem uruchom komputer ponownie i odpal setup.bat jeszcze raz.
  pause
  exit /b 1
)
wsl -e true >nul 2>&1
if errorlevel 1 (
  echo WSL jest, ale brak zainstalowanej dystrybucji Linuksa. Uruchom:  wsl --install -d Ubuntu
  pause
  exit /b 1
)
wsl bash demo/sh/setup.sh
if errorlevel 1 (
  echo.
  echo Jesli brakuje narzedzi, wpisz w tym oknie:
  echo     wsl sudo apt update ^&^& wsl sudo apt install -y build-essential procps psmisc
)
echo.
pause
