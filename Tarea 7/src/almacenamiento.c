#include "almacenamiento.h"
#include "modelo.h"
#include "prestamo.h"
#include "util.h"
#include "cJSON.h"

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char ruta[MAX_PATH];
static int ruta_lista = 0;

static const char *obtener_ruta(void)
{
    if (ruta_lista) return ruta;

    {
        char exe[MAX_PATH - 16];
        char carpeta[MAX_PATH - 11];
        DWORD n = GetModuleFileNameA(NULL, exe, sizeof exe);

        if (n == 0 || n >= sizeof exe) {
            snprintf(carpeta, sizeof carpeta, "datos");
        } else {
            char *p = strrchr(exe, '\\');
            if (p) *(p + 1) = '\0';
            else exe[0] = '\0';
            snprintf(carpeta, sizeof carpeta, "%sdatos", exe);
        }

        CreateDirectoryA(carpeta, NULL); /* no hace nada si ya existe */
        snprintf(ruta, sizeof ruta, "%s\\datos.json", carpeta);
    }
    ruta_lista = 1;
    return ruta;
}

static char *leer_archivo(const char *ruta)
{
    FILE *f;
    long tam;
    char *buffer;

    f = fopen(ruta, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    tam = ftell(f);
    if (tam < 0) { fclose(f); return NULL; }
    rewind(f);
    buffer = (char *)malloc((size_t)tam + 1);
    if (!buffer) { fclose(f); return NULL; }
    if (fread(buffer, 1, (size_t)tam, f) != (size_t)tam) {
        free(buffer);
        fclose(f);
        return NULL;
    }
    buffer[tam] = '\0';
    fclose(f);
    return buffer;
}

static void cargar_clientes(cJSON *raiz)
{
    cJSON *arr = cJSON_GetObjectItemCaseSensitive(raiz, "clientes");
    cJSON *it;

    cJSON_ArrayForEach(it, arr) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(it, "id");
        cJSON *nombre = cJSON_GetObjectItemCaseSensitive(it, "nombre");
        cJSON *ident = cJSON_GetObjectItemCaseSensitive(it, "identificacion");
        cJSON *tel = cJSON_GetObjectItemCaseSensitive(it, "telefono");
        Cliente *c;

        APP.clientes = (Cliente *)realloc(APP.clientes, sizeof(Cliente) * (size_t)(APP.numClientes + 1));
        c = &APP.clientes[APP.numClientes];
        memset(c, 0, sizeof *c);
        c->id = id ? id->valueint : 0;
        snprintf(c->nombre, sizeof c->nombre, "%s", (nombre && cJSON_IsString(nombre)) ? nombre->valuestring : "");
        snprintf(c->identificacion, sizeof c->identificacion, "%s", (ident && cJSON_IsString(ident)) ? ident->valuestring : "");
        snprintf(c->telefono, sizeof c->telefono, "%s", (tel && cJSON_IsString(tel)) ? tel->valuestring : "");
        APP.numClientes++;
        if (c->id >= APP.nextClienteId) APP.nextClienteId = c->id + 1;
    }
}

static void cargar_prestamos(cJSON *raiz)
{
    cJSON *arr = cJSON_GetObjectItemCaseSensitive(raiz, "prestamos");
    cJSON *it;

    cJSON_ArrayForEach(it, arr) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(it, "id");
        cJSON *clienteId = cJSON_GetObjectItemCaseSensitive(it, "clienteId");
        cJSON *vehiculo = cJSON_GetObjectItemCaseSensitive(it, "vehiculo");
        cJSON *valor = cJSON_GetObjectItemCaseSensitive(it, "valorVehiculo");
        cJSON *precio = cJSON_GetObjectItemCaseSensitive(it, "precio");
        cJSON *avance = cJSON_GetObjectItemCaseSensitive(it, "avance");
        cJSON *meses = cJSON_GetObjectItemCaseSensitive(it, "meses");
        cJSON *tasa = cJSON_GetObjectItemCaseSensitive(it, "tasaAnual");
        cJSON *fecha = cJSON_GetObjectItemCaseSensitive(it, "fechaInicio");
        cJSON *plan = cJSON_GetObjectItemCaseSensitive(it, "plan");
        Prestamo *p;
        int mesesVal;
        int k;

        APP.prestamos = (Prestamo *)realloc(APP.prestamos, sizeof(Prestamo) * (size_t)(APP.numPrestamos + 1));
        p = &APP.prestamos[APP.numPrestamos];
        memset(p, 0, sizeof *p);

        p->id = id ? id->valueint : 0;
        p->clienteId = clienteId ? clienteId->valueint : 0;
        snprintf(p->vehiculo, sizeof p->vehiculo, "%s", (vehiculo && cJSON_IsString(vehiculo)) ? vehiculo->valuestring : "");
        p->valorVehiculo = valor ? valor->valuedouble : 0.0;
        p->precio = precio ? precio->valuedouble : 0.0;
        p->avance = avance ? avance->valuedouble : 0.0;
        mesesVal = meses ? meses->valueint : 0;
        p->meses = mesesVal;
        p->tasaAnual = tasa ? tasa->valuedouble : 0.0;
        snprintf(p->fechaInicio, sizeof p->fechaInicio, "%s", (fecha && cJSON_IsString(fecha)) ? fecha->valuestring : "");
        if (p->fechaInicio[0] == '\0') snprintf(p->fechaInicio, sizeof p->fechaInicio, "01/01/2000");

        /* Cargar el plan guardado si existe y coincide con el plazo; si no, recalcular. */
        if (plan && cJSON_IsArray(plan) && cJSON_GetArraySize(plan) == mesesVal && mesesVal > 0) {
            p->plan = (Pago *)malloc(sizeof(Pago) * (size_t)mesesVal);
            for (k = 0; k < mesesVal; k++) {
                cJSON *item = cJSON_GetArrayItem(plan, k);
                cJSON *mes = cJSON_GetObjectItemCaseSensitive(item, "mes");
                cJSON *f = cJSON_GetObjectItemCaseSensitive(item, "fecha");
                cJSON *cuota = cJSON_GetObjectItemCaseSensitive(item, "cuota");
                cJSON *cap = cJSON_GetObjectItemCaseSensitive(item, "capital");
                cJSON *inte = cJSON_GetObjectItemCaseSensitive(item, "interes");
                cJSON *sal = cJSON_GetObjectItemCaseSensitive(item, "saldo");
                p->plan[k].mes = mes ? mes->valueint : k + 1;
                snprintf(p->plan[k].fecha, sizeof p->plan[k].fecha, "%s", (f && cJSON_IsString(f)) ? f->valuestring : "");
                p->plan[k].cuota = cuota ? cuota->valuedouble : 0.0;
                p->plan[k].capital = cap ? cap->valuedouble : 0.0;
                p->plan[k].interes = inte ? inte->valuedouble : 0.0;
                p->plan[k].saldo = sal ? sal->valuedouble : 0.0;
            }
            p->numPagos = mesesVal;
        } else {
            int np = 0;
            p->plan = calcular_plan(p->precio, p->avance, p->meses, p->tasaAnual, p->fechaInicio, &np);
            p->numPagos = np;
        }

        APP.numPrestamos++;
        if (p->id >= APP.nextPrestamoId) APP.nextPrestamoId = p->id + 1;
    }
}

