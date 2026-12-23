//
// Created by HYX on 2026/12/23.
//

#ifndef PROJECT1_BAP_DBUS_H
#define PROJECT1_BAP_DBUS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_DBUS_FRAME_LEN       18
#define BSP_DBUS_CH_MIN          364
#define BSP_DBUS_CH_MID          1024
#define BSP_DBUS_CH_MAX          1684
#define BSP_DBUS_TIMEOUT_MS      50

#define BSP_DBUS_SW_UP           1
#define BSP_DBUS_SW_DOWN         2
#define BSP_DBUS_SW_MID          3

typedef struct
{
    uint16_t ch[4];
    uint8_t s1;
    uint8_t s2;
    int16_t mouse_x;
    int16_t mouse_y;
    int16_t mouse_z;
    uint8_t mouse_left;
    uint8_t mouse_right;
    uint16_t key;
    uint8_t online;
} bsp_dbus_data_t;

int8_t bsp_dbus_init(void);
int8_t bsp_dbus_read(bsp_dbus_data_t *out);

#ifdef __cplusplus
}
#endif

#endif // PROJECT1_BAP_DBUS_H
