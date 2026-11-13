#include <stdio.h>
#include <string.h>

struct alumno {
    int matricula;
    char nombre[30];
    char carrera[20];
    float promedio;
    char direccion[30];
};

void main(void)
{
    struct alumno a1 = {120, "María", "Contabilidad", 8.5, "San José"};
    struct alumno a2, a3;

    printf("\nIngrese la matrícula del alumno 2: ");
    scanf("%d", &a2.matricula);
    fflush(stdin);
    printf("Ingrese el nombre del alumno 2: ");
    gets(a2.nombre);
    printf("Ingrese la carrera del alumno 2: ");
    gets(a2.carrera);
    printf("Ingrese el promedio del alumno 2: ");
    scanf("%f", &a2.promedio);
    fflush(stdin);
    printf("Ingrese la dirección del alumno 2: ");
    gets(a2.direccion);

    printf("\nDatos del alumno 1:\n");
    printf("Matrícula: %d\n", a1.matricula);
    printf("Nombre: %s\n", a1.nombre);
    printf("Carrera: %s\n", a1.carrera);
    printf("Promedio: %.2f\n", a1.promedio);
    printf("Dirección: %s\n", a1.direccion);

    printf("\nDatos del alumno 2:\n");
    printf("Matrícula: %d\n", a2.matricula);
    printf("Nombre: %s\n", a2.nombre);
    printf("Carrera: %s\n", a2.carrera);
    printf("Promedio: %.2f\n", a2.promedio);
    printf("Dirección: %s\n", a2.direccion);
}
