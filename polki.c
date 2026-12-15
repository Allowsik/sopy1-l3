#include "lab.h"

// Bitronka, wariant treningowy. N półek i M pracowników.
// Mutex przypisany jest do miejsca, wymieniamy tylko wartości.
typedef struct { int item; pthread_mutex_t mu; } Shelf;
typedef struct { Shelf *shelves; int n; unsigned seed; } Worker;

void *sort_pair(void *arg)
{
    Worker *w = arg;
    for (int k = 0; k < 10; ++k) {
        int a = draw(&w->seed, 0, w->n - 1);
        int b = draw(&w->seed, 0, w->n - 2);
        if (b >= a) ++b;  // omiń a, bez ponawiania losowania
        if (a > b) { int tmp = a; a = b; b = tmp; }
        msleep(100);
        Shelf *left = &w->shelves[a], *right = &w->shelves[b];
        CHECK(pthread_mutex_lock(&left->mu));
        CHECK(pthread_mutex_lock(&right->mu));
        if (left->item > right->item) {
            // Tu sen symuluje trwanie zamiany obu zajętych produktów.
            msleep(50);
            int tmp = left->item;
            left->item = right->item;
            right->item = tmp;
        }
        CHECK(pthread_mutex_unlock(&right->mu));
        CHECK(pthread_mutex_unlock(&left->mu));
    }
    return NULL;
}

// @ Półki • tasowanie i start | Parametry N od 8 do 256 i M od 1 do 16. Test zachowania produktów. | sort_pair i lab.h. Dziesięć prób na osobę nie gwarantuje pełnego sortowania.
int main(int argc, char **argv)
{
    if (argc != 3) usage(argv[0]);
    int n = number(argv[1], 8, 256, argv[0]);
    int m = number(argv[2], 1, 16, argv[0]);
    Shelf s[256];
    Worker w[16];
    pthread_t tid[16];
    unsigned seed = (unsigned)time(NULL);
    for (int i = 0; i < n; ++i) {
        s[i].item = i + 1;
        CHECK(pthread_mutex_init(&s[i].mu, NULL));
    }
    // Fisher–Yates przed startem pracowników, bez potrzeby blokowania.
    for (int i = n - 1; i > 0; --i) {
        int j = draw(&seed, 0, i);
        int tmp = s[i].item;
        s[i].item = s[j].item;
        s[j].item = tmp;
    }
    for (int i = 0; i < m; ++i) {
        w[i] = (Worker){s, n, seed + (unsigned)i};
        CHECK(pthread_create(&tid[i], NULL, sort_pair, &w[i]));
    }
    for (int i = 0; i < m; ++i) CHECK(pthread_join(tid[i], NULL));
    for (int i = 0; i < n; ++i) {
        printf("%d ", s[i].item);
        CHECK(pthread_mutex_destroy(&s[i].mu));
    }
    putchar('\n');
    return 0;
}
