#include "board.h"
#include "fsl_debug_console.h"
#include "fsl_lpi2c.h"
#include "app.h"
#include "uart_console.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/*******************************************************************************
 * Definitions
 ******************************************************************************/

#define LPI2C_BAUDRATE   100000U

// Dirección típica I2C de OLED SSD1306 (ajusta a 0x3D si no responde)
#define OLED_I2C_ADDR    0x3CU

// Tamaño de la pantalla
#define OLED_WIDTH       128
#define OLED_HEIGHT      64

/*******************************************************************************
 * Prototipos OLED
 ******************************************************************************/

static status_t OLED_WriteCommand(uint8_t cmd);
static status_t OLED_WriteData(uint8_t *data, size_t len);
static void OLED_Init(void);
static void OLED_Clear(void);
static void OLED_Fill(void);

static void OLED_SetCursor(uint8_t col, uint8_t page);
static void OLED_GetGlyph(char c, uint8_t glyph[5]);
static void OLED_PutChar(char c);
static void OLED_Puts(uint8_t col, uint8_t page, const char *str);

/* NUEVO: iconos y helpers */
static void OLED_DrawIcon16x16(uint8_t col, uint8_t page, const uint8_t *icon);
static void OLED_DrawClassIcon(const char *label_upper);

static void handle_line(const char *line);

/*******************************************************************************
 * Iconos 16x16 (2 páginas de 8 filas) – muy simples pero vistosos
 *
 * Cada icono son 32 bytes:
 *  - primeros 16 bytes: página 'page'
 *  - siguientes 16 bytes: página 'page+1'
 ******************************************************************************/

/* Icono "METAL": lata/cilindro */
static const uint8_t icon_metal[32] = {
    /* page 0 (arriba) */
    0x3C, 0x7E, 0x42, 0x5A, 0x5A, 0x42, 0x7E, 0x3C,
    0x3C, 0x7E, 0x42, 0x5A, 0x5A, 0x42, 0x7E, 0x3C,
    /* page 1 (abajo) */
    0x7E, 0x42, 0x42, 0x7E, 0x7E, 0x42, 0x42, 0x7E,
    0x7E, 0x42, 0x42, 0x7E, 0x7E, 0x42, 0x42, 0x7E
};

/* Icono "PLASTICO": botella */
static const uint8_t icon_plastic[32] = {
    /* page 0 */
    0x00, 0x18, 0x3C, 0x3C, 0x3C, 0x18, 0x18, 0x18,
    0x18, 0x3C, 0x3C, 0x3C, 0x18, 0x00, 0x00, 0x00,
    /* page 1 */
    0x3C, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E,
    0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x3C, 0x00, 0x00
};

/* Icono "PAPEL / CARTON": caja */
static const uint8_t icon_paper[32] = {
    /* page 0 */
    0x0E, 0x11, 0x21, 0x41, 0x41, 0x21, 0x11, 0x0E,
    0x0E, 0x11, 0x21, 0x41, 0x41, 0x21, 0x11, 0x0E,
    /* page 1 */
    0x7F, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7F,
    0x7F, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7F
};

/* Icono por defecto (basurero genérico) */
static const uint8_t icon_default[32] = {
    /* page 0 */
    0x00, 0x1C, 0x22, 0x41, 0x41, 0x22, 0x1C, 0x00,
    0x00, 0x1C, 0x22, 0x41, 0x41, 0x22, 0x1C, 0x00,
    /* page 1 */
    0x7F, 0x41, 0x49, 0x49, 0x49, 0x41, 0x7F, 0x00,
    0x7F, 0x41, 0x49, 0x49, 0x49, 0x41, 0x7F, 0x00
};

/*******************************************************************************
 * OLED
 ******************************************************************************/

static status_t OLED_WriteCommand(uint8_t cmd)
{
    lpi2c_master_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.slaveAddress   = OLED_I2C_ADDR;
    xfer.direction      = kLPI2C_Write;
    xfer.subaddress     = 0x00U;   // comando
    xfer.subaddressSize = 1;
    xfer.data           = &cmd;
    xfer.dataSize       = 1;
    xfer.flags          = kLPI2C_TransferDefaultFlag;

    return LPI2C_MasterTransferBlocking(EXAMPLE_LPI2C_MASTER_BASEADDR, &xfer);
}

static status_t OLED_WriteData(uint8_t *data, size_t len)
{
    lpi2c_master_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.slaveAddress   = OLED_I2C_ADDR;
    xfer.direction      = kLPI2C_Write;
    xfer.subaddress     = 0x40U;   // datos
    xfer.subaddressSize = 1;
    xfer.data           = data;
    xfer.dataSize       = len;
    xfer.flags          = kLPI2C_TransferDefaultFlag;

    return LPI2C_MasterTransferBlocking(EXAMPLE_LPI2C_MASTER_BASEADDR, &xfer);
}

