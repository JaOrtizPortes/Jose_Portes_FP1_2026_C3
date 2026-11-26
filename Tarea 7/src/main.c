#include <windows.h>
#include <string.h>

#include "modelo.h"
#include "almacenamiento.h"
#include "interfaz.h"

App APP;

void app_init(void)
{
    memset(&APP, 0, sizeof APP);
    APP.nextClienteId = 1;
    APP.nextPrestamoId = 1;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    app_init();
    datos_cargar();
    return ejecutar_interfaz();
}
