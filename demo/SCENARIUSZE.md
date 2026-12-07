# Scenariusze demonstracyjne – parking

Każdy scenariusz uruchamia się jednym kliknięciem (plik `.bat` w Windows) albo jednym poleceniem w Linuksie. Scenariusz sam kompiluje potrzebną wersję programu, uruchamia parking w tle, wysyła żądania klientów, pokazuje ekran kontrolera i na koniec zamyka parking. Scenariusze 1–4 pokazują każdy problem dwa razy: najpierw w normalnej wersji (z blokadą – działa poprawnie), potem w wersji `make nolock` (bez blokady – widać błąd). Na koniec skrypt zawsze przywraca wersję z blokadą.

## Jak uruchomić

**Windows (przez WSL):**

1. Jednorazowo: zainstaluj WSL z Debianem i paczki `sudo apt install -y build-essential procps psmisc`, potem `setup.bat` (sprawdza WSL, gcc, make i kompiluje program). Jeśli czegoś brakuje, okno podpowie, co doinstalować.
2. Kliknij wybrany scenariusz, np. `1_dwa_auta_jedno_miejsce.bat`, albo `WSZYSTKIE_SCENARIUSZE.bat`.
3. Opcjonalnie otwórz obok `ekran_kontrolera_na_zywo.bat` – pokazuje odświeżany ekran kontrolera w czasie scenariusza.

Skrypt zatrzymuje się w ważnych miejscach i czeka na Enter, żeby można było wszystko omówić.

**Linux / maszyna z laboratorium** (w głównym katalogu projektu, tam gdzie `Makefile`):

```bash
bash demo/sh/setup.sh
bash demo/sh/scenariusz1.sh        # ... scenariusz7.sh
bash demo/sh/wszystkie.sh          # wszystkie po kolei
BEZ_PAUZ=1 bash demo/sh/wszystkie.sh   # bez zatrzymywania się
```

## Pliki

| Plik | Do czego |
| --- | --- |
| `setup.bat` / `sh/setup.sh` | Sprawdza narzędzia i kompiluje `bin/parking`, `bin/klient`, `bin/admin`. |
| `1_…bat` – `7_…bat` / `sh/scenariuszN.sh` | Pojedyncze scenariusze. |
| `WSZYSTKIE_SCENARIUSZE.bat` / `sh/wszystkie.sh` | Wszystkie scenariusze po kolei. |
| `ekran_kontrolera_na_zywo.bat` | Podgląd ekranu kontrolera na żywo w osobnym oknie. |
| `sh/lib.sh` | Wspólne funkcje: kompilacja normal/nolock, start i zamknięcie parkingu, pokazanie ekranu kontrolera. |

## Scenariusz 1 – Dwa samochody, jedno miejsce

**Założenie:** parking ma 10 miejsc, stoi na nim 9 aut, zostało jedno wolne miejsce. W tej samej chwili podjeżdżają dwa auta: WA11111 i KR22222. Obsługują je dwie różne bramki wjazdowe, które działają równolegle na tym samym liczniku miejsc.

**Problem:** data race typu „sprawdź, potem działaj” (check-then-act). Obie bramki mogą jednocześnie odczytać „zajęte 9/10” i obie uznać, że jest miejsce.

**Wynik z blokadą:** jedno auto ZREALIZOWANE, drugie ODRZUCONE – PARKING PEŁNY; kontroler OK.

**Wynik bez blokady:** oba auta ZREALIZOWANE, licznik pokazuje 10, na liście jest 10 numerów (jeden nadpisany), a kontroler pokazuje `BŁĄD: zajęte=10, aut na liście=10, wpuszczone-wypuszczone=11`.

**Rozwiązanie w kodzie:** `gate.c`, funkcja `handle()` – odczyt licznika, decyzja i zapis w jednej sekcji krytycznej pod `parking_mutex`.

## Scenariusz 2 – Ten sam numer rejestracyjny przy dwóch bramkach

**Założenie:** parking jest pusty. Auto SZ12345 (np. z podrobionymi tablicami) zgłasza wjazd jednocześnie przy bramce 1 i bramce 2.

**Problem:** data race na liście aut. Obie bramki przeszukują listę, zanim którakolwiek dopisze numer.

**Wynik z blokadą:** jedno ZREALIZOWANE, drugie ODRZUCONE – AUTO JUŻ NA PARKINGU.

**Wynik bez blokady:** oba ZREALIZOWANE, `BŁĄD: zajęte=1, aut na liście=1, wpuszczone-wypuszczone=2`.

**Rozwiązanie w kodzie:** przeszukanie listy `plates[]` i dopisanie numeru są w tej samej sekcji krytycznej (`gate.c`, `handle()`).

