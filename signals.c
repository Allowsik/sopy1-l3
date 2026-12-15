#include "lab.h"

// Uruchom ./signals dla Ctrl+C i Ctrl+\ . Argument 3 kończy po trzech SIGINT.
void *counter(void *arg)
{
    const sigset_t *mask = arg; // już wskaźnik, więc bez & w sigwait
    int count = 0;
    for (;;) {
        int sig;
        CHECK(sigwait(mask, &sig));
        if (sig == SIGQUIT) break;
        if (sig == SIGINT) printf("Counter: %d\n", ++count);
    }
    printf("Final: %d\n", count);
    return NULL;
}

// @ Ctrl+C × 3 albo licznik w wątku | Pierwsza ścieżka używa sigwait w main. Druga kończy po SIGQUIT. | counter i lab.h. Wysyłaj kolejne sygnały po wydruku, bo identyczne oczekujące sygnały standardowe mogą się zlać.
int main(int argc, char **argv)
{
    sigset_t mask;
    if (argc == 2 && strcmp(argv[1], "3") == 0) {
        if (sigemptyset(&mask) == -1) ERR("sigemptyset");
        if (sigaddset(&mask, SIGINT) == -1) ERR("sigaddset");
        CHECK(pthread_sigmask(SIG_BLOCK, &mask, NULL));
        puts("Ctrl+C x3");
        for (int i = 1; i <= 3; ++i) {
            int sig;
            CHECK(sigwait(&mask, &sig));
            printf("SIGINT %d/3\n", i);
        }
    } else {
        block_pair(&mask, SIGINT, SIGQUIT);
        puts("SIGINT +1, SIGQUIT stop");
        pthread_t tid;
        CHECK(pthread_create(&tid, NULL, counter, &mask));
        CHECK(pthread_join(tid, NULL)); // mask żyje do końca wątku
    }
    puts("Goodbye!");
    return 0;
}
