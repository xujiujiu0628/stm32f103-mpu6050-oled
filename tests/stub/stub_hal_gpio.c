/* 软件 I2C 总线仿真器（MPU6050 专用总线 PB10=SCL / PB11=SDA）。
 *
 * 按 I2C 的字节语义建模：SCL 每 9 个上升沿 = 1 个字节（8 位 + 1 应答位）。
 * 旋钮：
 *   - fault_shim_set_nack()    所有应答位恒 NACK（没插模块 / 地址不对）
 *   - fault_shim_set_sda_stuck()  SDA 被钳死（总线短地 / 上拉丢失）
 *   - fault_shim_set_whoami()  WHO_AM_I(0x75) 的回读值（0x68 = 正常）
 *   - fault_shim_set_read_byte()  其它寄存器读回值（模拟"数据全垃圾"）
 */
#include "stm32f1xx_hal.h"

DWT_Type       g_stub_dwt;
CoreDebug_Type g_stub_coredebug;
volatile uint32_t g_millis;

#define STUB_SCL_PIN GPIO_PIN_10
#define STUB_SDA_PIN GPIO_PIN_11

static int     s_scl;
static int     s_sda;
static int     s_nack;
static int     s_sda_stuck = -1;
static uint8_t s_read_byte = 0xFF;
static uint8_t s_whoami = 0x68;
static int     s_bit;                 /* 当前字节内已过的位数；0 = 应答位相位 */
static uint8_t s_write_byte;
static uint8_t s_last_reg = 0xFF;     /* 最近一次写出的寄存器地址（<=0x7F 视为寄存器） */
static int     s_start_edge;
static int     s_stop_edge;

void fault_shim_reset(void)
{
    s_scl = 1;
    s_sda = 1;
    s_nack = 0;
    s_sda_stuck = -1;
    s_read_byte = 0xFF;
    s_whoami = 0x68;
    s_bit = 0;
    s_write_byte = 0;
    s_last_reg = 0xFF;
    s_start_edge = 0;
    s_stop_edge = 0;
    g_stub_dwt.CYCCNT = 0;
    g_stub_dwt.CTRL = 0;
    g_stub_coredebug.DEMCR = 0;
    g_millis = 0;
}

void fault_shim_set_nack(int on)           { s_nack = on ? 1 : 0; }
void fault_shim_set_sda_stuck(int level)   { s_sda_stuck = level ? 1 : 0; }
void fault_shim_set_whoami(uint8_t who)    { s_whoami = who; }
void fault_shim_set_read_byte(uint8_t b)   { s_read_byte = b; }
uint8_t fault_shim_last_written_byte(void) { return s_write_byte; }
int fault_shim_start_edge(void)            { return s_start_edge; }
int fault_shim_stop_edge(void)             { return s_stop_edge; }

void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init) { (void)port; (void)init; }

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    int level = (state != GPIO_PIN_RESET) ? 1 : 0;

    (void)port;
    if (pin == STUB_SCL_PIN) {
        if (!s_scl && level) {                       /* SCL 上升沿 */
            if (s_bit < 8) {
                s_write_byte = (uint8_t)((s_write_byte << 1) | (s_sda & 1));
                s_bit++;
                if (s_bit == 8 && s_write_byte < 0x80) { s_last_reg = s_write_byte; }
            } else {
                s_bit = 0;                           /* 第 9 个脉冲 = 应答位 */
                s_write_byte = 0;
            }
        }
        s_scl = level;
    } else {
        if (s_scl && s_sda != level) {
            if (s_sda && !level) {                   /* Start（或重复起始） */
                s_start_edge = 1;
                s_bit = 0;
                s_write_byte = 0;
            }
            if (!s_sda && level) { s_stop_edge = 1; }
        }
        s_sda = level;
    }
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    int bit = 1;

    (void)port;
    if (pin != STUB_SDA_PIN) { return GPIO_PIN_SET; }

    if (s_bit == 0) {
        bit = s_nack ? 1 : 0;                        /* 应答位：NACK=1 / ACK=0 */
    } else if (s_sda_stuck >= 0) {
        bit = s_sda_stuck;
    } else if (s_last_reg == 0x75) {
        bit = (s_whoami >> (8 - s_bit)) & 1;
    } else {
        bit = (s_read_byte >> (8 - s_bit)) & 1;
    }
    return bit ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_Delay(uint32_t ms) { g_millis += ms; }
uint32_t HAL_GetTick(void) { return g_millis; }
