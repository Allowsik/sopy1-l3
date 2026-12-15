# Ściąga SOP L3

## Tablica N x M jako płaska 1D (makra IDX)
Wklej do main.c (np. pod `#include`). Makra nie dają warningów, nawet nieużyte.
Opis: po wklejeniu najedź myszą na nazwę makra.

```c
/**
 * Płaski indeks komórki (row, column) w tablicy o colsnum kolumnach:
 * row * colsnum + column.
 * colsnum = liczba kolumn (M, długość wiersza), nie wierszy.
 * Przykład: votes[IDX(row, column, M)]++;
 *           mutex na komórkę: mx[IDX(row, column, M)]
 */
#define IDX(row, column, colsnum) ((row) * (colsnum) + (column))

/**
 * W drugą stronę: wiersz komórki o płaskim indeksie flatIndex
 * (flatIndex / colsnum). Para: IDX_COL.
 * Przykład, losowa komórka jednym losowaniem:
 *   int flatIndex = rand_r(&seed) % (N * M);
 *   int row = IDX_ROW(flatIndex, M), column = IDX_COL(flatIndex, M);
 */
#define IDX_ROW(flatIndex, colsnum) ((flatIndex) / (colsnum))

/**
 * W drugą stronę: kolumna komórki o płaskim indeksie flatIndex
 * (flatIndex % colsnum). Para: IDX_ROW.
 */
#define IDX_COL(flatIndex, colsnum) ((flatIndex) % (colsnum))
```

## Wypisywanie tablic
`print_array_2d` potrzebuje makra `IDX` (sekcja wyżej).

```c
/**
 * Wypisuje tablicę 1D w jednej linii: [   1   2   3 ]
 * Przykład: print_array_1d(shelves, N);
 * Jeśli inne wątki piszą do tablicy, wołaj pod mutexami (np. lock wszystkich).
 */
void print_array_1d(const int *array, int length)
{
    printf("[");
    for (int i = 0; i < length; i++)
        printf(" %3d", array[i]);
    printf(" ]\n");
}

/**
 * Wypisuje płaską tablicę rowsnum x colsnum jako macierz, jeden wiersz
 * w linii, każdy w formacie [   1   2   3 ].
 * Przykład: print_array_2d(votes, N, M);   (N wierszy, M kolumn)
 * Jeśli inne wątki piszą do tablicy, wołaj pod mutexami (np. lock wszystkich).
 */
void print_array_2d(const int *array, int rowsnum, int colsnum)
{
    for (int row = 0; row < rowsnum; row++)
    {
        printf("[");
        for (int column = 0; column < colsnum; column++)
            printf(" %3d", array[IDX(row, column, colsnum)]);
        printf(" ]\n");
    }
}
```

## Wątek odłączony przez atrybuty
```c
pthread_attr_t attr;                                          // 1. czysta kartka
pthread_attr_init(&attr);                                     // 2. wypełnij wartościami domyślnymi
pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);  // 3. zmień jedno pole
pthread_create(&w, &attr, praca, arg);                        //    wątek rodzi się z tymi ustawieniami
pthread_attr_destroy(&attr);                                  // 4. formularz do kosza
```

## Blokowanie sygnałów
```c
sigset_t set;
sigemptyset(&set);
sigaddset(&set, SIGINT);
sigaddset(&set, SIGQUIT);
pthread_sigmask(SIG_BLOCK, &set, NULL);
```

## Drobiazgi
| Co | Do czego |
|---|---|
| `rand() % (max_number + 1 - minimum_number) + minimum_number` | liczba z przedziału [minimum_number, max_number] |
| `ASAN_OPTIONS="detect_leaks=0"` | debugowanie |

## Funkcje L3: nazwa — co robi

### Sygnatury
| Nazwa | Co robi |
|---|---|
| `void* f(void* arg)` | funkcja wątku (zwraca wynik dla join, na końcu `return NULL`) |
| `void f(void* arg)` | sprzątacz dla cleanup_push (zwraca VOID, nie `void*`) |

### Wątki
| Nazwa | Co robi |
|---|---|
| `pthread_create(&tid, attr, f, arg)` | tworzy wątek, który odpala `f(arg)`; `attr = NULL` to domyślne |
| `pthread_join(tid, &ret)` | czeka na koniec wątku, do `ret` wpisuje jego wynik (`void*`) |
| `pthread_detach(tid)` | odłącza wątek: bez join, sprząta się sam |
| `pthread_self()` | zwraca tid bieżącego wątku |

### Atrybuty
| Nazwa | Co robi |
|---|---|
| `pthread_attr_init(&attr)` | wypełnia formularz domyślnymi wartościami |
| `pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED)` | wątki z tym attr rodzą się odłączone |
| `pthread_attr_destroy(&attr)` | formularz do kosza (po create) |

