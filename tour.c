#include "lab.h"   // Zawsze pierwszy, ustawia _POSIX_C_SOURCE.
#include "tracks.h"

typedef struct {
    int *votes;              // M lokalnych liczników, początkowo 0
    pthread_mutex_t mutex;   // chroni TYLKO votes tej sceny
    int songCount;           // pisze tylko Sailor Twift, main czyta po join
} Stage;

typedef struct {
    Stage *stages;           // N scen, jedna wspólna tablica
    int N, M;
    bool stop;
    pthread_mutex_t mutex;   // chroni TYLKO stop
    sigset_t mask;
} SharedData;

typedef struct {
    pthread_t tid;
    int id;
    unsigned seed;           // stan generatora prywatny dla tej sceny
    SharedData *shared;      // ten sam adres dla wszystkich
} args_t;

// @ STOP • zapis i odczyt | Dwie funkcje do współpracy wątków. Worker sprawdza flagę po każdym opóźnieniu. | Wymaga SharedData i zainicjalizowanego mutex. Nie zwracaj wyniku przed unlock.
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

// @ Scena • głosowanie w pętli | Wątek losuje tytuł, potem oddaje głos co 100–300 ms. | args_t, Stage, tracks.h, should_stop. Dla etapu 1 zamień pętlę na 5 iteracji.
void *scene(void *arg)
{
    args_t *a = arg;
    SharedData *s = a->shared;
    Stage *stage = &s->stages[a->id]; // stała scena, niezależna od iteracji
    int j = draw(&a->seed, 0, s->M - 1);
    int index = (a->id + j) % SONG_COUNT;
    printf("Stage %d: %s\n", a->id, songs[index].title);

    for (;;) {
        msleep(draw(&a->seed, 100, 300));
        if (should_stop(s)) break;
        j = draw(&a->seed, 0, s->M - 1); // nowe losowanie przy każdym głosie
        CHECK(pthread_mutex_lock(&stage->mutex));
        ++stage->votes[j];              // lokalny indeks, nie index z katalogu
        CHECK(pthread_mutex_unlock(&stage->mutex));
    }
    return NULL;
}

// @ Maksimum i zerowanie | Zwraca pierwszy indeks największej dodatniej wartości lub −1 dla samych zer. | Stage i M. Funkcja sama blokuje scenę. Wywołaj bez trzymania jej mutexa.
int take_best(Stage *stage, int M)
{
    int best = -1, max = 0;
    CHECK(pthread_mutex_lock(&stage->mutex));
    // Całe szukanie oraz reset muszą odbywać się pod jednym lockiem.
    for (int j = 0; j < M; ++j) {
        if (stage->votes[j] > max) {  // >= wybrałoby ostatni remis
            max = stage->votes[j];
            best = j;
        }
    }
    if (best != -1) stage->votes[best] = 0;
    CHECK(pthread_mutex_unlock(&stage->mutex)); // także gdy best == -1
    return best;
}

// @ Przerwanie występu • tablica napisów | Wypisuje kolejne wersy. false oznacza przerwanie, true cały utwór. | tracks.h, should_stop. Nie trzymaj mutexa sceny w trakcie występu.
bool sing_song(SharedData *s, int id, int index)
{
    const Song *song = &songs[index];
    // Najpierw NULL, dopiero potem sen. Bez dodatkowych 250 ms na końcu.
    for (int k = 0; song->lines[k] != NULL; ++k) {
        msleep(250);
        if (should_stop(s)) return false;
        printf("Stage %d: %s\n", id, song->lines[k]);
    }
    return true;
}

// @ Sailor Twift • cykliczny przejazd | Jeden wątek obsługuje wszystkie sceny kolejno od zera. | take_best, sing_song, should_stop. Dla jednego obiegu użyj i < s->N i ++i.
void *sailor_twift(void *arg)
{
    SharedData *s = arg; // main przekazuje bezpośrednio wskaźnik na SharedData
    for (int i = 0; ; i = (i + 1) % s->N) {
        msleep(200);
        if (should_stop(s)) break;
        Stage *stage = &s->stages[i];
        int j = take_best(stage, s->M);
        if (j == -1) continue;  // for nadal wykona aktualizację i
        int index = (i + j) % SONG_COUNT;
        printf("Stage %d: Now playing %s\n", i, songs[index].title);
        if (!sing_song(s, i, index)) break; // nie doliczaj przerwanego
        ++stage->songCount;
    }
    return NULL;
}

