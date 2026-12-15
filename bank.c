#include "lab.h"

typedef struct { int money; pthread_mutex_t mutex; } Account;
typedef struct { Account *accounts; int N; } Bank;
typedef struct { Bank *bank; unsigned seed; int paid; } CashierArgs;

// Wspólny skarbiec to wariant z jednym kontem, zawsze o indeksie 0.
void deposit(Account *a, int value)
{
    CHECK(pthread_mutex_lock(&a->mutex));
    a->money += value; // odczyt i zapis w tej samej sekcji
    CHECK(pthread_mutex_unlock(&a->mutex));
}

// @ Kasjerzy • losowe skarbce | 100 wpłat po 1–50 do losowych kont. | CashierArgs, Bank, deposit. Dla jednego licznika wywołuj deposit(a, 1).
void *cashier(void *arg)
{
    CashierArgs *a = arg;
    for (int k = 0; k < 100; ++k) {
        int i = draw(&a->seed, 0, a->bank->N - 1);
        int value = draw(&a->seed, 1, 50);
        msleep(draw(&a->seed, 10, 30)); // blokada nie jest tu potrzebna
        deposit(&a->bank->accounts[i], value);
        a->paid += value; // tylko ten wątek zapisuje swój wynik
    }
    return NULL;
}

// @ Konwojent • odczyt i reset | Odbiera saldo każdego konta dokładnie raz. | Bank. Zebrana kwota może być mniejsza niż suma wszystkich wpłat.
typedef struct { Bank *bank; int collected; } Route;

void *collector(void *arg)
{
    Route *r = arg;
    for (int i = 0; i < r->bank->N; ++i) {
        msleep(200);
        Account *a = &r->bank->accounts[i];
        CHECK(pthread_mutex_lock(&a->mutex));
        int value = a->money;
        a->money = 0; // nikt nie wpłaci między odczytem i zerowaniem
        CHECK(pthread_mutex_unlock(&a->mutex));
        r->collected += value;
        printf("Collected %d from %d\n", value, i);
    }
    return NULL;
}

// @ Dwa mutexy • przelew i Bitronka | Blokuj mniejszy indeks jako pierwszy. Kierunek przelewu pozostaje niezależny od kolejności blokowania. | Bank. Dla zamiany zmień tylko operację wewnątrz sekcji. Nie blokuj dwa razy tego samego mutexa.
bool transfer(Bank *b, int from, int to, int amount)
{
    if (from < 0 || from >= b->N || to < 0 || to >= b->N ||
        from == to || amount <= 0) return false;
    int lo = from < to ? from : to;
    int hi = from < to ? to : from;
    Account *a = b->accounts;
    CHECK(pthread_mutex_lock(&a[lo].mutex));
    CHECK(pthread_mutex_lock(&a[hi].mutex));
    bool ok = a[from].money >= amount;
    if (ok) {
        a[from].money -= amount;
        a[to].money += amount;
    }
    CHECK(pthread_mutex_unlock(&a[hi].mutex));
    CHECK(pthread_mutex_unlock(&a[lo].mutex));
    return ok;
}

// @ Wszystkie mutexy • suma kont | Spójny odczyt mimo równoległych przelewów. | Bank. Każda operacja wielokontowa zajmuje blokady rosnąco.
int print_total(Bank *b)
{
    for (int i = 0; i < b->N; ++i)
        CHECK(pthread_mutex_lock(&b->accounts[i].mutex));
    int sum = 0;
    for (int i = 0; i < b->N; ++i) sum += b->accounts[i].money;
    for (int i = b->N - 1; i >= 0; --i)
        CHECK(pthread_mutex_unlock(&b->accounts[i].mutex));
    printf("Remaining: %d\n", sum);
    return sum;
}

// @ Test banku • init i destroy | Dwie kasy, trzy konta i konwojent. Sprawdza bilans po joinach. | Pełny bank.c. Oczekuj OK niezależnie od kolejności wykonania.
int main(void)
{
    Account accounts[3] = {0};
    Bank b = {accounts, 3};
    for (int i = 0; i < b.N; ++i)
        CHECK(pthread_mutex_init(&accounts[i].mutex, NULL));
    pthread_t t[2], car;
    CashierArgs args[2] = {{&b, 11, 0}, {&b, 12, 0}};
    Route route = {&b, 0};
    for (int i = 0; i < 2; ++i)
        CHECK(pthread_create(&t[i], NULL, cashier, &args[i]));
    CHECK(pthread_create(&car, NULL, collector, &route));
    msleep(100);
    transfer(&b, 2, 0, 1); // może się nie udać przy pustym koncie
    for (int i = 0; i < 2; ++i) CHECK(pthread_join(t[i], NULL));
    CHECK(pthread_join(car, NULL));
    bool ok = print_total(&b) + route.collected == args[0].paid + args[1].paid;
    printf("Collected: %d, %s\n", route.collected, ok ? "OK" : "ERROR");
    for (int i = 0; i < b.N; ++i)
        CHECK(pthread_mutex_destroy(&accounts[i].mutex));
    return !ok;
}
