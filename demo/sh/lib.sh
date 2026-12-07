# lib.sh – wspólne funkcje scenariuszy demonstracyjnych (dołączane przez "source").
# Uruchamiane na Linuksie lub w WSL. Zawsze pracujemy w katalogu parking/.

cd "$(dirname "${BASH_SOURCE[0]}")/../.." || exit 1
LOG=/tmp/parking_demo.log     # tu trafia ekran kontrolera (P0 działa w tle)
PARK_PID=""
TRYB=""                        # aktualnie zbudowana wersja: "z blokadą" / "BEZ blokady"

# Kolory (tylko gdy wyjście to terminal).
if [ -t 1 ]; then B=$'\e[1m'; G=$'\e[32m'; R=$'\e[31m'; Y=$'\e[33m'; C=$'\e[36m'; N=$'\e[0m'
else B=; G=; R=; Y=; C=; N=; fi

naglowek() {   # duży nagłówek scenariusza
    echo
    echo "${B}${C}══════════════════════════════════════════════════════════════${N}"
    echo "${B}${C} $*${N}"
    echo "${B}${C}══════════════════════════════════════════════════════════════${N}"
}
opis()  { echo "$*"; }                                  # zwykły tekst objaśnienia
krok()  { echo; echo "${B}▶ $*${N}"; }                  # kolejny krok scenariusza
ok()    { echo "${G}✔ $*${N}"; }
zle()   { echo "${R}✘ $*${N}"; }
uwaga() { echo "${Y}! $*${N}"; }
cmd()   { echo "${C}\$ $*${N}"; "$@"; }                 # pokaż polecenie i je wykonaj

pauza() {      # w trybie BEZ_PAUZ=1 (np. wszystkie scenariusze naraz) nie czekamy
    [ "${BEZ_PAUZ:-0}" = 1 ] && return
    echo; read -r -p "  [Enter] = dalej " _
}

# Kompilacja: buduj normal | nolock. make nolock = -DNO_LOCK (makra blokady parkingu puste).
# make -B = zawsze kompiluj od nowa (make nie wie, że zmieniła się flaga -DNO_LOCK).
buduj() {
    if [ "$1" = nolock ]; then
        make -B EXTRA=-DNO_LOCK >/dev/null 2>&1 || { zle "Kompilacja nie powiodła się"; exit 1; }
        TRYB="BEZ blokady"; uwaga "Zbudowano wersję BEZ blokady parkingu (make nolock)"
    else
        make -B >/dev/null 2>&1 || { zle "Kompilacja nie powiodła się (uruchom setup)"; exit 1; }
        TRYB="z blokadą"; ok "Zbudowano normalną wersję z blokadą (make)"
    fi
}

# Start świeżego parkingu (pusty, pojemność 10). P0 działa w tle, ekran kontrolera idzie do $LOG.
start_parking() {
    stop_parking
    ./bin/parking > "$LOG" 2>&1 &
    PARK_PID=$!
    sleep 0.4
    ok "Parking uruchomiony (P0, PID $PARK_PID) – wersja: $TRYB"
}

# Zamknięcie jak operator: SIGINT (= Ctrl+C) do P0, który sam sprząta dzieci i pamięć.
stop_parking() {
    if [ -n "$PARK_PID" ] && kill -0 "$PARK_PID" 2>/dev/null; then
        kill -INT "$PARK_PID"; wait "$PARK_PID" 2>/dev/null
    elif pgrep -x parking >/dev/null; then          # parking z innego uruchomienia
        pkill -INT -x parking; sleep 0.5
    fi
    PARK_PID=""
}

# Pokazuje aktualny ekran kontrolera (ostatnia klatka z $LOG; kontroler rysuje co 0,5 s).
ekran() {
    sleep 0.8
    echo "${B}┌── ekran kontrolera (terminal parkingu) ──${N}"
    perl -0777 -ne '@f = split /\e\[H\e\[2J/; print $f[-1]' "$LOG" | sed 's/^/│/'
    echo "${B}└──────────────────────────────────────────${N}"
}

# Wpuszcza n aut AUTO1..AUTOn po kolei (bez wypisywania każdego).
zapelnij() {
    for i in $(seq 1 "$1"); do ./bin/klient wjazd "AUTO$i" >/dev/null; done
    cmd ./bin/klient stan
}

# Czy kontroler zgłosił BŁĄD?
kontroler_blad() { sleep 0.8; grep -aq 'BŁĄD:' "$LOG"; }

# Sprzątanie przy wyjściu (także po Ctrl+C): zamknij parking i wróć do wersji z blokadą.
sprzataj() {
    stop_parking
    if [ "$TRYB" = "BEZ blokady" ]; then echo; buduj normal; fi
}
trap sprzataj EXIT
trap 'echo; uwaga "Przerwano."; exit 130' INT

# Dwa żądania klientów w tej samej chwili: naraz "wjazd A" "wjazd B".
naraz() {
    echo "${C}\$ ./bin/klient $1  &  ./bin/klient $2   (oba w tej samej chwili)${N}"
    ./bin/klient $1 & local a=$!
    ./bin/klient $2 & local b=$!
    wait "$a" "$b"
}

# Werdykt po próbie: wersja z blokadą powinna dać OK, bez blokady – BŁĄD.
werdykt() {
    if kontroler_blad; then
        zle "Kontroler: BŁĄD – dane parkingu są niespójne (data race)."
    else
        ok "Kontroler: Kontrola spójności OK – dane są spójne."
    fi
}
