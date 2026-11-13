#include <stdio.h>
#include <string.h>

struct conjugue {
    char nombre[30];
    long telef;
};

struct matrimonio {
    struct conjugue esposo;
    struct conjugue esposa;
    int fechamatrimonio; // Año
    int numhijos;
};

void Lectura(struct matrimonio *, int);
void F1(struct matrimonio *, int);
void F2(struct matrimonio *, int);

void main(void)
{
    struct matrimonio MAT[50];
    int TAM;
    do
    {
        printf("Ingrese el número de registros de matrimonios: ");
        scanf("%d", &TAM);
    }
    while (TAM > 50 || TAM < 1);

    Lectura(MAT, TAM);
    F1(MAT, TAM);
    F2(MAT, TAM);
}

void Lectura(struct matrimonio A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nMatrimonio %d", I + 1);
        fflush(stdin);
        printf("\nNombre del esposo: ");
        gets(A[I].esposo.nombre);
        printf("Teléfono del esposo: ");
        scanf("%ld", &A[I].esposo.telef);
        fflush(stdin);
        printf("Nombre de la esposa: ");
        gets(A[I].esposa.nombre);
        printf("Teléfono de la esposa: ");
        scanf("%ld", &A[I].esposa.telef);
        printf("Año de matrimonio: ");
        scanf("%d", &A[I].fechamatrimonio);
        printf("Número de hijos: ");
        scanf("%d", &A[I].numhijos);
    }
}

void F1(struct matrimonio A[], int T)
{
    int I;
    printf("\nMatrimonios con más de 3 hijos:");
    for (I = 0; I < T; I++)
    {
        if (A[I].numhijos > 3)
        {
            printf("\nEsposo: %s, Esposa: %s, Hijos: %d",
                   A[I].esposo.nombre, A[I].esposa.nombre, A[I].numhijos);
        }
    }
}

void F2(struct matrimonio A[], int T)
{
    int I, anio;
    printf("\n\nIngrese el año de matrimonio límite a buscar: ");
    scanf("%d", &anio);

    printf("\nMatrimonios realizados antes o en el año %d:", anio);
    for (I = 0; I < T; I++)
    {
        if (A[I].fechamatrimonio <= anio)
        {
            printf("\nEsposo: %s, Esposa: %s, Año: %d",
                   A[I].esposo.nombre, A[I].esposa.nombre, A[I].fechamatrimonio);
        }
    }
}
