/*
 * common.h – wspólne stałe, struktury pamięci współdzielonej i makra blokad.
 * Dołączany przez wszystkie programy: parking (P0, bramki, kontroler), klient, admin.
 * Realizuje wymóg: dane przechowywane w pamięci współdzielonej + semafory POSIX.
 * Teoria (semafor, sekcja krytyczna, producent–konsument): docs/TEORIA.md.
 */
#ifndef COMMON_H
#define COMMON_H

#include <semaphore.h>
#include <sys/types.h>
#include <time.h>

#define SHM_NAME         "/parking_shm"
#define DEFAULT_CAPACITY 10
#define MAX_SPOTS        50
#define PLATE_LEN        12      /* 11 znaków numeru + '\0' (Etap I: 1..11 znaków) */
#define QSIZE            16      /* pojemność kolejki żądań (Etap I: 0..16) */
#define EVQ_SIZE         20      /* pojemność bufora zdarzeń bramki → kontroler */
#define HISTORY          20      /* historia ostatnich zdarzeń (Etap I: 0..20) */
#define NSLOTS           32      /* ilu klientów może naraz czekać na odpowiedź */
#define RACE_DELAY_US    2000    /* sztuczne poszerzenie okna wyścigu, patrz gate.c */

typedef enum { REQ_IN, REQ_OUT } req_type_t;
typedef enum { ST_WAITING, ST_IN_PROGRESS, ST_DONE, ST_REJECTED } req_status_t;
typedef enum { RJ_NONE, RJ_FULL, RJ_ALREADY_IN, RJ_NOT_FOUND } reject_t;
typedef enum { EV_IN, EV_OUT, EV_REJECT } ev_type_t;
typedef enum { GATE_ACTIVE, GATE_BLOCKED } gate_state_t;
typedef enum { CTRL_ACTIVE, CTRL_ERROR } ctrl_state_t;

/* Żądanie klienta (klient → bramka). */
typedef struct {
    req_type_t type;            /* WJAZD / WYJAZD */
    char plate[PLATE_LEN];      /* numer rejestracyjny */
    int slot;                   /* w którym slocie klient czeka na odpowiedź */
} request_t;

/* Odpowiedź bramki (bramka → klient). */
typedef struct {
    req_status_t status;        /* OCZEKUJE / W TRAKCIE / ZREALIZOWANE / ODRZUCONE */
    reject_t reason;            /* powód odrzucenia */
    int gate;                   /* 1, 2 = wjazdowe, 3 = wyjazdowa */
    int free_after;             /* wolne miejsca po operacji */
    int capacity;               /* pojemność w chwili operacji */
} reply_t;

/* Zdarzenie (bramka → kontroler). */
typedef struct {
    time_t time;
    ev_type_t type;             /* WJAZD / WYJAZD / ODMOWA */
    char plate[PLATE_LEN];
    int gate;                   /* 1, 2, 3 */
    reject_t reason;            /* tylko dla ODMOWA */
} event_t;

/* Bramka. */
typedef struct {
    gate_state_t state;         /* AKTYWNA / ZABLOKOWANA */
    int served;                 /* liczba obsłużonych żądań */
    pid_t pid;
} gate_t;

/* Kolejka żądań – bufor cykliczny producent–konsument.
 * head = skąd czyta konsument, tail = gdzie pisze producent. */
typedef struct {
    request_t buf[QSIZE];
    int head, tail;
    sem_t mutex;                /* wyłączny dostęp do buf/head/tail */
    sem_t empty;                /* liczba wolnych miejsc */
    sem_t full;                 /* liczba żądań czekających na pobranie */
} req_queue_t;

/* Bufor zdarzeń – to samo co kolejka żądań, tylko dla event_t. */
typedef struct {
    event_t buf[EVQ_SIZE];
    int head, tail;
    sem_t mutex, empty, full;
} ev_queue_t;

