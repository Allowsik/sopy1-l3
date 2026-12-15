#ifndef LAB_H
#define LAB_H
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// ERR dla funkcji ustawiających errno, np. calloc lub sigaddset.
// Wywołuj od razu po wykryciu błędu, żeby nie nadpisać errno.
#define ERR(what) do { perror(what); exit(EXIT_FAILURE); } while (0)

// pthread_* i sigwait zwracają numer błędu bezpośrednio.
// Obliczamy wyrażenie tylko raz. CHECK jest krótkim aliasem.
#define HANDLE_ERR(call) do { \
    int lab_rc_ = (call); \
    if (lab_rc_ != 0) { \
        fprintf(stderr, "%s:%d %s: %s\n", __FILE__, __LINE__, \
                #call, strerror(lab_rc_)); \
        exit(EXIT_FAILURE); \
    } \
} while (0)
#define CHECK(call) HANDLE_ERR(call)

// @ Walidacja argumentów | Zastępuje atoi. Odrzuca pusty argument, 3abc, przepełnienie i wartości poza zakresem. | W main najpierw sprawdź argc. Użycie w tour.c.
static inline void usage(const char *prog)
{
    fprintf(stderr, "Usage: %s N M\n", prog);
    exit(EXIT_FAILURE);
}

static inline int number(const char *s, int lo, int hi, const char *prog)
{
    char *end;
    errno = 0;
    long x = strtol(s, &end, 10);
    // end == s oznacza brak cyfr. *end != 0 oznacza śmieci na końcu.
    if (errno == ERANGE || end == s || *end != '\0' || x < lo || x > hi)
        usage(prog);
    return (int)x;
}

// @ Losowanie i sen w ms | draw zwraca liczbę z [lo, hi]. msleep wznawia sen po EINTR. | Dla małych zakresów z labu, lo ≤ hi. Przekaż adres prywatnego seed. Jeśli starter ma msleep, zachowaj tylko jedną definicję.
static inline int draw(unsigned *seed, int lo, int hi)
{
    // +1 uwzględnia górny koniec. Modulo daje niewielkie obciążenie rozkładu.
    return lo + rand_r(seed) % (hi - lo + 1);
}

static inline void msleep(unsigned ms)
{
    struct timespec t = {
        .tv_sec = ms / 1000,
        .tv_nsec = (long)(ms % 1000) * 1000000L
    };
    // Po przerwaniu drugi argument dostaje czas pozostały do końca.
    while (nanosleep(&t, &t) == -1)
        if (errno != EINTR) ERR("nanosleep");
}

// @ Maska dwóch sygnałów | Zbuduj zbiór i zablokuj oba sygnały w main przed pierwszym pthread_create. | Każdy nowy wątek dziedziczy maskę. Sam sigaddset jedynie zmienia zbiór.
static inline void block_pair(sigset_t *mask, int first, int second)
{
    if (sigemptyset(mask) == -1) ERR("sigemptyset");
    if (sigaddset(mask, first) == -1) ERR("sigaddset");
    if (sigaddset(mask, second) == -1) ERR("sigaddset");
    CHECK(pthread_sigmask(SIG_BLOCK, mask, NULL));
}
#endif
