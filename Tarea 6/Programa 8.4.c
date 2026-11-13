#include <stdio.h>

struct alumno {
    int matricula;
    char nombre[30];
    char carrera[20];
    float promedio;
    char direccion[30];
};

void Lectura(struct alumno *, int);
void Imprime(struct alumno *, int);

void main(void)
{
    struct alumno ARRE[50];
    int TAM;
    do
    {
        printf("Ingrese el tamaño del arreglo (máx. 50): ");
        scanf("%d", &TAM);
    }
    while (TAM > 50 || TAM < 1);

    Lectura(ARRE, TAM);
    Imprime(ARRE, TAM);
}

void Lectura(struct alumno A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nDatos del alumno %d", I + 1);
        printf("\nIngrese la matrícula: ");
        scanf("%d", &A[I].matricula);
        fflush(stdin);
        printf("Ingrese el nombre: ");
        gets(A[I].nombre);
        printf("Ingrese la carrera: ");
        gets(A[I].carrera);
        printf("Ingrese el promedio: ");
        scanf("%f", &A[I].promedio);
        fflush(stdin);
        printf("Ingrese la dirección: ");
        gets(A[I].direccion);
    }
}

void Imprime(struct alumno A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\n\nAlumno %d", I + 1);
        printf("\nMatrícula: %d", A[I].matricula);
        printf("\nNombre: %s", A[I].nombre);
        printf("\nCarrera: %s", A[I].carrera);
        printf("\nPromedio: %.2f", A[I].promedio);
        printf("\nDirección: %s", A[I].direccion);
    }
}
