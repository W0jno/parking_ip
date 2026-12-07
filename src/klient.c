/*
 * klient.c – program klienta (bin/klient), osobny od parkingu: kierowca przy bramce.
 * Jedno uruchomienie = jedno żądanie (WJAZD / WYJAZD) albo odczyt STAN.
 * Tryb --burst N tworzy N procesów (fork) wysyłających wjazd naraz – demonstracja wyścigu.
 * Wymogi: producent w schemacie producent–konsument, fork + waitpid.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "common.h"

/* Wysyła żądanie i wypisuje odpowiedź bramki. Zwraca 1 = ZREALIZOWANE, 0 = ODRZUCONE. */
static int request(shared_t *sh, req_type_t type, const char *plate)
{
    reply_t r = send_request(sh, type, plate);
    if (r.status == ST_DONE) {
        printf("ZREALIZOWANE: %s %s (%s), wolne miejsca: %d/%d\n", plate,
               type == REQ_IN ? "wjechał" : "wyjechał", gate_str(r.gate), r.free_after, r.capacity);
        return 1;
    }
    printf("ODRZUCONE: %s, powód: %s (%s), wolne miejsca: %d/%d\n", plate,
           reason_str(r.reason), gate_str(r.gate), r.free_after, r.capacity);
    return 0;
}

/* klient stan: odczyt bez kolejki, ale pod blokadą, żeby trzy liczby były z tej samej chwili. */
static void show_state(shared_t *sh)
{
    PARKING_LOCK(sh);
    printf("Zajęte: %d/%d, wolne: %d, stan: %s\n",
           sh->occupied, sh->capacity, free_spots(sh), park_state_str(sh));
    PARKING_UNLOCK(sh);
}

/* --burst N: N procesów-klientów naraz wysyła wjazd TEST001..; rodzic zlicza wyniki z kodów wyjścia. */
static void burst(shared_t *sh, int n)
{
    for (int i = 1; i <= n; i++) {
        if (fork() == 0) {               /* dziecko = osobny klient, dziedziczy mapowanie MAP_SHARED */
            char plate[16];
            snprintf(plate, sizeof plate, "TEST%03d", i);
            reply_t r = send_request(sh, REQ_IN, plate);
            exit(r.status == ST_DONE);   /* kod wyjścia 1 = wpuszczony, 0 = odrzucony */
        }
    }
    int admitted = 0, st;
    for (int i = 0; i < n; i++) {        /* waitpid każdego dziecka – inaczej zostałyby zombie */
        waitpid(-1, &st, 0);
        admitted += WEXITSTATUS(st);
    }
    printf("Wpuszczone: %d, odrzucone: %d\n", admitted, n - admitted);
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "wjazd") == 0)
        return request(shm_attach(), REQ_IN, argv[2]);
    if (argc == 3 && strcmp(argv[1], "wyjazd") == 0)
        return request(shm_attach(), REQ_OUT, argv[2]);
    if (argc == 2 && strcmp(argv[1], "stan") == 0) {
        show_state(shm_attach());
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--burst") == 0) {
        burst(shm_attach(), atoi(argv[2]));
        return 0;
    }
    printf("Użycie:\n  ./bin/klient wjazd <nr>\n  ./bin/klient wyjazd <nr>\n"
           "  ./bin/klient stan\n  ./bin/klient --burst <N>\n");
    return 0;
}
