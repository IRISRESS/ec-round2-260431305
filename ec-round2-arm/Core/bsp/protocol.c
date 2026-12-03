#include "protocol.h"
#include <string.h>
#include "bsp_pwm.h"
#include "bsp_traj.h"

uint8_t crc8(const uint8_t *buf, uint32_t len)
{
    uint8_t crc = 0x00;
    while (len--) {
        crc ^= *buf++;
        for (int i = 0; i < 8; i++)
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07)
                               : (uint8_t)(crc << 1);
    }
    return crc;
}

static uint8_t  s_buf[64];
static uint16_t s_len = 0;

void Protocol_FeedByte(uint8_t byte)
{
    if (s_len == 0 && byte != 0xA5) return;      /* 等帧头 */

    if (s_len < sizeof(s_buf)) s_buf[s_len++] = byte;
    else { s_len = 0; return; }

    if (s_len < 3) return;                       /* 还没读到长度 */

    uint8_t  payload_len = s_buf[2];
    uint16_t frame_len   = 3 + payload_len + 1;

    if (frame_len > sizeof(s_buf)) { s_len = 0; return; }
    if (s_len < frame_len) return;               /* 没收全 */

    /* 校验 */
    uint8_t crc_calc = crc8(s_buf, frame_len - 1);
    uint8_t crc_recv = s_buf[frame_len - 1];
    if (crc_calc != crc_recv) { s_len = 0; return; }

    /* 分发 */
    uint8_t  type = s_buf[1];
    uint8_t *p    = &s_buf[3];

    if (type == 0x20 && payload_len == 11)
    {
        float t[4];
        for (int i = 0; i < 4; i++)
            t[i] = (float)((int16_t)(p[i*2] | (p[i*2+1] << 8))) / 10.0f;
        uint16_t dur     = (uint16_t)(p[8] | (p[9] << 8));
        uint8_t  profile = p[10];
        (void)profile;
        BSP_Traj_Start(t, dur);
    }
    else if (type == 0x21 && payload_len == 1)
    {
        /* T6 状态机再接，先占位 */
    }
    else if (type == 0x22 && payload_len == 1)
    {
        /* 急停：先简单停输出 */
        if (p[0] == 1) { /* BSP_Traj_Stop() 自己实现 */ }
    }

    s_len = 0;
}
