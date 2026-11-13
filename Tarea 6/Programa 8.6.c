#include <stdio.h>
#include <string.h>

struct empleado {
    int noemp;
    char nombre[30];
    float sueldo;
    int dep;
};

void Lectura(struct empleado *, int);
void Modifica(struct empleado *, int);

void main(void)
{
    struct empleado EMP[20];
    int TAM;
    do
    {
        printf("Ingrese el número de empleados (máx. 20): ");
        scanf("%d", &TAM);
    }
    while (TAM > 20 || TAM < 1);

    Lectura(EMP, TAM);
    Modifica(EMP, TAM);
}

void Lectura(struct empleado A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nIngrese el número de empleado: ");
        scanf("%d", &A[I].noemp);
        fflush(stdin);
        printf("Ingrese el nombre: ");
        gets(A[I].nombre);
        printf("Ingrese el sueldo: ");
        scanf("%f", &A[I].sueldo);
        printf("Ingrese el departamento: ");
        scanf("%d", &A[I].dep);
    }
}

void Modifica(struct empleado A[], int T)
{
    int I;
    printf("\nSueldos modificados:\n");
    for (I = 0; I < T; I++)
    {
        if (A[I].dep == 1)
            A[I].sueldo *= 1.10;
        else if (A[I].dep == 2)
            A[I].sueldo *= 1.12;

        printf("\nEmpleado %d: %s, Nuevo Sueldo: $%.2f", A[I].noemp, A[I].nombre, A[I].sueldo);
    }
}
