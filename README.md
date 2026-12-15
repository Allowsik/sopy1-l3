# SOP1 L3 · Wątki, mutexy i sygnały

**[Biblioteka offline](SOP1_L3.html)** — pobierz plik przyciskiem Download raw file i otwórz go w przeglądarce. Zacznij od „Rozpisz zadanie”. Klawisz / otwiera wyszukiwanie, Esc je czyści.

## Ćwiczenia

1. [Trening z podpowiedziami](SOP1_Trening.html) — pobierz HTML i otwórz lokalnie.
2. [Próbny arkusz Sailor Twift](SOP1_L3_Trasa.pdf) i [starter](SOP1_start.zip) do samodzielnej pracy.
3. [Kod źródłowy](src/) lub [paczka ZIP](SOP1_Kod.zip) z rozwiązaniami i Makefile.

## Uruchomienie na Linuksie

Z katalogu głównego repozytorium wykonaj

```sh
cd L3/src
make
./tour 3 4
```

W drugim terminalu wyślij `kill -USR1 PID`, podstawiając numer wypisany przez program. Ctrl+C kończy trasę.

| Program | Temat |
|---|---|
| `./kasy 4` | Argumenty i wyniki wątków |
| `./bank` | Przelewy i spójny odczyt sald |
| `./matrix` | Mutex na komórkę |
| `./polki 8 4` | Dwie blokady i zamiana produktów |
| `./signals` | Licznik sygnałów |
| `./workers` | Wspólna flaga STOP |
| `./tour 3 4` | Symulacja koncertu |

Każdy program ma osobny main. Do kompilacji pojedynczego przykładu wystarczy np. `make tour`. Materiały ćwiczeniowe do [L3](https://sop.mini.pw.edu.pl/pl/sop1/lab/l3/).