// @ Raport • spójna macierz głosów | Zajmuje N blokad, kopiuje N × M liczb, zwalnia blokady i dopiero drukuje. | Limity z main to 16 × 8. Większe dane wymagają większego bufora. Nie kopiuj mutexów.
void print_votes(SharedData *s)
{
    int copy[16][8];
    for (int i = 0; i < s->N; ++i)
        CHECK(pthread_mutex_lock(&s->stages[i].mutex));
    for (int i = 0; i < s->N; ++i)
        memcpy(copy[i], s->stages[i].votes, s->M * sizeof(int));
    for (int i = s->N - 1; i >= 0; --i)
        CHECK(pthread_mutex_unlock(&s->stages[i].mutex));

    // flockfile chroni ciąg printf przed przeplataniem, nie chroni głosów.
    flockfile(stdout);
    for (int i = 0; i < s->N; ++i) {
        printf("Stage %d:", i);
        for (int j = 0; j < s->M; ++j) printf(" %d", copy[i][j]);
        putchar('\n');
    }
    funlockfile(stdout);
}

// @ Wątek sygnałowy • SIGINT i SIGUSR1 | Ctrl+C zatrzymuje wszystkich, USR1 drukuje raport. | W main wywołaj block_pair przed utworzeniem wątków. Nigdy nie czekaj w sigwait z zajętym mutexem.
void *signal_thread(void *arg)
{
    SharedData *s = arg;
    for (;;) {
        int sig;
        CHECK(sigwait(&s->mask, &sig)); // kod błędu do CHECK, sygnał do sig
        if (sig == SIGINT) {
            set_stop(s);
            break;                     // inaczej main utknie na join
        }
        if (sig == SIGUSR1) print_votes(s);
    }
    return NULL;
}

// @ Main • alokacja, create, join, destroy | Kompletny cykl życia programu. N wątków scen, Sailor Twift i odbiorca sygnałów. | Wszystkie fragmenty tour.c oraz oba nagłówki. W tej wersji shared jest obiektem na stosie.
int main(int argc, char **argv)
{
    if (argc != 3) usage(argv[0]);
    int N = number(argv[1], 2, 16, argv[0]);
    int M = number(argv[2], 1, 8, argv[0]);
    SharedData shared = {.N = N, .M = M, .stop = false};
    block_pair(&shared.mask, SIGINT, SIGUSR1);
    CHECK(pthread_mutex_init(&shared.mutex, NULL));

    args_t *args = calloc(N, sizeof *args);
    shared.stages = calloc(N, sizeof *shared.stages);
    if (!args || !shared.stages) ERR("calloc");
    for (int i = 0; i < N; ++i) {
        Stage *stage = &shared.stages[i];
        stage->votes = calloc(M, sizeof *stage->votes);
        if (!stage->votes) ERR("calloc");
        CHECK(pthread_mutex_init(&stage->mutex, NULL));
    }

    printf("PID %ld\n", (long)getpid());
    fflush(stdout);
    unsigned base = (unsigned)time(NULL);
    for (int i = 0; i < N; ++i) {
        args[i].id = i;
        args[i].seed = base + (unsigned)i;
        args[i].shared = &shared; // jeden wspólny obiekt
        CHECK(pthread_create(&args[i].tid, NULL, scene, &args[i]));
    }
    pthread_t artist, receiver;
    CHECK(pthread_create(&artist, NULL, sailor_twift, &shared));
    CHECK(pthread_create(&receiver, NULL, signal_thread, &shared));

    CHECK(pthread_join(receiver, NULL)); // wraca po SIGINT
    for (int i = 0; i < N; ++i) CHECK(pthread_join(args[i].tid, NULL));
    CHECK(pthread_join(artist, NULL));
    // Dopiero teraz serialny odczyt i zwalnianie bez blokad.
    int total = 0;
    for (int i = 0; i < N; ++i) {
        Stage *stage = &shared.stages[i];
        int left = 0;
        for (int j = 0; j < M; ++j) left += stage->votes[j];
        printf("Stage %d: %d votes, %d songs completed\n", i, left, stage->songCount);
        total += stage->songCount;
        CHECK(pthread_mutex_destroy(&stage->mutex));
        free(stage->votes);
    }
    printf("Total songs: %d\n", total);
    CHECK(pthread_mutex_destroy(&shared.mutex));
    free(shared.stages);
    free(args);
    return 0;
}
