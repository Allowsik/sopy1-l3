# Jak czytać treść zadania (L3)

## Pierwsze 10 minut, zanim napiszesz linijkę kodu
1. Przeczytaj całą treść. Wypisz etapy: po każdym `make CI=1`, push, zgłoszenie.
2. Narysuj wątki i strzałki: kto komu co przekazuje.
3. Wypełnij tabelkę: **dane | kto pisze / czyta | czym chronione | gdzie mieszka**.
4. Dla każdego wątku: jak się kończy (sam / flaga / cancel) i kto zwalnia jego pamięć.
5. Po 5 min dalej niejasne → pytasz prowadzącego (joinable czy detached? flaga czy cancel?).
6. Generator: zaznacz rodzaje wątków i sygnały według rysunku. Wklej i rób TYLKO etap 1.

## Etapami
- Piszesz tylko to, czego wymaga bieżący etap. Działa → `make CI=1` → push → zgłoś → piszesz dalej.
- Przyszłe etapy planujesz na kartce (punkt 3), nie w kodzie. W kodzie wolno tylko dobrać nazwy
  i struktury tak, żeby później dopisywać, a nie przepisywać.

## Gdzie co mieszka
- `shared_t` (na stosie main, wątki dostają wskaźnik): wszystko, co widzi więcej niż jeden wątek.
  Każde wspólne pole ma obok swój mutex.
- `args_t` (jedna na wątek): id, seed, wskaźnik na `shared_t`.
- Struktura z operacjami (bufor, kolejka): mutex W ŚRODKU struktury, operacje (`push`, `pop`)
  same lockują i same czekają. Wątek nie dotyka mutexu bufora.
- Wątek lockuje sam tylko wtedy, gdy kilka rzeczy musi się stać razem
  (np. zdejmij z pola i, postaw na polu j).
- Pod mutexem tylko odczyt i zapis wspólnych danych. Spanie, długie liczenie, `decode`/`display` poza mutexem.
- Zwalnia ten, kto zaalokował, albo main po `join`.

## Słownik: fraza z treści → kod
| W treści | W kodzie |
|---|---|
| wątek główny czeka na wątki / przyłącza je | joinable + `pthread_join` (nie detached) |
| dedykowany wątek obsługi sygnałów | osobny wątek z `sigwait` (generator B: osobny wątek) |
| wątek główny obsługuje sygnały | `sigwait` w pętli main (generator B: w main) |
| ustawia współdzieloną flagę / powiadamia o końcu | `int stop` w `shared_t` pod mutexem; wątki sprawdzają w każdej pętli, także w pętlach czekania |
| anuluje wątki | `pthread_cancel` + `pthread_join`; wątek może zginąć z mutexem → `cleanup_push(unlock)`, z `malloc` → `cleanup_push(free)` |
| anulowany jest jeden losowy wątek | pamiętaj, które już anulowane; `join` każdego dokładnie raz |
| chroniony mutexem | mutex obok danych, w tej samej strukturze |
| odrębny / dedykowany mutex na każdy element | tablica mutexów: `mtx[i]` chroni `tab[i]`; `init`/`destroy` w pętli |
| dwa elementy naraz (zamiana, przejście z i na j) | lock obu w kolejności rosnących indeksów, inaczej deadlock |
| zablokuj dostęp do całej tablicy | lock wszystkich `mtx[0..N-1]` rosnąco, potem unlock wszystkich |
| licznik (np. mety) blokowany mutexem | `lock; moj = ++licznik; unlock;` (numer bierzesz pod mutexem) |
| aktywne czekanie, czekaj X ms i spróbuj ponownie | pętla: lock → sprawdź → unlock → `msleep(X)` |
| co X ms wątek główny robi Y | pętla w main z `msleep(X)` (generator C) |
| co sekundę przez SIGALRM | `alarm(1)` na starcie i po każdym SIGALRM (jest jednorazowy); SIGALRM w masce |
| nie częściej niż co X | `pace()` ze ściągi; czas zapisuj PO spaniu |
| wszystkie wątki zdążyły sprawdzić, zanim… | bariera: licznik „skończyłem” + `myL` w wątku (zad. 1) |
| losuje (w wątku) | `rand_r(&seed)`, `seed` z `rand()` w main, w `args_t` |
| liczba z przedziału [a, b] | `a + rand_r(&seed) % (b - a + 1)` |
| bez zmiennych globalnych (ani statycznych) | wszystko w `shared_t`; `static` w funkcjach też odpada |
| zwalnia wszystkie zasoby | po `join`: `mutex_destroy`, `free`, także rzeczy „w drodze” (np. klatki w buforze) |
| tablica / macierz N×M (np. scena × pozycja) | płaska: `calloc(N * M)`, komórka `t[i * M + j]` (sekcja niżej) |
| mutex na każdą pozycję / podwójna tablica mutexów | `N * M` mutexów w płaskiej tablicy, `mx[i * M + j]` |

## Tablica 2D (N wierszy × M kolumn) jako jedna płaska
Wiersz = np. scena, kolumna = np. pozycja na scenie. **M = liczba kolumn** (długość wiersza), nie N.
```c
int *t = calloc(N * M, sizeof(int));          // calloc = od razu zera
if (t == NULL) ERR("calloc");

t[i * M + j]++;                               // wiersz i (0..N-1), kolumna j (0..M-1)
int *row = t + i * M;                         // wątek wiersza i: wskaźnik na SWÓJ wiersz,
row[j]++;                                     // dalej zwykła tablica M liczb, bez mnożenia
int j = rand_r(&seed) % M;                    // losowa kolumna 0..M-1
int ri = k / M, rj = k % M;                   // odwrotnie: komórka k → (wiersz, kolumna)

for (int i = 0; i < N; i++) {                 // wypisanie: wiersz po wierszu
    for (int j = 0; j < M; j++)
        printf("%d ", t[i * M + j]);
    printf("\n");
}
free(t);                                      // jeden calloc = jeden free
```
Mutexy w tym samym schemacie:
```c
// N sztuk = mutex na wiersz (np. na scenę), indeks mx[i]
// N * M sztuk = mutex na komórkę ("podwójna tablica mutexów"), indeks mx[i * M + j]
int K = N;                                    // albo N * M
pthread_mutex_t *mx = malloc(K * sizeof(pthread_mutex_t));
if (mx == NULL) ERR("malloc");
for (int k = 0; k < K; k++) HANDLE_ERR(pthread_mutex_init(&mx[k], NULL));
// ... po wszystkich join:
for (int k = 0; k < K; k++) HANDLE_ERR(pthread_mutex_destroy(&mx[k]));
free(mx);
```
- Cały wiersz przy mutexie na komórkę: lock `mx[i*M + 0]` … `mx[i*M + M-1]` po kolei, potem unlock wszystkich.
- Cała tablica: lock wszystkich rosnąco, zrób swoje, unlock wszystkich.

**Pułapka:** numer elementu w INNEJ tablicy to nie indeks komórki. Np. piosenka na pozycji j sceny i to
`songs[(i + j) % SONG_COUNT]` (tylko po tytuł), a jej głosy leżą w `t[i * M + j]`.
