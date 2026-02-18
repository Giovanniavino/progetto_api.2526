#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

#define LIMIT_VICINI 6
#define LIMIT_ROTTE 5
#define MAPPA 250
#define INPUT_LEN 100
#define HEAP 300
#define INFINITO INT_MAX
#define POOL_SIZE 10000

// Strutture

struct Perc
{
    int X;
    int Y;

    int Xd;
    int Yd;

    int Costo;

    struct Perc *Succ;
};

struct Rotta
{
    int X;
    int Y;

    int Costo_Aereo;
};

struct Esagono
{
    int Costo_Terra;
    int Numero_Rotte;

    struct Rotta Rotte[LIMIT_ROTTE];
};

struct Heap_Elem
{
    int X;
    int Y;

    int Costo;
};

struct Griglia
{
    int Y;
    int X;

    struct Esagono **Esagoni;
};

struct Heap
{
    int Capacita;
    int Dimensione;

    struct Heap_Elem **Nodi;
};

struct Perc **Hashmap = {NULL};
struct Griglia *Griglia = NULL;
struct Heap_Elem Pool[POOL_SIZE];

// Dichiarazioni

int Cambiata = 0;

int **Distanze = NULL;

char Comando[INPUT_LEN] = {0};

int Pool_Index = 0;

struct Esagono **Alloca_Matrice(int, int);
void Dealloca_Matrice();
int Travel_Cost(struct Griglia *, int, int, int, int);
struct Heap *Alloca_Heap(int);
void Scambia_Nodi(struct Heap_Elem **, struct Heap_Elem **);
int Change_Base_Cost(struct Griglia *, int, int, int, int);
int Toggle_Air_Route(struct Griglia *, int, int, int, int);
void Inserisci_Heap(struct Heap *, struct Heap_Elem *);
int Coordinate_Valide(int, int);
void Dealloca_HashM();
struct Heap_Elem *Estrai_Minimo(struct Heap *);
void Trova_Vicini(int, int, int[6][2]);
int Min(int, int);
void AssialeAOffset(int, int, int *, int *);
void OffsetAAssiale(int, int, int *, int *);
int Hash_Fun(int, int, int, int);
void Inserisci_Hashmap(struct Perc **, int, int, int, int, int);
void Svuota_HashM();
void Dealloca_Heap(struct Heap *);
int DistEsagoni(int, int, int, int);
int Padre(int);
void Heapify_Down(struct Heap *, int);
int Max(int, int);
int Dijkstra(struct Griglia *, int, int, int, int);
void Dealloca_Distanze(struct Griglia *, int **);

int main()
{
    int Inizializzata = 0;
    int X, Y;
    int V, Raggio;
    int X1, Y1, X2, Y2;

    do
    {
        if (scanf("%s", Comando) != EOF)
        {
            if (strcmp(Comando, "init") == 0)
            {
                if (fscanf(stdin, "%d %d", &X, &Y) != 2)
                {
                    perror("Errore\n");
                }

                if (Distanze != NULL)
                {
                    Dealloca_Distanze(Griglia, Distanze);
                    Distanze = NULL;
                }

                if (Inizializzata != 0)
                {
                    Cambiata = 0;
                    Dealloca_Matrice();
                    free(Griglia);
                    if (Hashmap != NULL)
                        Svuota_HashM();
                }

                Inizializzata = 1;
                Griglia = (struct Griglia *)calloc(sizeof(struct Griglia), 1);
                Griglia->Y = Y;
                Griglia->X = X;
                Griglia->Esagoni = Alloca_Matrice(Y, X);

                fprintf(stdout, "OK\n");
            }
            else if (strcmp(Comando, "change_cost") == 0)
            {
                if (fscanf(stdin, "%d %d %d %d", &X, &Y, &V, &Raggio) != 4)
                {
                    perror("Errore\n");
                }
                Cambiata = 1;
                if (Change_Base_Cost(Griglia, X, Y, V, Raggio) == 1)
                {
                    fprintf(stdout, "OK\n");
                }
                else
                {
                    fprintf(stdout, "KO\n");
                }
            }
            else if (strcmp(Comando, "toggle_air_route") == 0)
            {
                if (fscanf(stdin, "%d %d %d %d", &X1, &Y1, &X2, &Y2) != 4)
                {
                    perror("Errore\n");
                }
                Cambiata = 1;
                if (Toggle_Air_Route(Griglia, X1, Y1, X2, Y2) == 1)
                {
                    fprintf(stdout, "OK\n");
                }
                else
                {
                    fprintf(stdout, "KO\n");
                }
            }
            else if (strcmp(Comando, "travel_cost") == 0)
            {
                if (fscanf(stdin, "%d %d %d %d", &X1, &Y1, &X2, &Y2) != 4)
                {
                    perror("Errore\n");
                }

                fprintf(stdout, "%d\n", Travel_Cost(Griglia, X1, Y1, X2, Y2));
            }
        }
        else
        {
            break;
        }
    } while (1 == 1);

    Dealloca_Distanze(Griglia, Distanze);

    Dealloca_Matrice();
    Dealloca_HashM();

    free(Griglia);

    return 0;
}

