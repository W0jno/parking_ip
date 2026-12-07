/*
 * gate.c – bramki: wjazdowe nr 1 i 2 (id 0, 1, wspólna kolejka in_q) oraz wyjazdowa (id 2, out_q).
 * Wykonywane przez 3 procesy potomne P0. Każda bramka jest konsumentem żądań
 * i producentem zdarzeń dla kontrolera. Tu znajduje się sekcja krytyczna parkingu,
 * czyli miejsce eliminacji data race (wyścigi nr 1 i 2, patrz docs/TEORIA.md).
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

/* Obsługuje jedno żądanie: sprawdza warunki i zmienia stan parkingu. Zwraca odpowiedź dla klienta.
 * SEKCJA KRYTYCZNA: sprawdzenie i zapis MUSZĄ być w jednej blokadzie. Bez niej dwie
 * bramki odczytałyby zajęte=9 i obie wpuściły auto na ostatnie miejsce (wyścig 1),
 * a wjazd i wyjazd naraz zgubiłyby jedną aktualizację licznika (wyścig 2). */
static reply_t handle(shared_t *sh, const request_t *r, int id)
{
    reply_t rep;
    rep.gate = id + 1;

    PARKING_LOCK(sh);
    int occ = sh->occupied;              /* odczyt licznika – zapis dopiero po opóźnieniu */

    /* Szukamy auta na liście (found) i pierwszej wolnej pozycji (empty). */
    int found = -1, empty = -1;
    for (int i = 0; i < MAX_SPOTS; i++) {
        if (strcmp(sh->plates[i], r->plate) == 0)
            found = i;
        if (empty < 0 && sh->plates[i][0] == '\0')
            empty = i;
    }

    /* Decyzja. empty < 0 może się zdarzyć tylko w wersji NO_LOCK (lista rozjechana z licznikiem). */
    rep.reason = RJ_NONE;
    if (r->type == REQ_IN) {
        if (found >= 0)
            rep.reason = RJ_ALREADY_IN;
        else if (occ >= sh->capacity || empty < 0)
            rep.reason = RJ_FULL;
    } else {
        if (found < 0)
            rep.reason = RJ_NOT_FOUND;
    }

    usleep(RACE_DELAY_US);               /* sztucznie poszerzone okno wyścigu (demo NO_LOCK) */

    /* Zapis zmian. */
    if (rep.reason == RJ_NONE) {
        if (r->type == REQ_IN) {
            snprintf(sh->plates[empty], PLATE_LEN, "%s", r->plate);
            sh->occupied = occ + 1;
        } else {
            sh->plates[found][0] = '\0';
            sh->occupied = occ - 1;
        }
        /* Liczniki kontrolera pod stats_mutex. Kolejność blokad: parking → stats
         * (tak samo w kontrolerze i adminie), więc nie ma zakleszczenia. */
        sem_wait(&sh->stats_mutex);
        if (r->type == REQ_IN)
            sh->admitted++;
        else
            sh->departed++;
        sem_post(&sh->stats_mutex);
    }
    sh->gates[id].served++;
    rep.free_after = free_spots(sh);
    rep.capacity = sh->capacity;
    PARKING_UNLOCK(sh);

    rep.status = rep.reason == RJ_NONE ? ST_DONE : ST_REJECTED;
    return rep;
}

/* Pętla bramki (nigdy nie wraca). id: 0, 1 = wjazdowe, 2 = wyjazdowa. Nic nie wypisuje. */
void gate_loop(shared_t *sh, int id)
{
    req_queue_t *q = id < 2 ? &sh->in_q : &sh->out_q;
    for (;;) {
        /* 1. Zablokowana bramka nie pobiera żądań – przejmuje je druga bramka. */
        PARKING_LOCK(sh);                /* stan bramki zmienia admin, więc czytamy pod blokadą */
        int blocked = sh->gates[id].state == GATE_BLOCKED;
        PARKING_UNLOCK(sh);
        if (blocked) {
            usleep(200000);
            continue;
        }

        /* 2. Pobranie żądania (śpi na semaforze full, gdy kolejka jest pusta). */
        request_t r;
        req_pop(q, &r);
        sh->replies[r.slot].status = ST_IN_PROGRESS;   /* W TRAKCIE */

        /* 3. Sprawdzenie i zmiana stanu parkingu (sekcja krytyczna). */
        reply_t rep = handle(sh, &r, id);

        /* 4. Wynik do slotu klienta i pobudka. Po sem_post slot należy już do klienta. */
        sh->replies[r.slot] = rep;
        sem_post(&sh->reply_ready[r.slot]);

        /* 5. Zdarzenie dla kontrolera – PO zwolnieniu parking_mutex: gdyby bramka trzymała
         * blokadę i czekała na miejsce w pełnym buforze, a kontroler czekał na tę blokadę,
         * żaden by nie ruszył dalej (zakleszczenie). */
        event_t e;
        e.time = time(NULL);
        e.gate = id + 1;
        e.reason = rep.reason;
        snprintf(e.plate, PLATE_LEN, "%s", r.plate);
        if (rep.reason != RJ_NONE)
            e.type = EV_REJECT;
        else if (r.type == REQ_IN)
            e.type = EV_IN;
        else
            e.type = EV_OUT;
        ev_push(&sh->ev_q, &e);
    }
}
