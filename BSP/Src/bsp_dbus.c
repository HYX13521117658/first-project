#include "bap_dbus.h"
#include "bsp_uart.h"
#include "usart.h"

#include <string.h>

#define DBUS_PARSE_CHUNK_SIZE    32

static uint8_t s_frame_buf[BSP_DBUS_FRAME_LEN];
static uint8_t s_frame_len;
static uint8_t s_has_frame;
static uint8_t s_initialized;

static bsp_dbus_data_t s_latest;
static uint32_t s_last_rx_ms;

static int16_t dbus_read_int16(const uint8_t *data)
{
    return (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static int8_t dbus_parse_frame(const uint8_t *data, bsp_dbus_data_t *out)
{
    uint8_t i;
    bsp_dbus_data_t parsed;

    memset(&parsed, 0, sizeof(parsed));

    parsed.ch[0] = ((uint16_t)data[0] |
                    ((uint16_t)data[1] << 8)) & 0x07FF;
    parsed.ch[1] = (((uint16_t)data[1] >> 3) |
                    ((uint16_t)data[2] << 5)) & 0x07FF;
    parsed.ch[2] = (((uint16_t)data[2] >> 6) |
                    ((uint16_t)data[3] << 2) |
                    ((uint16_t)data[4] << 10)) & 0x07FF;
    parsed.ch[3] = (((uint16_t)data[4] >> 1) |
                    ((uint16_t)data[5] << 7)) & 0x07FF;

    parsed.s1 = (uint8_t)(((data[5] >> 4) & 0x0C) >> 2);
    parsed.s2 = (uint8_t)((data[5] >> 4) & 0x03);

    for (i = 0; i < 4; i++)
    {
        if ((parsed.ch[i] < BSP_DBUS_CH_MIN) ||
            (parsed.ch[i] > BSP_DBUS_CH_MAX))
        {
            return -1;
        }
    }

    if ((parsed.s1 < BSP_DBUS_SW_UP) || (parsed.s1 > BSP_DBUS_SW_MID) ||
        (parsed.s2 < BSP_DBUS_SW_UP) || (parsed.s2 > BSP_DBUS_SW_MID))
    {
        return -1;
    }

    parsed.mouse_x = dbus_read_int16(&data[6]);
    parsed.mouse_y = dbus_read_int16(&data[8]);
    parsed.mouse_z = dbus_read_int16(&data[10]);
    parsed.mouse_left = data[12];
    parsed.mouse_right = data[13];
    parsed.key = (uint16_t)data[14] | ((uint16_t)data[15] << 8);

    *out = parsed;
    return 0;
}

static void dbus_accept_frame(const bsp_dbus_data_t *data)
{
    s_latest = *data;
    s_last_rx_ms = HAL_GetTick();
    s_has_frame = 1;
}

static void dbus_feed_byte(uint8_t byte)
{
    bsp_dbus_data_t parsed;

    s_frame_buf[s_frame_len++] = byte;
    if (s_frame_len < BSP_DBUS_FRAME_LEN)
    {
        return;
    }

    if (dbus_parse_frame(s_frame_buf, &parsed) == 0)
    {
        dbus_accept_frame(&parsed);
        s_frame_len = 0;
        return;
    }

    memmove(s_frame_buf, &s_frame_buf[1], BSP_DBUS_FRAME_LEN - 1);
    s_frame_len = BSP_DBUS_FRAME_LEN - 1;
}

static void dbus_drain_fifo(void)
{
    uint8_t chunk[DBUS_PARSE_CHUNK_SIZE];
    uint16_t available;

    while ((available = bsp_uart_get_rx_len(E_UART_5)) > 0)
    {
        uint16_t request = (available > sizeof(chunk)) ?
                           (uint16_t)sizeof(chunk) : available;
        int16_t received = bsp_uart_fifo_read(E_UART_5, chunk, request);

        if (received <= 0)
        {
            break;
        }

        for (uint16_t i = 0; i < (uint16_t)received; i++)
        {
            dbus_feed_byte(chunk[i]);
        }
    }
}

int8_t bsp_dbus_init(void)
{
    if (bsp_uart_init(E_UART_5, &huart5) != 0)
    {
        return -1;
    }

    memset(s_frame_buf, 0, sizeof(s_frame_buf));
    memset(&s_latest, 0, sizeof(s_latest));
    s_frame_len = 0U;
    s_has_frame = 0U;
    s_last_rx_ms = 0U;
    s_initialized = 1U;

    return 0;
}

int8_t bsp_dbus_read(bsp_dbus_data_t *out)
{
    uint32_t elapsed_ms;

    if ((out == NULL) || (!s_initialized))
    {
        return -1;
    }

    dbus_drain_fifo();
    *out = s_latest;
    elapsed_ms = (uint32_t)(HAL_GetTick() - s_last_rx_ms);
    out->online = (uint8_t)(s_has_frame &&
                            (elapsed_ms <= BSP_DBUS_TIMEOUT_MS));

    return 0;
}
