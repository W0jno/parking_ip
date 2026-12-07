#!/usr/bin/env bash
# Scenariusz 7 – procesy (fork), brak zombie, sygnały i sprzątanie pamięci współdzielonej.
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 7: Procesy, zombie, Ctrl+C i sprzątanie"
opis "Pokazujemy, że P0 utworzył przez fork() 4 procesy potomne, że po pracy nie zostają"
opis "procesy zombie i że po Ctrl+C (SIGINT) pamięć /dev/shm/parking_shm znika."

buduj normal; start_parking

krok "Drzewo procesów: P0 i jego 4 dzieci (3 bramki + kontroler)"
if command -v pstree >/dev/null; then cmd pstree -p "$PARK_PID"
else cmd ps -o pid,ppid,cmd --forest -C parking; fi
cmd ./bin/admin procesy

krok "Pamięć współdzielona istnieje jako plik w /dev/shm"
cmd ls -l /dev/shm/parking_shm

krok "klient --burst 10: 10 procesów potomnych, rodzic robi waitpid każdego"
cmd ./bin/klient --burst 10
echo "${C}\$ ps -ef | grep defunct${N}"
if ps -ef | grep -q '[d]efunct'; then zle "Są procesy zombie!"; else ok "Brak procesów zombie (<defunct>)."; fi
pauza

krok "Operator: shutdown (Ctrl+C = sygnał SIGINT do P0)"
cmd kill -INT "$PARK_PID"
wait "$PARK_PID"; PARK_PID=""
cmd tail -n 1 "$LOG"
opis "Handler SIGINT tylko ustawił flagę. P0 wysłał SIGTERM do dzieci, odebrał je waitpid,"
opis "zniszczył semafory (sem_destroy) i usunął pamięć (shm_unlink)."

krok "Sprawdzenie po zamknięciu"
cmd ls -l /dev/shm/parking_shm
echo "  procesy parking: $(pgrep -c -x parking)"
cmd ./bin/klient stan
ok "Nic nie zostało: ani procesów, ani pamięci współdzielonej."
