#include <stdio.h>
#include <string.h>

structubi {
    char zona[20];
    char calle[20];
    char ciudad[20];
};

structbienesraices {
    int clave;
    char tipo[20];
    struct ubi ubicacion;
    float costo;
    char descripcion[50];
};

void Lectura(struct bienesraices *, int);
void F1(struct bienesraices *, int);
void F2(struct bienesraices *, int);

void main(void)
{
    struct bienesraices VTA[100];
    int TAM;
    do
    {
        printf("Ingrese el número de propiedades: ");
        scanf("%d", &TAM);
    }
    while (TAM > 100 || TAM < 1);

    Lectura(VTA, TAM);
    F1(VTA, TAM);
    F2(VTA, TAM);
}

void Lectura(struct bienesraices A[], int T)
{
    int I;
    for (I = 0; I < T; I++)
    {
        printf("\nPropiedad %d", I + 1);
        printf("\nClave: ");
        scanf("%d", &A[I].clave);
        fflush(stdin);
        printf("Tipo (casa/departamento): ");
        gets(A[I].tipo);
        printf("Zona: ");
        gets(A[I].ubicacion.zona);
        printf("Calle: ");
        gets(A[I].ubicacion.calle);
        printf("Ciudad: ");
        gets(A[I].ubicacion.ciudad);
        printf("Costo: ");
        scanf("%f", &A[I].costo);
        fflush(stdin);
        printf("Descripción: ");
        gets(A[I].descripcion);
    }
}

void F1(struct bienesraices A[], int T)
{
    int I;
    float min, max;
    printf("\nIngrese el costo mínimo: ");
    scanf("%f", &min);
    printf("Ingrese el costo máximo: ");
    scanf("%f", &max);

    printf("\nPropiedades en la zona centro con costo entre %.2f y %.2f:", min, max);
    for (I = 0; I < T; I++)
    {
        if ((strcmp(A[I].ubicacion.zona, "centro") == 0 || strcmp(A[I].ubicacion.zona, "Centro") == 0) &&
            (A[I].costo >= min && A[I].costo <= max))
        {
            printf("\nClave: %d, Costo: %.2f, Descripción: %s", A[I].clave, A[I].costo, A[I].descripcion);
        }
    }
}

void F2(struct bienesraices A[], int T)
{
    int I;
    float pres;
    char zona[20];
    printf("\n\nIngrese la zona de interés: ");
    fflush(stdin);
    gets(zona);
    printf("Ingrese el presupuesto máximo: ");
    scanf("%f", &pres);

    printf("\nPropiedades disponibles para renta en %s con presupuesto <= %.2f:", zona, pres);
    for (I = 0; I < T; I++)
    {
        if ((strcmp(A[I].tipo, "renta") == 0 || strcmp(A[I].tipo, "Renta") == 0) &&
            (strcmp(A[I].ubicacion.zona, zona) == 0) &&
            (A[I].costo <= pres))
        {
            printf("\nClave: %d, Costo: %.2f, Descripción: %s", A[I].clave, A[I].costo, A[I].descripcion);
        }
    }
}