void datos_cargar(void)
{
    const char *r = obtener_ruta();
    char *texto = leer_archivo(r);
    cJSON *raiz;

    if (!texto) return; /* no hay datos aun */

    raiz = cJSON_Parse(texto);
    free(texto);
    if (!raiz) return;

    cargar_clientes(raiz);
    cargar_prestamos(raiz);

    cJSON_Delete(raiz);
}

static cJSON *cliente_a_json(const Cliente *c)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "id", c->id);
    cJSON_AddStringToObject(o, "nombre", c->nombre);
    cJSON_AddStringToObject(o, "identificacion", c->identificacion);
    cJSON_AddStringToObject(o, "telefono", c->telefono);
    return o;
}

static cJSON *plan_a_json(const Prestamo *p)
{
    cJSON *arr = cJSON_CreateArray();
    int k;
    for (k = 0; k < p->numPagos; k++) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddNumberToObject(o, "mes", p->plan[k].mes);
        cJSON_AddStringToObject(o, "fecha", p->plan[k].fecha);
        cJSON_AddNumberToObject(o, "cuota", p->plan[k].cuota);
        cJSON_AddNumberToObject(o, "capital", p->plan[k].capital);
        cJSON_AddNumberToObject(o, "interes", p->plan[k].interes);
        cJSON_AddNumberToObject(o, "saldo", p->plan[k].saldo);
        cJSON_AddItemToArray(arr, o);
    }
    return arr;
}

static cJSON *prestamo_a_json(const Prestamo *p)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "id", p->id);
    cJSON_AddNumberToObject(o, "clienteId", p->clienteId);
    cJSON_AddStringToObject(o, "vehiculo", p->vehiculo);
    cJSON_AddNumberToObject(o, "valorVehiculo", p->valorVehiculo);
    cJSON_AddNumberToObject(o, "precio", p->precio);
    cJSON_AddNumberToObject(o, "avance", p->avance);
    cJSON_AddNumberToObject(o, "meses", p->meses);
    cJSON_AddNumberToObject(o, "tasaAnual", p->tasaAnual);
    cJSON_AddStringToObject(o, "fechaInicio", p->fechaInicio);
    cJSON_AddItemToObject(o, "plan", plan_a_json(p));
    return o;
}

void datos_guardar(void)
{
    const char *r = obtener_ruta();
    cJSON *raiz = cJSON_CreateObject();
    cJSON *arrClientes = cJSON_CreateArray();
    cJSON *arrPrestamos = cJSON_CreateArray();
    char *texto;
    FILE *f;
    int i;

    for (i = 0; i < APP.numClientes; i++) {
        cJSON_AddItemToArray(arrClientes, cliente_a_json(&APP.clientes[i]));
    }
    for (i = 0; i < APP.numPrestamos; i++) {
        cJSON_AddItemToArray(arrPrestamos, prestamo_a_json(&APP.prestamos[i]));
    }

    cJSON_AddItemToObject(raiz, "clientes", arrClientes);
    cJSON_AddItemToObject(raiz, "prestamos", arrPrestamos);

    texto = cJSON_Print(raiz);
    cJSON_Delete(raiz);
    if (!texto) return;

    f = fopen(r, "wb");
    if (f) {
        fwrite(texto, 1, strlen(texto), f);
        fclose(f);
    }
    cJSON_free(texto);
}
