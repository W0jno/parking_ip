#!/usr/bin/env bash
# Scenariusz 5 – kolejka: obie bramki wjazdowe zablokowane, kierowcy czekają w kolejce.
source "$(dirname "$0")/lib.sh"

naglowek "SCENARIUSZ 5: Kolejka – bramki zablokowane, 20 kierowców czeka"
opis "Administrator blokuje obie bramki wjazdowe. Podjeżdża 20 aut naraz."
opis "Kolejka wjazdów ma 16 miejsc, więc 16 żądań w niej leży, a 4 kierowców śpi na"
opis "semaforze empty (czekają na wolne miejsce w kolejce). Nikt nie zużywa procesora."
opis "Po odblokowaniu jednej bramki wszyscy zostają obsłużeni."

buduj normal; start_parking

krok "Admin blokuje obie bramki wjazdowe"
cmd ./bin/admin blokuj 1
cmd ./bin/admin blokuj 2

krok "Znane uproszczenie: pierwsze 2 auta jeszcze przejdą"
opis "Każda bramka spała już na kolejce (req_pop), zanim admin ją zablokował."
opis "Obsłuży więc jeszcze jedno żądanie i dopiero potem zauważy blokadę."
cmd ./bin/klient wjazd PRZED1
cmd ./bin/klient wjazd PRZED2

krok "20 aut naraz (klient --burst 20 w tle)"
./bin/klient --burst 20 > /tmp/parking_burst.out &
BURST=$!
sleep 1.5
opis "Procesy klientów, które czekają (stan S = śpi na semaforze):"
cmd ps -o pid,stat,cmd -C klient | head -6
echo "  ... razem procesów klient: $(pgrep -c -x klient) (1 rodzic + 20 kierowców)"
ekran
opis "Bramki wjazdowe są ZABLOKOWANE, nic nie wjeżdża: żądania czekają w kolejce (OCZEKUJE)."
pauza

krok "Bramka wyjazdowa ma własną kolejkę, więc dalej działa"
cmd ./bin/klient wyjazd PRZED1

krok "Admin odblokowuje tylko bramkę 1 – ona obsługuje całą kolejkę"
cmd ./bin/admin odblokuj 1
wait "$BURST"
cmd cat /tmp/parking_burst.out
cmd ./bin/admin odblokuj 2
ekran
cmd ./bin/admin procesy
werdykt
opis ""
opis "Wynik: wolnych było 9 miejsc (stało tylko PRZED2), więc 9 aut wjechało, a 11 dostało"
opis "PARKING PEŁNY. Bramka 1 obsłużyła całą kolejkę sama, bo bramka 2 była zablokowana."
opis "Kolejka to bufor producent–konsument: semafory empty/full"
opis "usypiają klientów i bramki zamiast kręcić pętlą, a mutex chroni head/tail (shm.c)."
opis "Blokada obu bramek to nie zakleszczenie – to zwykłe oczekiwanie na odblokowanie."