static void OLED_Init(void)
{
    OLED_WriteCommand(0xAE);
    OLED_WriteCommand(0xD5); OLED_WriteCommand(0x80);
    OLED_WriteCommand(0xA8); OLED_WriteCommand(0x3F);
    OLED_WriteCommand(0xD3); OLED_WriteCommand(0x00);
    OLED_WriteCommand(0x40);
    OLED_WriteCommand(0x8D); OLED_WriteCommand(0x14);
    OLED_WriteCommand(0x20); OLED_WriteCommand(0x00);
    OLED_WriteCommand(0xA1);
    OLED_WriteCommand(0xC8);
    OLED_WriteCommand(0xDA); OLED_WriteCommand(0x12);
    OLED_WriteCommand(0x81); OLED_WriteCommand(0xCF);
    OLED_WriteCommand(0xD9); OLED_WriteCommand(0xF1);
    OLED_WriteCommand(0xDB); OLED_WriteCommand(0x40);
    OLED_WriteCommand(0xA4);
    OLED_WriteCommand(0xA6);
    OLED_WriteCommand(0xAF);
}

static void OLED_Clear(void)
{
    uint8_t buffer[128 * 64 / 8] = {0};

    OLED_WriteCommand(0x21);
    OLED_WriteCommand(0);
    OLED_WriteCommand(127);

    OLED_WriteCommand(0x22);
    OLED_WriteCommand(0);
    OLED_WriteCommand(7);

    OLED_WriteData(buffer, sizeof(buffer));
}

static void OLED_Fill(void)
{
    uint8_t buffer[128 * 64 / 8];
    memset(buffer, 0xFF, sizeof(buffer));

    OLED_WriteCommand(0x21);
    OLED_WriteCommand(0);
    OLED_WriteCommand(127);

    OLED_WriteCommand(0x22);
    OLED_WriteCommand(0);
    OLED_WriteCommand(7);

    OLED_WriteData(buffer, sizeof(buffer));
}

/*******************************************************************************
 * Texto 5x7
 ******************************************************************************/

static void OLED_SetCursor(uint8_t col, uint8_t page)
{
    if (col >= OLED_WIDTH) col = 0;
    if (page > 7) page = 7;

    OLED_WriteCommand(0x21);
    OLED_WriteCommand(col);
    OLED_WriteCommand(OLED_WIDTH - 1);

    OLED_WriteCommand(0x22);
    OLED_WriteCommand(page);
    OLED_WriteCommand(7);
}

static void OLED_GetGlyph(char c, uint8_t glyph[5])
{
    memset(glyph, 0x00, 5);
    c = (char)toupper((unsigned char)c);

    switch (c)
    {
        case 'A': { uint8_t g[5] = {0x7E, 0x09, 0x09, 0x09, 0x7E}; memcpy(glyph, g, 5); } break;
        case 'C': { uint8_t g[5] = {0x3E, 0x41, 0x41, 0x41, 0x22}; memcpy(glyph, g, 5); } break;
        case 'E': { uint8_t g[5] = {0x7F, 0x45, 0x45, 0x45, 0x41}; memcpy(glyph, g, 5); } break;
        case 'I': { uint8_t g[5] = {0x00, 0x00, 0x7F, 0x00, 0x00}; memcpy(glyph, g, 5); } break;
        case 'L': { uint8_t g[5] = {0x7F, 0x40, 0x40, 0x40, 0x40}; memcpy(glyph, g, 5); } break;
        case 'M': { uint8_t g[5] = {0x7F, 0x02, 0x0C, 0x02, 0x7F}; memcpy(glyph, g, 5); } break;
        case 'N': { uint8_t g[5] = {0x7F, 0x02, 0x04, 0x08, 0x7F}; memcpy(glyph, g, 5); } break;
        case 'O': { uint8_t g[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E}; memcpy(glyph, g, 5); } break;
        case 'P': { uint8_t g[5] = {0x7F, 0x09, 0x09, 0x09, 0x06}; memcpy(glyph, g, 5); } break;
        case 'R': { uint8_t g[5] = {0x7F, 0x09, 0x19, 0x29, 0x46}; memcpy(glyph, g, 5); } break;
        case 'S': { uint8_t g[5] = {0x46, 0x49, 0x49, 0x49, 0x31}; memcpy(glyph, g, 5); } break;
        case 'T': { uint8_t g[5] = {0x01, 0x01, 0x7F, 0x01, 0x01}; memcpy(glyph, g, 5); } break;
        default:
            /* otros caracteres quedan como espacio (glyph = {0,0,0,0,0}) */
            break;
    }
}

static void OLED_PutChar(char c)
{
    uint8_t glyph[5];
    uint8_t buf[6];

    OLED_GetGlyph(c, glyph);
    memcpy(buf, glyph, 5);
    buf[5] = 0x00;

    OLED_WriteData(buf, sizeof(buf));
}

