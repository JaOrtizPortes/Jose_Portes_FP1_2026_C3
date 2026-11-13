#include <stdio.h>
#include <string.h>

struct alumno {
    int matricula;
    char nombre[30];
    char carrera[20];
    float promedio;
};

void Lectura(struct alumno *, int);
float Promedio(struct alumno *, int);

void main(void)
{
    struct alumno ARRE[30];
    int TAM;
    float PRO;
    do
    {
        printf("Ingrese el tamaño del arreglo: ");
        scanf("%d", &TAM);
    }
    while (TAM > 30 || TAM < 1);

    Lectura(ARRE, TAM);
    PRO = Promedio(ARRE, TAM);
    printf("\n\nPromedio general del grupo: %.2f", PRO);
}

void Lectura(struct alumno A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nIngrese la matrícula del alumno %d: ", I + 1);
        scanf("%d", &A[I].matricula);
        fflush(stdin);
        printf("Ingrese el nombre del alumno: ");
        gets(A[I].nombre);
        printf("Ingrese la carrera: ");
        gets(A[I].carrera);
        printf("Ingrese el promedio: ");
        scanf("%f", &A[I].promedio);
    }
}

float Promedio(struct alumno A[], int T)
{
    int I;
    float SUM = 0.0;
    for (I = 0; I < T; I++)
        SUM += A[I].promedio;
    return (SUM / T);
}