// Definizioni

int Padre(int Figlio)
{
    return (Figlio - 1) / 2;
}

void Heapify_Down(struct Heap *Heap, int Indice)
{
    int Minimo = Indice;
    int Sinistro = 2 * Indice + 1;
    int Destro = 2 * Indice + 2;

    if (Destro < Heap->Dimensione && Heap->Nodi[Destro]->Costo < Heap->Nodi[Minimo]->Costo)
    {
        Minimo = Destro;
    }
    if (Sinistro < Heap->Dimensione && Heap->Nodi[Sinistro]->Costo < Heap->Nodi[Minimo]->Costo)
    {
        Minimo = Sinistro;
    }

    if (Minimo != Indice)
    {
        Scambia_Nodi(Heap->Nodi + Indice, Heap->Nodi + Minimo);
        Heapify_Down(Heap, Minimo);
    }
}

void Dealloca_Distanze(struct Griglia *Griglia, int **Distanze)
{
    for (int i = 0; i < Griglia->Y; ++i)
    {
        free(Distanze[i]);
    }
    free(Distanze);
}

void Dealloca_HashM()
{
    if (Hashmap != NULL)
    {
        for (int i = 0; i < MAPPA; ++i)
        {
            struct Perc *Perc = Hashmap[i];
            while (Perc)
            {
                struct Perc *Temp = Perc;
                Perc = Perc->Succ;
                free(Temp);
            }
        }
        free(Hashmap);
    }
}

void Inserisci_Heap(struct Heap *Heap, struct Heap_Elem *Nuovo_Nodo)
{
    if (Heap->Dimensione == Heap->Capacita)
    {
        Heap->Capacita = Heap->Capacita * 1.25;
        Heap->Nodi = (struct Heap_Elem **)realloc(Heap->Nodi, sizeof(struct Heap_Elem *) * Heap->Capacita);
    }

    Heap->Dimensione++;
    int Indice = Heap->Dimensione - 1;
    Heap->Nodi[Indice] = Nuovo_Nodo;

    while (Indice != 0 && Heap->Nodi[Padre(Indice)]->Costo > Heap->Nodi[Indice]->Costo)
    {
        Scambia_Nodi(Heap->Nodi + Indice, Heap->Nodi + Padre(Indice));
        Indice = Padre(Indice);
    }
}

void AssialeAOffset(int Q_Assiale, int R_Assiale, int *Offset_X, int *Offset_Y)
{
    int Pari = R_Assiale & 1;
    *Offset_X = Q_Assiale + (R_Assiale - (Pari)) / 2;
    *Offset_Y = R_Assiale;
}

