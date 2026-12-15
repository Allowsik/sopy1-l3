#include "lab.h"
typedef struct {
    sigset_t mask;
    bool stop;
    pthread_mutex_t mutex;
} SharedData;
typedef struct { int id; SharedData *shared; } WorkerArgs;

void set_stop(SharedData *s)
{
    CHECK(pthread_mutex_lock(&s->mutex));
    s->stop = true;
    CHECK(pthread_mutex_unlock(&s->mutex));
}

bool should_stop(SharedData *s)
{
    CHECK(pthread_mutex_lock(&s->mutex));
    bool result = s->stop;    // kopię można czytać już poza blokadą
    CHECK(pthread_mutex_unlock(&s->mutex));
    return result;
}


// @ Trzech pracowników • pętla STOP | Po każdym śnie sprawdza flagę pod mutexem. | WorkerArgs, should_stop, lab.h. Wątek kończy się przez return NULL.
void *worker(void *arg)
{
    WorkerArgs *a = arg;
    for (;;) {
        msleep(500);
        if (should_stop(a->shared)) break;
        printf("Worker %d: Working...\n", a->id);
    }
    printf("Worker %d: Finishing...\n", a->id);
    return NULL;
}

// @ Pracownicy • sterowanie i main | SIGQUIT wypisuje status. SIGINT budzi odbiorcę, który ustawia STOP i wraca. | workers.c. Dołączenie pracowników przed destroy zapobiega użyciu zwolnionej pamięci.
void *receiver(void *arg)
{
    SharedData *s = arg;
    for (;;) {
        int sig;
        CHECK(sigwait(&s->mask, &sig));
        if (sig == SIGINT) {
            set_stop(s);
            return NULL;
        }
        puts("Workers are still working!");
    }
}

int main(void)
{
    SharedData data = {.stop = false};
    CHECK(pthread_mutex_init(&data.mutex, NULL));
    block_pair(&data.mask, SIGINT, SIGQUIT);
    pthread_t tid, ids[3];
    WorkerArgs workers[3];
    CHECK(pthread_create(&tid, NULL, receiver, &data));
    for (int i = 0; i < 3; ++i) {
        workers[i] = (WorkerArgs){i, &data};
        CHECK(pthread_create(&ids[i], NULL, worker, &workers[i]));
    }
    CHECK(pthread_join(tid, NULL));
    for (int i = 0; i < 3; ++i) CHECK(pthread_join(ids[i], NULL));
    CHECK(pthread_mutex_destroy(&data.mutex));
    puts("Goodbye!");
    return 0;
}
