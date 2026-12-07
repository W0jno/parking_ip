#!/usr/bin/env bash
# Scenariusz 2 – ten sam samochód przy obu bramkach naraz (duplikat numeru).
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 2: Ten sam numer rejestracyjny przy obu bramkach"
opis "Parking jest pusty. Ktoś ma podrobione tablice: auto SZ12345 podjeżdża"
opis "jednocześnie do bramki 1 i do bramki 2."
opis "Oczekujemy: wjeżdża tylko jedno, drugie dostaje AUTO JUŻ NA PARKINGU."

przebieg() {
    krok "Wersja: $1"
    buduj "$1"; start_parking
    krok "To samo auto naraz przy dwóch bramkach"
    naraz "wjazd SZ12345" "wjazd SZ12345"
    krok "Co jest na parkingu?"
    cmd ./bin/admin stan
    ekran
    werdykt
    stop_parking
}

przebieg normal
opis ""
opis "Z blokadą: druga bramka przeszukuje listę dopiero po zapisie pierwszej i znajduje SZ12345."
pauza

przebieg nolock
opis ""
opis "BEZ blokady: obie bramki przeszukały listę, zanim którakolwiek dopisała numer."
opis "Obie uznały, że auta nie ma, i obie je wpuściły. Wpuszczone=2, a na liście jest 1 auto."
opis "To ten sam błąd check-then-act co w scenariuszu 1, tylko dotyczy listy aut, a nie licznika."
