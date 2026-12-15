#include "lab.h"

// Wersja dynamiczna. Każda komórka ma osobny mutex.
// Jedna płaska alokacja, bez osobnego malloc dla każdego wiersza.
typedef struct { int value; pthread_mutex_t mu; } Cell;
typedef struct { int rows, cols; Cell *cells; } Matrix;

Cell *at(Matrix *m, int i, int j)
{
    // Dla 3 × 4 komórka [1][2] leży pod indeksem 1*4+2 = 6.
    return &m->cells[i * m->cols + j];
}

void init_matrix(Matrix *m, int n, int k)
{
    if (n < 1 || n > 256 || k < 1 || k > 256) exit(EXIT_FAILURE);
    m->rows = n;
    m->cols = k;
    m->cells = calloc(n * k, sizeof *m->cells);
    if (!m->cells) ERR("calloc");
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < k; ++j)
            CHECK(pthread_mutex_init(&at(m,i,j)->mu, NULL));
}

// @ Macierz • komórka lub wiersz | Zwiększ jedną wartość albo zsumuj spójnie cały wiersz. | Matrix, at. Zakładamy poprawne indeksy. Przy wielu wierszach zajmuj blokady rosnąco po i, potem j.
void vote(Matrix *m, int i, int j)
{
    Cell *c = at(m, i, j);
    CHECK(pthread_mutex_lock(&c->mu));
    ++c->value;
    CHECK(pthread_mutex_unlock(&c->mu));
}

int row_sum(Matrix *m, int i)
{
    for (int j = 0; j < m->cols; ++j)
        CHECK(pthread_mutex_lock(&at(m,i,j)->mu));
    int sum = 0;
    for (int j = 0; j < m->cols; ++j) sum += at(m,i,j)->value;
    for (int j = m->cols - 1; j >= 0; --j)
        CHECK(pthread_mutex_unlock(&at(m,i,j)->mu));
    return sum;
}

// @ Macierz • test i sprzątanie | Przykład 3 × 4, wynik 1. | W programie wielowątkowym destroy dopiero po joinach.
void destroy_matrix(Matrix *m)
{
    for (int i = 0; i < m->rows; ++i)
        for (int j = 0; j < m->cols; ++j)
            CHECK(pthread_mutex_destroy(&at(m,i,j)->mu));
    free(m->cells);
}

int main(void)
{
    Matrix m;
    init_matrix(&m, 3, 4);
    vote(&m, 1, 2);
    printf("%d\n", row_sum(&m, 1));
    destroy_matrix(&m);
    return 0;
}