/* Cały stan systemu – jedna struktura w pamięci współdzielonej /parking_shm. */
typedef struct {
    /* --- stan parkingu, chroniony przez parking_mutex --- */
    int  capacity;        /* zapisuje: P0 (start), admin; czytają: bramki, kontroler, klient, admin */
    int  occupied;        /* zapisują: bramki; czytają: kontroler, klient, admin */
    char plates[MAX_SPOTS][PLATE_LEN]; /* lista aut ("" = wolna pozycja); zapisują: bramki */
    gate_t gates[3];      /* 0, 1 = wjazdowe, 2 = wyjazdowa; state: admin, served/pid: bramki */
    sem_t parking_mutex;

    /* --- liczniki, historia i stan kontrolera, chronione przez stats_mutex --- */
    long admitted, departed;   /* zapisują: bramki; czyta: kontroler (niezmiennik) */
    long events;               /* liczba wszystkich zdarzeń; zapisuje kontroler */
    event_t history[HISTORY];  /* bufor cykliczny: zdarzenie nr k leży w history[k % HISTORY] */
    ctrl_state_t ctrl_state;   /* zapisuje kontroler; czyta admin */
    pid_t ctrl_pid;
    sem_t stats_mutex;

    /* --- kolejki producent–konsument (każda ma własne mutex/empty/full) --- */
    req_queue_t in_q;          /* klient → bramki wjazdowe 1 i 2 */
    req_queue_t out_q;         /* klient → bramka wyjazdowa */
    ev_queue_t  ev_q;          /* bramki → kontroler */

    /* --- sloty odpowiedzi: klient czeka w swoim slocie na wynik od bramki --- */
    reply_t replies[NSLOTS];       /* zapisuje bramka, czyta klient (po reply_ready) */
    sem_t   reply_ready[NSLOTS];   /* bramka robi post, gdy odpowiedź jest gotowa */
    int     slot_used[NSLOTS];     /* 1 = slot zajęty przez klienta; chroni slots_mutex */
    sem_t   slots_mutex;
    sem_t   slots;                 /* liczba wolnych slotów */
} shared_t;

/* NO_LOCK (make nolock) wyłącza TYLKO blokadę parkingu – demonstracja data race. */
#ifdef NO_LOCK
#define PARKING_LOCK(sh)
#define PARKING_UNLOCK(sh)
#else
#define PARKING_LOCK(sh)   sem_wait(&(sh)->parking_mutex)
#define PARKING_UNLOCK(sh) sem_post(&(sh)->parking_mutex)
#endif

/* Wolne miejsca są wyliczane (nie przechowywane). Po zmniejszeniu pojemności nie spadają poniżej 0. */
static inline int free_spots(const shared_t *sh)
{
    if (sh->occupied >= sh->capacity)
        return 0;
    return sh->capacity - sh->occupied;
}

/* Stan parkingu wyliczany z danych źródłowych: PEŁNY, gdy brak wolnych miejsc. */
static inline const char *park_state_str(const shared_t *sh)
{
    return free_spots(sh) == 0 ? "PEŁNY" : "DOSTĘPNY";
}

/* Ile wpisów historii jest ważnych (0..20). */
static inline int history_len(const shared_t *sh)
{
    return sh->events < HISTORY ? (int)sh->events : HISTORY;
}

/* Tekst powodu odrzucenia – dokładnie jak w dokumencie Etapu I. */
static inline const char *reason_str(reject_t r)
{
    switch (r) {
    case RJ_FULL:       return "PARKING PEŁNY";
    case RJ_ALREADY_IN: return "AUTO JUŻ NA PARKINGU";
    case RJ_NOT_FOUND:  return "BRAK AUTA NA PARKINGU";
    default:            return "";
    }
}

/* Tekst typu zdarzenia (Etap I: WJAZD, WYJAZD, ODMOWA). */
static inline const char *ev_str(ev_type_t t)
{
    switch (t) {
    case EV_IN:  return "WJAZD";
    case EV_OUT: return "WYJAZD";
    default:     return "ODMOWA";
    }
}

/* Nazwa bramki w komunikatach: "bramka 1", "bramka 2", "bramka wyjazdowa". */
static inline const char *gate_str(int gate)
{
    if (gate == 1) return "bramka 1";
    if (gate == 2) return "bramka 2";
    return "bramka wyjazdowa";
}

/* Zapisuje czas zdarzenia jako HH:MM:SS do buf (min. 9 bajtów). */
static inline void fmt_time(time_t t, char *buf)
{
    strftime(buf, 9, "%H:%M:%S", localtime(&t));
}

/* shm.c */
shared_t *shm_create(void);
shared_t *shm_attach(void);
void shm_destroy(shared_t *sh);
void req_push(req_queue_t *q, const request_t *r);
void req_pop(req_queue_t *q, request_t *r);
void ev_push(ev_queue_t *q, const event_t *e);
int  ev_try_pop(ev_queue_t *q, event_t *e);
reply_t send_request(shared_t *sh, req_type_t type, const char *plate);
void print_event(const event_t *e);
void print_history(const event_t *history, long events, int n);

/* gate.c, controller.c */
void gate_loop(shared_t *sh, int id);
void controller_loop(shared_t *sh);

#endif
