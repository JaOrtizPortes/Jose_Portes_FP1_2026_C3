#include "tui/estilo.h"

/* Tema pastel: lavanda claro de fondo y rojo pastel como acento. */
static const RGB paleta[COL_N] = {
    {239, 231, 250}, /* FONDO       #EFE7FA */
    {248, 244, 254}, /* PANEL       #F8F4FE */
    {205, 187, 230}, /* BORDE       #CDBBE6 */
    {59, 47, 76},    /* TEXTO       #3B2F4C */
    {124, 107, 145}, /* TENUE       #7C6B91 */
    {226, 140, 140}, /* ACENTO      #E28C8C */
    {184, 92, 92},   /* ACENTO_TXT  #B85C5C */
    {246, 201, 201}, /* BTN         #F6C9C9 */
    {230, 216, 247}, /* SEL         #E6D8F7 */
    {169, 216, 184}, /* OK          #A9D8B8 */
    {242, 220, 168}, /* AVISO       #F2DCA8 */
    {217, 112, 112}, /* PELIGRO     #D97070 */
    {255, 255, 255}  /* BLANCO      #FFFFFF */
};

static int s_ascii = 0;
static int s_color = 1;
static int s_redondo = 0; /* terminal/fallback no pinta RoundRect */

const RGB *estilo_rgb(Color c)
{
    if (c < 0 || c >= COL_N) {
        c = COL_TEXTO;
    }
    return &paleta[c];
}

int estilo_ascii(void)
{
    return s_ascii;
}

int estilo_color(void)
{
    return s_color;
}

int estilo_redondo(void)
{
    return s_redondo;
}

void estilo_config(int ascii, int color)
{
    s_ascii = ascii ? 1 : 0;
    s_color = color ? 1 : 0;
}

void estilo_redondo_set(int activo)
{
    s_redondo = activo ? 1 : 0;
}
