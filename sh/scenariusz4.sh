#!/usr/bin/env bash
# Scenariusz 4 – tłok: 30 aut naraz na 10 miejsc (klient --burst 30).
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 4: Tłok – 30 aut naraz na 10 miejsc"
opis "Pusty parking, 10 miejsc. Polecenie klient --burst 30 robi 30 razy fork():"
opis "30 procesów-kierowców w tej samej chwili wkłada żądania do wspólnej kolejki,"
opis "a dwie bramki wjazdowe je pobierają (problem producent–konsument)."
opis "Oczekujemy: dokładnie 10 wpuszczonych i 20 odrzuconych."

przebieg() {
    krok "Wersja: $1"
    buduj "$1"; start_parking
    krok "30 aut naraz"
    cmd ./bin/klient --burst 30
    cmd ./bin/klient stan
    ekran
    werdykt
    stop_parking
}

przebieg normal
opis ""
opis "Z blokadą: 10/20. Kolejka (16 miejsc) i semafory empty/full zatrzymały nadmiar klientów,"
opis "a parking_mutex nie wpuścił nikogo ponad pojemność."
pauza

przebieg nolock
opis ""
opis "BEZ blokady: wpuszczonych jest ok. 20, choć miejsc jest 10. Licznik i lista pokazują 10,"
opis "bo połowa zapisów została nadpisana – kierowcy dostali ZREALIZOWANE, a parking o nich nie wie."