static void OLED_Puts(uint8_t col, uint8_t page, const char *str)
{
    OLED_SetCursor(col, page);
    while (*str)
    {
        OLED_PutChar(*str++);
    }
}

/*******************************************************************************
 * Helpers para iconos
 ******************************************************************************/

/* Dibuja un icono 16x16 en (col,page) ocupando page y page+1 */
static void OLED_DrawIcon16x16(uint8_t col, uint8_t page, const uint8_t *icon)
{
    /* parte alta */
    OLED_SetCursor(col, page);
    OLED_WriteData((uint8_t *)&icon[0], 16);

    /* parte baja */
    OLED_SetCursor(col, page + 1);
    OLED_WriteData((uint8_t *)&icon[16], 16);
}

/* Selecciona icono según el label ya normalizado (mayúsculas) */
static void OLED_DrawClassIcon(const char *label_upper)
{
    const uint8_t *icon = icon_default;

    if (strstr(label_upper, "PLAST") != NULL)
    {
        icon = icon_plastic;
    }
    else if (strstr(label_upper, "PAPEL") != NULL ||
             strstr(label_upper, "CARTON") != NULL)
    {
        icon = icon_paper;
    }
    else if (strstr(label_upper, "METAL") != NULL ||
             strstr(label_upper, "LATA")  != NULL)
    {
        icon = icon_metal;
    }

    OLED_DrawIcon16x16(0, 0, icon);
}

/*******************************************************************************
 * Parseo de línea que viene de la ESP32
 *
 * Espera algo tipo:
 *   B,plastico,0.87,10,20,30,40
 ******************************************************************************/

static void handle_line(const char *line)
{
    PRINTF("Linea recibida: %s\r\n", line);

    if (line[0] == 'B' || line[0] == 'b')
    {
        char label[16];
        float score = 0.0f;
        int x = 0, y = 0, w = 0, h = 0;

        int n = sscanf(line, "B,%15[^,],%f,%d,%d,%d,%d",
                       label, &score, &x, &y, &w, &h);

        if (n >= 2)
        {
            /* Normalizar: mayúsculas, '-' -> espacio, y limpiar chars raros */
            for (int i = 0; label[i] != '\0'; i++)
            {
                char c = (char)toupper((unsigned char)label[i]);
                if (c == '-')
                    c = ' ';
                if (!(c == ' ' || (c >= 'A' && c <= 'Z')))
                    c = ' ';
                label[i] = c;
            }

            OLED_Clear();

            /* Dibuja icono a la izquierda */
            OLED_DrawClassIcon(label);

            /* Texto del label a la derecha del icono (col 20) */
            OLED_Puts(20, 0, label);

            char buf[20];
            snprintf(buf, sizeof(buf), "P=%.2f", score);
            OLED_Puts(0, 3, buf);   // un poco más abajo para que no tape al icono

            if (n == 6)
            {
                snprintf(buf, sizeof(buf), "X=%d Y=%d", x, y);
                OLED_Puts(0, 5, buf);
            }
        }
    }
    else
    {
        OLED_Clear();
        OLED_Puts(0, 0, line);
    }
}

/*******************************************************************************
 * Main
 ******************************************************************************/

int main(void)
{
    lpi2c_master_config_t masterConfig;

    BOARD_InitHardware();          // pines (incluye FC0_P0/FC0_P1 en J8)
    PRINTF("\r\nDemo UART + OLED + EdgeImpulse\r\n");

    /* I2C + OLED */
    LPI2C_MasterGetDefaultConfig(&masterConfig);
    masterConfig.baudRate_Hz = LPI2C_BAUDRATE;
    LPI2C_MasterInit(EXAMPLE_LPI2C_MASTER_BASEADDR,
                     &masterConfig,
                     LPI2C_MASTER_CLOCK_FREQUENCY);
    OLED_Init();
    OLED_Clear();

    /* UART consola hacia la ESP32-S3 (LPUART0 en J8) */
    uart_console_init();
    PRINTF("UART consola inicializada.\r\n");

    OLED_Puts(0, 0, "ESPERANDO");
    OLED_Puts(0, 2, "CLASIFIC.");

    char  linebuf[128];
    size_t idx = 0;

    while (1)
    {
        int c = uart_console_getchar();       // bloqueante, espera dato de la ESP

        if (c == '\r' || c == '\n')
        {
            if (idx > 0)
            {
                linebuf[idx] = '\0';
                handle_line(linebuf);
                idx = 0;
            }
        }
        else
        {
            if (idx < sizeof(linebuf) - 1)
            {
                linebuf[idx++] = (char)c;
            }
            else
            {
                idx = 0;    // overflow simple: reinicia
            }
        }
    }
}