## Scenariusz 3 – Wjazd i wyjazd w tej samej chwili

**Założenie:** na parkingu stoi 5 aut. W tej samej chwili NOWY111 wjeżdża (bramka wjazdowa), a AUTO1 wyjeżdża (bramka wyjazdowa).

**Problem:** utracona aktualizacja (lost update). Obie bramki odczytują 5; jedna zapisuje 6, druga 4 – wygrywa ta, która zapisze później.

**Wynik z blokadą:** zajęte 5/10, kontroler OK.

**Wynik bez blokady:** zajęte 4 albo 6, a aut na liście 5 – np. `BŁĄD: zajęte=4, aut na liście=5, wpuszczone-wypuszczone=5`.

**Rozwiązanie w kodzie:** bramka wyjazdowa używa tego samego `parking_mutex` co wjazdowe. Ten sam błąd pokazywał `rndcnt_pth.c` z Lab 1.

## Scenariusz 4 – Tłok: 30 aut naraz na 10 miejsc

**Założenie:** pusty parking, 10 miejsc. `klient --burst 30` tworzy przez `fork()` 30 procesów-kierowców, które jednocześnie wkładają żądania do wspólnej kolejki.

**Problem:** wiele wyścigów naraz plus przepełnienie kolejki (16 miejsc).

**Wynik z blokadą:** `Wpuszczone: 10, odrzucone: 20`, kontroler OK.

**Wynik bez blokady:** około `Wpuszczone: 20, odrzucone: 10` i `BŁĄD: zajęte=10, aut na liście=10, wpuszczone-wypuszczone=20`.

**Rozwiązanie w kodzie:** `parking_mutex` w bramkach oraz kolejka producent–konsument z semaforami `empty`/`full`/`mutex` (`shm.c`, `req_push`/`req_pop`).

## Scenariusz 5 – Kolejka: obie bramki wjazdowe zablokowane

**Założenie:** administrator blokuje obie bramki wjazdowe, po czym podjeżdża 20 aut naraz.

**Co widać:** 16 żądań leży w kolejce (jej pojemność), a 4 kierowców śpi na semaforze `empty`, czekając na wolne miejsce w kolejce. Wszystkie 20 procesów `klient` są w stanie S (śpią) i nie zużywają procesora. Bramka wyjazdowa ma osobną kolejkę, więc nadal działa. Po odblokowaniu bramki 1 obsługuje ona całą kolejkę: 9 aut wjeżdża, 11 dostaje PARKING PEŁNY.

**Znane uproszczenie (pokazane w scenariuszu):** bramka, która już czekała na kolejce w chwili blokady, obsłuży jeszcze jedno żądanie. Dlatego pierwsze 2 auta (PRZED1, PRZED2) przejeżdżają mimo blokady.

**Mechanizmy:** problem producent–konsument, bufor cykliczny, czekanie na semaforze zamiast aktywnego czekania. Zablokowanie obu bramek to nie zakleszczenie, tylko zwykłe oczekiwanie.

## Scenariusz 6 – Admin zmniejsza pojemność w trakcie pracy

**Założenie:** na parkingu stoi 5 aut. Administrator zmienia pojemność z 10 na 3.

**Co widać:** parking od razu jest PEŁNY (wolne 0, nigdy ujemne). Nowe auto zostaje odrzucone. Po wyjeździe 2 aut nadal 3/3 – PEŁNY; dopiero trzeci wyjazd zwalnia miejsce i nowe auto wjeżdża. Kontroler cały czas OK.

**Mechanizmy:** zmiana pojemności pod `parking_mutex` (`admin.c`, `set_capacity`), wolne miejsca wyliczane na bieżąco (`free_spots`), historia czytana pod `stats_mutex`.

## Scenariusz 7 – Procesy, zombie, Ctrl+C i sprzątanie

**Założenie:** sprawdzamy „zdrowie” procesów i zasobów systemu.

**Co widać:** `pstree` pokazuje P0 i 4 dzieci (3 bramki + kontroler); `/dev/shm/parking_shm` istnieje; po `klient --burst 10` nie ma procesów `<defunct>`; po sygnale SIGINT (to samo co Ctrl+C) P0 wypisuje „Parking zamknięty, pamięć usunięta.”, plik w `/dev/shm` znika, nie zostaje żaden proces, a klient mówi „Parking nie jest uruchomiony”.

**Mechanizmy:** `fork`, `waitpid` (brak zombie), handler sygnału ustawiający flagę, `kill(SIGTERM)` do dzieci, `sem_destroy`, `shm_unlink`.
