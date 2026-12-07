/*
 * controller.c – kontroler parkingu (4. proces potomny P0).
 * Konsument zdarzeń od bramek: prowadzi historię, co 0,5 s rysuje ekran stanu
 * i sprawdza niezmienniki (kontrola spójności OK / BŁĄD). Wykrywa skutki data race
 * w wersji NO_LOCK. Jedyny proces, który pisze na ekran terminala parkingu.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

static char err_msg[128];   /* opis pierwszej wykrytej niezgodności (pamięć prywatna kontrolera) */

/* Pętla kontrolera (nigdy nie wraca): odbiór zdarzeń → kontrola → ekran → 0,5 s snu. */
void controller_loop(shared_t *sh)
{
    static const char *gate_name[3] = { "Bramka wjazdowa 1:", "Bramka wjazdowa 2:", "Bramka wyjazdowa: " };
    for (;;) {
        /* 1. Odbierz wszystkie oczekujące zdarzenia i dopisz je do historii. */
        event_t e;
        while (ev_try_pop(&sh->ev_q, &e)) {
            sem_wait(&sh->stats_mutex);          /* historię czyta też admin; bez blokady zobaczyłby pół wpisu */
            sh->history[sh->events % HISTORY] = e;   /* bufor cykliczny: najstarszy wpis nadpisany */
            sh->events++;
            sem_post(&sh->stats_mutex);
        }

        /* 2. Spójna kopia stanu i kontrola. Bramki zmieniają occupied, plates i admitted/departed
         * w jednej sekcji parking_mutex, więc pod obiema blokadami (kolejność parking → stats)
         * widzimy zawsze stan „przed” albo „po” operacji, nigdy w połowie. */
        PARKING_LOCK(sh);
        sem_wait(&sh->stats_mutex);
        int cap = sh->capacity, occ = sh->occupied, fr = free_spots(sh);
        const char *pstate = park_state_str(sh);
        int listed = 0;
        for (int i = 0; i < MAX_SPOTS; i++)
            if (sh->plates[i][0] != '\0')
                listed++;
        long diff = sh->admitted - sh->departed;
        /* Niezmienniki: zajęte == aut na liście oraz zajęte == wpuszczone − wypuszczone.
         * (zajęte ≤ pojemność celowo nie: admin może legalnie zmniejszyć pojemność.) */
        if ((occ != listed || occ != diff) && sh->ctrl_state != CTRL_ERROR) {
            sh->ctrl_state = CTRL_ERROR;         /* BŁĄD zostaje na stałe, żeby nie zniknął z ekranu */
            snprintf(err_msg, sizeof err_msg, "BŁĄD: zajęte=%d, aut na liście=%d, wpuszczone-wypuszczone=%ld",
                     occ, listed, diff);
        }
        int bad = sh->ctrl_state == CTRL_ERROR;
        gate_t g[3];
        memcpy(g, sh->gates, sizeof g);
        event_t hist[HISTORY];
        memcpy(hist, sh->history, sizeof hist);
        long nev = sh->events;
        int n = history_len(sh) < 8 ? history_len(sh) : 8;
        sem_post(&sh->stats_mutex);
        PARKING_UNLOCK(sh);

        /* 3. Rysowanie z lokalnej kopii, już bez blokad (printf jest wolny). */
        char now[9];
        fmt_time(time(NULL), now);
        printf("\033[H\033[2J");                 /* wyczyść ekran terminala */
        printf(" PARKING                                    %s\n", now);
        printf(" Zajęte: %d/%d   Wolne: %d   Stan: %s\n", occ, cap, fr, pstate);
        for (int i = 0; i < 3; i++)
            printf(" %s  %s  (obsłużono %d)\n", gate_name[i],
                   g[i].state == GATE_BLOCKED ? "ZABLOKOWANA" : "AKTYWNA", g[i].served);
        printf(" Kontroler:          %s   Kontrola spójności: %s\n",
               bad ? "BŁĄD" : "AKTYWNY", bad ? "BŁĄD" : "OK");
        if (bad)
            printf(" %s\n", err_msg);
        printf(" ──────────────────────────────────────────────\n");
        print_history(hist, nev, n);             /* 8 ostatnich zdarzeń, najnowsze na dole */
        fflush(stdout);                          /* stdout może być plikiem (log) – wymuś zapis */
        usleep(500000);
    }
}
