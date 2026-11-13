struct alumno {
    int matricula;
    char nombre[30];
    char carrera[20];
    float promedio;
    char direccion[30];
};

void Lectura(struct alumno *);

void main(void)
{
    struct alumno a0 = {120, "María", "Contabilidad", 8.5, "San José"};
    struct alumno a1, a2;

    Lectura(&a1);
    Lectura(&a2);

    printf("\nDatos del alumno 1:\n");
    printf("Matrícula: %d\n", a1.matricula);
    printf("Nombre: %s\n", a1.nombre);
    printf("Carrera: %s\n", a1.carrera);
    printf("Promedio: %.2f\n", a1.promedio);
    printf("Dirección: %s\n", a1.direccion);
}

void Lectura(struct alumno *a)
{
    printf("\nIngrese la matrícula: ");
    scanf("%d", &(*a).matricula);
    fflush(stdin);
    printf("Ingrese el nombre: ");
    gets(a->nombre);
    printf("Ingrese la carrera: ");
    gets(a->carrera);
    printf("Ingrese el promedio: ");
    scanf("%f", &a->promedio);
    fflush(stdin);
    printf("Ingrese la dirección: ");
    gets(a->direccion);
}
