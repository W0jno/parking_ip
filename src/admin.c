/*
 * admin.c – panel administratora (bin/admin), rozszerzenie na ocenę 4.
 * Osobny program dołączający do pamięci współdzielonej; jedno uruchomienie = jedna komenda:
 * stan, historia, procesy, blokuj/odblokuj bramkę, zmiana pojemności.
 * Wszystkie odczyty i zmiany stanu parkingu pod parking_mutex, historia pod stats_mutex.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"

static const char *gate_name[3] = { "Bramka wjazdowa 1", "Bramka wjazdowa 2", "Bramka wyjazdowa " };

/* admin stan: liczby i lista zaparkowanych aut – jeden spójny odczyt pod blokadą parkingu. */
static void show_state(shared_t *sh)
{
    PARKING_LOCK(sh);                    /* bez blokady lista mogłaby się zmienić w trakcie wypisywania */
    printf("Zajęte: %d/%d, wolne: %d, pojemność: %d, stan: %s\nZaparkowane samochody:\n",
           sh->occupied, sh->capacity, free_spots(sh), sh->capacity, park_state_str(sh));
    int n = 0;
    for (int i = 0; i < MAX_SPOTS; i++)
        if (sh->plates[i][0] != '\0')
            printf(" %2d. %s\n", ++n, sh->plates[i]);
    PARKING_UNLOCK(sh);
}

/* admin historia: ostatnie (max 20) zdarzenia, od najstarszego. */
static void show_history(shared_t *sh)
{
    sem_wait(&sh->stats_mutex);          /* historię dopisuje kontroler; bez blokady pół-zapisany wpis */
    printf("Historia (ostatnie %d z %ld zdarzeń):\n", history_len(sh), sh->events);
    print_history(sh->history, sh->events, history_len(sh));
    sem_post(&sh->stats_mutex);
}

/* admin procesy: PID, stan i liczba obsłużonych żądań bramek + stan kontrolera. */
static void show_procs(shared_t *sh)
{
    PARKING_LOCK(sh);                    /* kolejność parking → stats, jak w bramkach i kontrolerze */
    sem_wait(&sh->stats_mutex);
    for (int i = 0; i < 3; i++)
        printf("%s  PID %-7d obsłużono %-5d %s\n", gate_name[i], sh->gates[i].pid, sh->gates[i].served,
               sh->gates[i].state == GATE_BLOCKED ? "ZABLOKOWANA" : "AKTYWNA");
    printf("Kontroler          PID %-7d zdarzeń   %-5ld %s\n", sh->ctrl_pid, sh->events,
           sh->ctrl_state == CTRL_ERROR ? "BŁĄD" : "AKTYWNY");
    sem_post(&sh->stats_mutex);
    PARKING_UNLOCK(sh);
}

/* admin blokuj / odblokuj <1-3>. */
static void set_gate(shared_t *sh, int gate, gate_state_t state)
{
    PARKING_LOCK(sh);                    /* bramka czyta swój stan pod tą samą blokadą */
    sh->gates[gate - 1].state = state;
    PARKING_UNLOCK(sh);
    printf("%s: %s\n", gate_name[gate - 1], state == GATE_BLOCKED ? "ZABLOKOWANA" : "AKTYWNA");
}

/* admin pojemnosc <n>: zmniejszenie poniżej liczby zajętych jest dozwolone → stan PEŁNY. */
static void set_capacity(shared_t *sh, int capacity)
{
    PARKING_LOCK(sh);                    /* bez blokady bramka mogłaby sprawdzać miejsce przy starej pojemności */
    int old = sh->capacity;
    sh->capacity = capacity;
    printf("Pojemność: %d -> %d, zajęte: %d, wolne: %d, stan: %s\n", old, sh->capacity,
           sh->occupied, free_spots(sh), park_state_str(sh));
    PARKING_UNLOCK(sh);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "stan") == 0)
        show_state(shm_attach());
    else if (argc == 2 && strcmp(argv[1], "historia") == 0)
        show_history(shm_attach());
    else if (argc == 2 && strcmp(argv[1], "procesy") == 0)
        show_procs(shm_attach());
    else if (argc == 3 && strcmp(argv[1], "blokuj") == 0)
        set_gate(shm_attach(), atoi(argv[2]), GATE_BLOCKED);
    else if (argc == 3 && strcmp(argv[1], "odblokuj") == 0)
        set_gate(shm_attach(), atoi(argv[2]), GATE_ACTIVE);
    else if (argc == 3 && strcmp(argv[1], "pojemnosc") == 0)
        set_capacity(shm_attach(), atoi(argv[2]));
    else
        printf("Użycie: ./bin/admin <komenda>\n  stan | historia | procesy\n"
               "  blokuj <1-3> | odblokuj <1-3>\n  pojemnosc <1-%d>\n", MAX_SPOTS);
    return 0;
}
