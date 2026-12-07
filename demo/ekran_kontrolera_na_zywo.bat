@echo off
chcp 65001 >nul
title Ekran kontrolera na zywo
echo Ten widok pokazuje na zywo ekran kontrolera podczas scenariuszy.
echo Otworz go obok okna scenariusza. Zamknij okno, gdy skonczysz.
echo.
wsl bash -c "touch /tmp/parking_demo.log; tail -n 0 -F /tmp/parking_demo.log 2>/dev/null"
