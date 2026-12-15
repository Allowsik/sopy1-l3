#include "lab.h"

typedef struct {
    int id, price, sold, revenue;
    unsigned seed;
} CashRegister;

// Każdy worker zapisuje tylko do swojego rekordu. Nie potrzeba mutexa.
void *cashier(void *arg)
{
    CashRegister *reg = arg;
    for (int k = 0; k < 5; ++k) {
        int count = draw(&reg->seed, 1, 4);
        msleep(draw(&reg->seed, 100, 300));
        reg->sold += count;
        reg->revenue += count * reg->price;
        printf("Cashier %d: sold %d\n", reg->id, count);
    }
    return NULL; // kończy wyłącznie bieżący wątek
}

// @ N wątków • argumenty i wyniki | Dynamiczne tablice, osobne ziarna i suma po joinach. | Wymaga cashier i CashRegister. Dla jednego wątku uruchom ./kasy 1.
int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "Usage: %s N\n", argv[0]); return 1; }
    int N = number(argv[1], 1, 128, argv[0]);
    pthread_t *tid = calloc(N, sizeof *tid);
    CashRegister *regs = calloc(N, sizeof *regs);
    if (!tid || !regs) ERR("calloc");
    unsigned base = (unsigned)time(NULL);
    for (int i = 0; i < N; ++i) {
        regs[i].id = i;
        regs[i].price = 10;
        regs[i].seed = base + (unsigned)i;
        // Nie &regs i nie &i. Każdy dostaje własny trwały element.
        CHECK(pthread_create(&tid[i], NULL, cashier, &regs[i]));
    }
    int sum = 0;
    for (int i = 0; i < N; ++i) {
        CHECK(pthread_join(tid[i], NULL)); // ten wynik jest już gotowy
        sum += regs[i].revenue;
    }
    printf("Total: %d\n", sum);
    free(regs);
    free(tid);
    return 0;
}
