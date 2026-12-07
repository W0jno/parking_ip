#!/usr/bin/env bash
# Scenariusz 3 – wjazd i wyjazd w tej samej chwili (utracona aktualizacja licznika).
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 3: Wjazd i wyjazd w tej samej chwili"
opis "Na parkingu stoi 5 aut. W tej samej chwili auto NOWY111 wjeżdża (bramka wjazdowa),"
opis "a AUTO1 wyjeżdża (bramka wyjazdowa). Obie bramki zmieniają ten sam licznik zajętych."
opis "Oczekujemy: po obu operacjach nadal zajęte = 5 (+1 −1)."

przebieg() {
    krok "Wersja: $1"
    buduj "$1"; start_parking
    krok "Wjeżdża 5 aut"
    zapelnij 5
    krok "Jedno auto wjeżdża, drugie wyjeżdża – naraz"
    naraz "wjazd NOWY111" "wyjazd AUTO1"
    krok "Stan po operacjach"
    cmd ./bin/klient stan
    ekran
    werdykt
    stop_parking
}

przebieg normal
opis ""
opis "Z blokadą: bramki wykonały swoje zmiany po kolei (5→6→5 albo 5→4→5)."
pauza

przebieg nolock
opis ""
opis "BEZ blokady: obie bramki odczytały 5. Jedna zapisała 6, druga 4 – wygrał ten, kto zapisał później."
opis "Jedna zmiana przepadła (lost update): licznik nie zgadza się z listą aut."
opis "Dokładnie to samo robił program rndcnt_pth.c z Lab 1 (cnt++ w dwóch wątkach)."
