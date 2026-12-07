#!/usr/bin/env bash
# Scenariusz 1 – dwa samochody, jedno miejsce (wyścig o ostatnie miejsce).
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 1: Dwa samochody, jedno miejsce"
opis "Na parkingu (10 miejsc) stoi 9 aut, zostało 1 wolne miejsce."
opis "W tej samej chwili podjeżdżają dwa auta: WA11111 do bramki 1 i KR22222 do bramki 2."
opis "Obie bramki działają równolegle i sprawdzają ten sam licznik miejsc."
opis "Oczekujemy: wjeżdża DOKŁADNIE jedno auto, drugie dostaje PARKING PEŁNY."

przebieg() {
    krok "Wersja: $1"
    buduj "$1"; start_parking
    krok "Zapełniamy parking 9 autami"
    zapelnij 9
    krok "Dwa auta naraz próbują zająć ostatnie miejsce"
    naraz "wjazd WA11111" "wjazd KR22222"
    krok "Co jest na parkingu?"
    cmd ./bin/admin stan
    ekran
    werdykt
    stop_parking
}

przebieg normal
opis ""
opis "Z blokadą: bramka, która pierwsza weźmie parking_mutex, wpuszcza auto;"
opis "druga czeka pod drzwiami sekcji krytycznej i potem widzi już 10/10 → PARKING PEŁNY."
pauza

przebieg nolock
opis ""
opis "BEZ blokady: obie bramki odczytały zajęte=9, obie uznały, że jest miejsce i obie wpuściły auto."
opis "Obie wpisały numer w tę samą wolną pozycję listy, więc jeden numer zniknął."
opis "Licznik pokazuje 10, a wjechało 11 aut. Kontroler to wykrył: wpuszczone−wypuszczone=11."
opis "Rozwiązanie w kodzie: gate.c, handle() – sprawdzenie i zapis w JEDNEJ sekcji krytycznej."
