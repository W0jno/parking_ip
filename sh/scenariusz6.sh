#!/usr/bin/env bash
# Scenariusz 6 – administrator zmniejsza pojemność poniżej liczby zaparkowanych aut.
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 6: Admin zmniejsza pojemność w trakcie pracy"
opis "Na parkingu stoi 5 aut. Administrator zmienia pojemność z 10 na 3."
opis "Parking ma pozostać PEŁNY, dopóki nie wyjedzie tyle aut, by zrobiło się miejsce."
opis "Zmiana pojemności odbywa się pod parking_mutex, więc żadna bramka nie sprawdza"
opis "warunku przy starej pojemności, a zapisuje przy nowej."

buduj normal; start_parking
krok "Wjeżdża 5 aut"
zapelnij 5

krok "Admin: pojemność 10 → 3"
cmd ./bin/admin pojemnosc 3
cmd ./bin/klient wjazd PO99999

krok "Wyjeżdżają kolejne auta"
cmd ./bin/klient wyjazd AUTO1
cmd ./bin/klient wyjazd AUTO2
cmd ./bin/klient stan
opis "Zajęte 3/3 – nadal PEŁNY."
cmd ./bin/klient wyjazd AUTO3
cmd ./bin/klient stan
cmd ./bin/klient wjazd PO99999

krok "Podgląd administratora"
cmd ./bin/admin historia
ekran
werdykt
opis ""
opis "Wolne miejsca są liczone na bieżąco (free_spots), nigdy poniżej 0, a kontroler celowo"
opis "nie sprawdza 'zajęte ≤ pojemność', bo admin może legalnie zmniejszyć pojemność."