void OffsetAAssiale(int Offset_X, int Offset_Y, int *Q_Assiale, int *R_Assiale)
{
    int Parity = Offset_Y & 1;
    *Q_Assiale = Offset_X - (Offset_Y - (Parity)) / 2;
    *R_Assiale = Offset_Y;
}

struct Heap_Elem *Estrai_Minimo(struct Heap *Heap)
{
    if (Heap == NULL || Heap->Dimensione <= 0)
        return NULL;

    struct Heap_Elem *Minimo = Heap->Nodi[0];

    Heap->Nodi[0] = Heap->Nodi[--Heap->Dimensione];

    Heapify_Down(Heap, 0);

    return Minimo;
}

struct Heap *Alloca_Heap(int Capacita)
{
    struct Heap *Heap = (struct Heap *)malloc(sizeof(struct Heap));
    Heap->Dimensione = 0;
    Heap->Capacita = Capacita;
    Heap->Nodi = (struct Heap_Elem **)calloc(Capacita, sizeof(struct Heap_Elem *));

    return Heap;
}

void Scambia_Nodi(struct Heap_Elem **Nodo1, struct Heap_Elem **Nodo2)
{
    struct Heap_Elem *Temp = *Nodo1;
    *Nodo1 = *Nodo2;
    *Nodo2 = Temp;
}

void Dealloca_Heap(struct Heap *Heap)
{

    free(Heap->Nodi);
    free(Heap);
}

int Max(int Val1, int Val2)
{
    if (Val1 > Val2)
    {
        return Val1;
    }
    else
    {
        return Val2;
    }
}

int Min(int Val1, int Val2)
{
    if (Val1 < Val2)
    {
        return Val1;
    }
    else
    {
        return Val2;
    }
}

int DistEsagoni(int X1, int Y1, int X2, int Y2)
{
    int Q1, R1, Q2, R2;
    OffsetAAssiale(X1, Y1, &Q1, &R1);
    OffsetAAssiale(X2, Y2, &Q2, &R2);

    int VarQ = Q1 - Q2;
    int VarR = R1 - R2;

    return (abs(VarQ) + abs(VarQ + VarR) + abs(VarR)) / 2;
}

