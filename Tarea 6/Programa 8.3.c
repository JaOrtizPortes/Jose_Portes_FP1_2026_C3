#include <stdio.h>
#include <string.h>

struct domicilio {
    char calle[20];
    int numero;
    char colonia[20];
    char ciudad[20];
};

struct empleado {
    int numerodeempleado;
    char nombre[30];
    float sueldo;
    struct domicilio direccion;
};

void Lectura(struct empleado *, int);

void main(void)
{
    struct empleado e1 = {101, "Carlos Pérez", 12500.50, {"Av. Central", 45, "Centro", "México"}};
    struct empleado e2;

    printf("\nIngrese el número de empleado: ");
    scanf("%d", &e2.numerodeempleado);
    fflush(stdin);
    printf("Ingrese el nombre: ");
    gets(e2.nombre);
    printf("Ingrese el sueldo: ");
    scanf("%f", &e2.sueldo);

    printf("Ingrese la calle: ");
    fflush(stdin);
    gets(e2.direccion.calle);
    printf("Ingrese el número: ");
    scanf("%d", &e2.direccion.numero);
    fflush(stdin);
    printf("Ingrese la colonia: ");
    gets(e2.direccion.colonia);
    printf("Ingrese la ciudad: ");
    gets(e2.direccion.ciudad);

    printf("\nDatos del empleado 1:\n");
    printf("Nombre: %s, Ciudad: %s\n", e1.nombre, e1.direccion.ciudad);

    printf("\nDatos del empleado 2:\n");
    printf("Nombre: %s, Ciudad: %s\n", e2.nombre, e2.direccion.ciudad);
}
