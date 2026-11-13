#include <stdio.h>
#include <string.h>

struct paciente {
    char nombre[30];
    int edad;
    char sexo;
    char condicion[25];
};

void Lectura(struct paciente *, int);
void F1(struct paciente *, int);

void main(void)
{
    struct paciente PAC[100];
    int TAM;
    do
    {
        printf("Ingrese el número de pacientes: ");
        scanf("%d", &TAM);
    }
    while (TAM > 100 || TAM < 1);

    Lectura(PAC, TAM);
    F1(PAC, TAM);
}

void Lectura(struct paciente A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nPaciente %d", I + 1);
        fflush(stdin);
        printf("\nNombre: ");
        gets(A[I].nombre);
        printf("Edad: ");
        scanf("%d", &A[I].edad);
        fflush(stdin);
        printf("Sexo (M/F): ");
        scanf("%c", &A[I].sexo);
        fflush(stdin);
        printf("Condición médica: ");
        gets(A[I].condicion);
    }
}

void F1(struct paciente A[], int T)
{
    int I, C = 0;
    for (I = 0; I < T; I++)
    {
        if (strcmp(A[I].condicion, "grave") == 0 || strcmp(A[I].condicion, "Grave") == 0)
            C++;
    }
    printf("\n\nNúmero total de pacientes en condición grave: %d", C);
}