### Mutex
| Nazwa | Co robi |
|---|---|
| `PTHREAD_MUTEX_INITIALIZER` | inicjalizacja przy deklaracji (bez init) |
| `pthread_mutex_init(&m, NULL)` | inicjalizacja w kodzie (np. tablica mutexów w pętli) |
| `pthread_mutex_lock(&m)` | zamyka; jeśli zamknięty, czeka (NIE jest punktem anulowania) |
| `pthread_mutex_unlock(&m)` | otwiera |
| `pthread_mutex_destroy(&m)` | niszczy mutex (po join wszystkich wątków) |

### Losowanie
| Nazwa | Co robi |
|---|---|
| `srand(time(NULL))` | raz w main |
| `rand()` | w main: ziarno dla każdego wątku (`args[i].seed = rand()`) |
| `rand_r(&seed)` | w wątku: losowanie na własnym ziarnie |

### Sygnały
| Nazwa | Co robi |
|---|---|
| `sigemptyset(&set)` | czyści zbiór sygnałów |
| `sigaddset(&set, SIG)` | dodaje JEDEN sygnał (`SIGINT \| SIGQUIT` nie działa) |
| `sigfillset(&set)` / `sigdelset(&set, SIG)` | wszystkie sygnały / usuń jeden |
| `pthread_sigmask(SIG_BLOCK, &set, NULL)` | blokuje sygnały z set w bieżącym wątku (nowe wątki dziedziczą); `SIG_UNBLOCK` odblokowuje, `SIG_SETMASK` ustawia dokładnie set |
| `sigwait(&set, &sig)` | śpi do sygnału z set, numer wpisuje do sig (sygnał musi być zablokowany) |
| `kill(pid, SIG)` | wysyła sygnał do procesu |
| `pthread_kill(tid, SIG)` | wysyła sygnał do konkretnego wątku |
| `getpid()` | PID procesu |

### Anulowanie
| Nazwa | Co robi |
|---|---|
| `pthread_cancel(tid)` | prośba o koniec wątku (zadziała w punkcie anulowania) |
| `PTHREAD_CANCELED` | wynik join anulowanego wątku |
| punkty anulowania | `sleep`, `nanosleep`/`msleep`, `sigwait`, `pthread_join`, `pthread_testcancel` |
| `pthread_testcancel()` | sztuczny punkt anulowania (do pętli bez sleep) |
| `pthread_cleanup_push(f, arg)` | rejestruje sprzątacza: `f(arg)` wykona się, jeśli wątek zginie do pop |
| `pthread_cleanup_pop(1 / 0)` | zdejmuje sprzątacza; 1 = wykonaj go, 0 = nie; para w TYM SAMYM bloku |
| `pthread_setcancelstate(PTHREAD_CANCEL_DISABLE / ENABLE, &old)` | wyłącza / włącza anulowanie |

### Czas
| Nazwa | Co robi |
|---|---|
| `sleep(s)` | śpi s sekund |
| `msleep(ms)` | śpi ms milisekund (nanosleep w środku, jest w szkielecie / generatorze) |
| `clock_gettime(CLOCK_REALTIME, &t)` | wpisuje „teraz” do `struct timespec t` (`t.tv_sec + t.tv_nsec`) |
| `ELAPSED(start, end)` | UWAGA, dwie wersje! video-player.h (zad. 2) daje NANOSEKUNDY (`long`), tutorial daje SEKUNDY (`double`). Zawsze sprawdź definicję w nagłówku. |

1 s = 1000 ms = 1 000 000 us = 1 000 000 000 ns; `tv_nsec` musi być < 1 000 000 000.

## Wzorzec: „nie częściej niż co X”
Zad. 2 etap 2: 30 FPS = co 33 333 333 ns. Działa dla X < 1 s.

- `last` = moment POPRZEDNIEGO zdarzenia, zapisany PO spaniu.
- Zapis „now” sprzed spania = odstępy za krótkie (tak oblałem etap 2: mediana 24 ms zamiast 33).
- Start: `struct timespec last = {0, 0};`
- Użycie przed KAŻDYM zdarzeniem (też w pętli dobijania!): `pace(&last); display_frame(f);`

```c
#define INTERVAL_NS 33333333L
void pace(struct timespec *last)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    long passed = (now.tv_sec - last->tv_sec) * 1000000000L + (now.tv_nsec - last->tv_nsec);
    if (passed < INTERVAL_NS) {                      // minęło za mało -> dośpij resztę
        struct timespec t = {0, INTERVAL_NS - passed};
        nanosleep(&t, NULL);
    }
    clock_gettime(CLOCK_REALTIME, &now);             // moment zdarzenia = PO spaniu
    *last = now;                                     // (przez now, bo -fanalyzer marudzi przy clock_gettime(.., last))
}
```