int Coordinate_Valide(int X, int Y)
{
    if (X >= 0 && Y >= 0 && X < Griglia->X && Y < Griglia->Y)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

struct Esagono **Alloca_Matrice(int Y, int X)
{
    struct Esagono **Esagoni = (struct Esagono **)calloc(Y, sizeof(struct Esagono *));
    for (int i = 0; i < Y; ++i)
    {
        Esagoni[i] = (struct Esagono *)calloc(sizeof(struct Esagono), X);
        for (int j = 0; j < X; ++j)
        {
            Esagoni[i][j].Numero_Rotte = 0;
            Esagoni[i][j].Costo_Terra = 1;
        }
    }
    return Esagoni;
}

void Svuota_HashM()
{
    for (int i = 0; i < MAPPA; ++i)
    {
        struct Perc *Ptr = Hashmap[i];
        while (Ptr)
        {
            struct Perc *Temp = Ptr;
            Ptr = Ptr->Succ;
            free(Temp);
        }
        Hashmap[i] = NULL;
    }
}

int Change_Base_Cost(struct Griglia *Griglia, int X, int Y, int V, int Raggio)
{
    if (Coordinate_Valide(X, Y) == 0 || Raggio <= 0 || V > 10 || V < -10)
    {
        return 0;
    }

    if (Hashmap != NULL)
        Svuota_HashM();

    int Centro_Q, Centro_R;
    OffsetAAssiale(X, Y, &Centro_Q, &Centro_R);

    for (int i = -Raggio; i <= Raggio; ++i)
    {
        for (int j = -Raggio; j <= Raggio; ++j)
        {
            int k = -i - j;
            int Distanza = (abs(j) + abs(i) + abs(k)) / 2;
            if (Distanza >= Raggio)
                continue;

            int R = Centro_R + i;
            int Q = Centro_Q + j;
            int Offset_X, Offset_Y;
            AssialeAOffset(Q, R, &Offset_X, &Offset_Y);

            if (Coordinate_Valide(Offset_X, Offset_Y) == 0)
                continue;

            double Incremento = floor(((float)(Raggio - Distanza) / Raggio) * V);

            if (Raggio - Distanza < 0)
                Incremento = 0;

            int Costo = Griglia->Esagoni[Offset_Y][Offset_X].Costo_Terra + Incremento;
            if (Costo < 0)
            {
                Griglia->Esagoni[Offset_Y][Offset_X].Costo_Terra = 0;
            }
            else if (Costo > 100)
            {
                Griglia->Esagoni[Offset_Y][Offset_X].Costo_Terra = 100;
            }
            else
            {
                Griglia->Esagoni[Offset_Y][Offset_X].Costo_Terra = Costo;
            }

            int Conto_Rotte = Griglia->Esagoni[Offset_Y][Offset_X].Numero_Rotte;
            struct Rotta *Rotte = Griglia->Esagoni[Offset_Y][Offset_X].Rotte;
            for (int i = 0; i < Conto_Rotte; ++i)
            {
                int Costo = Rotte[i].Costo_Aereo + Incremento;
                if (Costo < 0)
                {
                    Rotte[i].Costo_Aereo = 0;
                }
                else if (Costo > 100)
                {
                    Rotte[i].Costo_Aereo = 100;
                }
                else
                {
                    Rotte[i].Costo_Aereo = Costo;
                }
            }
        }
    }
    return 1;
}

void Trova_Vicini(int X, int Y, int Esagoni_Vicini[6][2])
{
    if (Y & 1)
    {
        Esagoni_Vicini[0][0] = X;
        Esagoni_Vicini[0][1] = Y + 1;
        Esagoni_Vicini[1][0] = X + 1;
        Esagoni_Vicini[1][1] = Y + 1;
        Esagoni_Vicini[2][0] = X + 1;
        Esagoni_Vicini[2][1] = Y;
        Esagoni_Vicini[3][0] = X - 1;
        Esagoni_Vicini[3][1] = Y;
        Esagoni_Vicini[4][0] = X;
        Esagoni_Vicini[4][1] = Y - 1;
        Esagoni_Vicini[5][0] = X + 1;
        Esagoni_Vicini[5][1] = Y - 1;
    }
    else
    {
        Esagoni_Vicini[0][0] = X;
        Esagoni_Vicini[0][1] = Y + 1;
        Esagoni_Vicini[1][0] = X - 1;
        Esagoni_Vicini[1][1] = Y + 1;
        Esagoni_Vicini[2][0] = X + 1;
        Esagoni_Vicini[2][1] = Y;
        Esagoni_Vicini[3][0] = X - 1;
        Esagoni_Vicini[3][1] = Y;
        Esagoni_Vicini[4][0] = X;
        Esagoni_Vicini[4][1] = Y - 1;
        Esagoni_Vicini[5][0] = X - 1;
        Esagoni_Vicini[5][1] = Y - 1;
    }
}

void Dealloca_Matrice()
{
    for (int i = 0; i < Griglia->Y; ++i)
    {
        free(Griglia->Esagoni[i]);
    }
    free(Griglia->Esagoni);
}

int Hash_Fun(int X1, int Y1, int X2, int Y2)
{
    return (X2 + Y1 * 13 + X1 + Y2 * 17) % MAPPA;
}

void Inserisci_Hashmap(struct Perc **Hashmap, int X1, int Y1, int X2, int Y2, int Costo)
{
    int Bucket = Hash_Fun(X1, Y1, X2, Y2);

    struct Perc *Perc = (struct Perc *)malloc(sizeof(struct Perc));
    Perc->X = X1;
    Perc->Y = Y1;

    Perc->Xd = X2;
    Perc->Yd = Y2;

    Perc->Costo = Costo;
    Perc->Succ = NULL;

    if (Hashmap[Bucket] != NULL)
    {
        Perc->Succ = Hashmap[Bucket];
    }

    Hashmap[Bucket] = Perc;
}

int Toggle_Air_Route(struct Griglia *Griglia, int X1, int Y1, int X2, int Y2)
{
    if (!Coordinate_Valide(X1, Y1) || !Coordinate_Valide(X2, Y2))
    {
        return 0;
    }

    struct Esagono *Esagono = &Griglia->Esagoni[Y1][X1];

    int Costo = Esagono->Costo_Terra;
    struct Rotta *Rotte = Esagono->Rotte;

    for (int i = 0; i < Esagono->Numero_Rotte; ++i)
    {
        Costo += Rotte[i].Costo_Aereo;
        if (Rotte[i].X == X2 && Rotte[i].Y == Y2)
        {

            Esagono->Numero_Rotte--;
            for (int j = i; j < Esagono->Numero_Rotte - 1; ++j)
            {
                Rotte[j] = Rotte[j + 1];
            }
            if (Hashmap != NULL)
                Svuota_HashM();
            return 1;
        }
    }

    if (Esagono->Numero_Rotte >= LIMIT_ROTTE)
    {
        return 0;
    }

    int Nuovo_Costo = Costo / (Esagono->Numero_Rotte + 1);
    if (Nuovo_Costo > 100)
        Nuovo_Costo = 100;
    else if (Nuovo_Costo < 0)
        Nuovo_Costo = 0;

    Rotte[Esagono->Numero_Rotte].X = X2;
    Rotte[Esagono->Numero_Rotte].Y = Y2;
    Rotte[Esagono->Numero_Rotte].Costo_Aereo = Nuovo_Costo;
    Esagono->Numero_Rotte++;

    if (Hashmap != NULL)
        Svuota_HashM();
    return 1;
}

int Travel_Cost(struct Griglia *Griglia, int X1, int Y1, int X2, int Y2)
{
    if (!Griglia)
        return -1;

    if (X1 == X2 && Y1 == Y2)
    {
        return 0;
    }

    if (!Coordinate_Valide(X1, Y1) || !Coordinate_Valide(X2, Y2))
    {
        return -1;
    }

    if (!Cambiata)
    {
        if (Hashmap == NULL)
        {
            Hashmap = (struct Perc **)calloc(sizeof(struct Perc *), MAPPA);
        }

        int Distanza = DistEsagoni(X1, Y1, X2, Y2);
        return Distanza;
    }

    if (Hashmap)
    {
        int Bucket = Hash_Fun(X1, Y1, X2, Y2);
        struct Perc *Perc = Hashmap[Bucket];
        while (Perc)
        {
            if (Perc->X == X1 && Perc->Y == Y1 &&
                Perc->Xd == X2 && Perc->Yd == Y2)
            {
                return Perc->Costo;
            }
            Perc = Perc->Succ;
        }
    }

    return Dijkstra(Griglia, X1, Y1, X2, Y2);
}

int Dijkstra(struct Griglia *Griglia, int X1, int Y1, int X2, int Y2)
{
    Pool_Index = 0;

    if (!Distanze)
    {
        Distanze = (int **)malloc(Griglia->Y *sizeof(int *));
        for (int i = 0; i < Griglia->Y; ++i)
        {
            Distanze[i] = (int *)malloc(Griglia->X *sizeof(int));
            for (int j = 0; j < Griglia->X; ++j)
            {
                Distanze[i][j] = INFINITO;
            }
        }
    }
    else
    {
        for (int i = 0; i < Griglia->Y; ++i)
        {
            for (int j = 0; j < Griglia->X; ++j)
            {
                Distanze[i][j] = INFINITO;
            }
        }
    }

    struct Heap *Heap = Alloca_Heap(HEAP);
    struct Heap_Elem *Nodo_Partenza = &Pool[Pool_Index++];
    if (Pool_Index >= POOL_SIZE) Pool_Index = 0;
    Nodo_Partenza->Costo = 0;
    Nodo_Partenza->X = X1;
    Nodo_Partenza->Y = Y1;
    Distanze[Y1][X1] = 0;

    Inserisci_Heap(Heap, Nodo_Partenza);

    while (Heap->Dimensione > 0)
    {
        struct Heap_Elem *Nodo = Estrai_Minimo(Heap);

        if (Nodo->Costo > Distanze[Nodo->Y][Nodo->X])
        {
            //free(Nodo);
            continue;
        }

        if (Nodo->X == X2 && Nodo->Y == Y2)
        {
            int Costo = Nodo->Costo;
           // free(Nodo);

            if (Hashmap == NULL)
            {
                Hashmap = (struct Perc **)calloc(sizeof(struct Perc *), MAPPA);
                for (int i = 0; i < MAPPA; ++i)
                {
                    Hashmap[i] = NULL;
                }
            }

            Inserisci_Hashmap(Hashmap, X1, Y1, X2, Y2, Costo);

            return Costo;
        }

        struct Esagono *Esagono = &Griglia->Esagoni[Nodo->Y][Nodo->X];

        for (int i = 0; i < Esagono->Numero_Rotte; ++i)
        {
            struct Rotta *Rotta = &Esagono->Rotte[i];
            if (Rotta->Costo_Aereo > 0)
            {
                int Nuovo_Costo = Nodo->Costo + Rotta->Costo_Aereo;
                if (Nuovo_Costo < Distanze[Rotta->Y][Rotta->X])
                {
                    Distanze[Rotta->Y][Rotta->X] = Nuovo_Costo;

                    struct Heap_Elem *Nuovo_Nodo = &Pool[Pool_Index++];
                    if (Pool_Index >= POOL_SIZE) Pool_Index = 0;
                    Nuovo_Nodo->X = Rotta->X;
                    Nuovo_Nodo->Y = Rotta->Y;

                    Nuovo_Nodo->Costo = Nuovo_Costo;
                    Inserisci_Heap(Heap, Nuovo_Nodo);
                }
            }
        }

        int Esagoni_Vicini[LIMIT_VICINI][2] = {0};

        if (Esagono->Costo_Terra > 0)
        {
            Trova_Vicini(Nodo->X, Nodo->Y, Esagoni_Vicini); 
            int Costo_Base = Nodo->Costo + Esagono->Costo_Terra;

            for (int i = 0; i < LIMIT_VICINI; ++i)
            {
                if (Coordinate_Valide(Esagoni_Vicini[i][0], Esagoni_Vicini[i][1]))
                {

                    if (Costo_Base < Distanze[Esagoni_Vicini[i][1]][Esagoni_Vicini[i][0]])
                    {
                        Distanze[Esagoni_Vicini[i][1]][Esagoni_Vicini[i][0]] = Costo_Base;

                        struct Heap_Elem *Nuovo_Nodo = &Pool[Pool_Index++];
                        if (Pool_Index >= POOL_SIZE) Pool_Index = 0;
                        Nuovo_Nodo->X = Esagoni_Vicini[i][0];
                        Nuovo_Nodo->Y = Esagoni_Vicini[i][1];

                        Nuovo_Nodo->Costo = Costo_Base;

                        Inserisci_Heap(Heap, Nuovo_Nodo);
                    }
                }
            }
        }

        //free(Nodo);
    }

    int Costo = Distanze[Y2][X2];
    Dealloca_Heap(Heap);

    if (Costo == INFINITO)
    {
        return -1;
    }
    else
    {
        return Costo;
    }
}