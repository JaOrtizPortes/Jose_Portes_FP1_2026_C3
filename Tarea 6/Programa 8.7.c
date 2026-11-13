#include <stdio.h>
#include <string.h>

struct corredor {
    int num;
    char nombre[30];
    char pais[20];
    float tiempo;
};

void Lectura(struct corredor *, int);
void Resultados(struct corredor *, int);

void main(void)
{
    struct corredor COR[50];
    int TAM;
    do
    {
        printf("Ingrese el número de corredores: ");
        scanf("%d", &TAM);
    }
    while (TAM > 50 || TAM < 1);

    Lectura(COR, TAM);
    Resultados(COR, TAM);
}

void Lectura(struct corredor A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nIngrese el número del corredor %d: ", I + 1);
        scanf("%d", &A[I].num);
        fflush(stdin);
        printf("Ingrese el nombre: ");
        gets(A[I].nombre);
        printf("Ingrese el país: ");
        gets(A[I].pais);
        printf("Ingrese el tiempo en minutos: ");
        scanf("%f", &A[I].tiempo);
    }
}

void Resultados(struct corredor A[], int T)
{
    int I, MEJOR = 0;
    for (I = 1; I < T; I++)
    {
        if (A[I].tiempo < A[MEJOR].tiempo)
            MEJOR = I;
    }
    printf("\n\nEl corredor ganador es: %s", A[MEJOR].nombre);
    printf("\nPaís: %s", A[MEJOR].pais);
    printf("\nTiempo: %.2f min", A[MEJOR].tiempo);
}
