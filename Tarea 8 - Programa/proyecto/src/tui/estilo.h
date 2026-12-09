#ifndef TUI_ESTILO_H
#define TUI_ESTILO_H

typedef enum {
    COL_FONDO = 0,
    COL_PANEL,
    COL_BORDE,
    COL_TEXTO,
    COL_TENUE,
    COL_ACENTO,
    COL_ACENTO_TXT,
    COL_BTN,
    COL_SEL,
    COL_OK,
    COL_AVISO,
    COL_PELIGRO,
    COL_BLANCO,
    COL_N
} Color;

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} RGB;

const RGB *estilo_rgb(Color c);
int  estilo_ascii(void);
int  estilo_color(void);
int  estilo_redondo(void);   /* 1 en GUI Windows: GDI dibuja esquinas redondas */
void estilo_config(int ascii, int color);
void estilo_redondo_set(int activo); /* host elige GDI vs terminal */

#endif
