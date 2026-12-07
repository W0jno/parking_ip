#!/usr/bin/env bash
# Wszystkie scenariusze po kolei. BEZ_PAUZ=1 ./wszystkie.sh = bez zatrzymywania się.
cd "$(dirname "$0")" || exit 1
for s in 1 2 3 4 5 6 7; do
    bash "scenariusz$s.sh"
    if [ "${BEZ_PAUZ:-0}" != 1 ] && [ "$s" != 7 ]; then
        echo; read -r -p "  [Enter] = następny scenariusz " _
    fi
done
echo; echo "Koniec wszystkich scenariuszy."
