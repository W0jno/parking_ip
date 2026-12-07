#!/usr/bin/env bash
# setup.sh – sprawdza narzędzia i kompiluje bin/parking, bin/klient, bin/admin.
cd "$(dirname "$0")/../.." || exit 1
brak=""
for t in gcc make perl pgrep ps; do command -v "$t" >/dev/null || brak="$brak $t"; done
if [ -n "$brak" ]; then
    echo "Brakuje narzędzi:$brak"
    echo "Zainstaluj je (Ubuntu / WSL):  sudo apt update && sudo apt install -y build-essential procps psmisc"
    exit 1
fi
# Na wypadek, gdyby Windows/git zamienił końce linii na CRLF: poprawiamy tylko takie pliki.
# (sed -i na dysku Windows wypisuje ostrzeżenia o prawach, więc nadpisujemy treść przez cat.)
for f in $(grep -l $'\r' demo/sh/*.sh 2>/dev/null); do
    sed 's/\r$//' "$f" > /tmp/parking_lf.tmp && cat /tmp/parking_lf.tmp > "$f"
done
pkill -INT -x parking 2>/dev/null
if make -B; then
    echo
    echo "Gotowe: bin/parking, bin/klient, bin/admin"
    ls -l bin/
else
    echo "Kompilacja NIE powiodła się."; exit 1
fi
