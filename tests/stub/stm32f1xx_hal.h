/* host 侧最小 HAL 头：只够编译 User/MyI2C.c 与 User/mpu6050/mpu6050_i2c.c。
 * SystemCoreClock=0 → i2c_delay_us 的 ticks 恒为 0，忙等立即退出。 */
#ifndef STM32F1XX_HAL_STUB_H
#define STM32F1XX_HAL_STUB_H

#include <stdint.h>

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1 } GPIO_PinState;
typedef struct { int unused; } GPIO_TypeDef;

#define GPIOB                  ((GPIO_TypeDef *)1)
#define GPIO_PIN_8             0x0100u
#define GPIO_PIN_9             0x0200u
#define GPIO_PIN_10            0x0400u
#define GPIO_PIN_11            0x0800u
#define GPIO_MODE_OUTPUT_OD    0x11
#define GPIO_NOPULL            0x00
#define GPIO_SPEED_FREQ_HIGH   0x03

typedef struct {
    uint32_t Pin;
    int      Mode;
    int      Pull;
    int      Speed;
} GPIO_InitTypeDef;

typedef struct { volatile uint32_t CYCCNT; volatile uint32_t CTRL; } DWT_Type;
typedef struct { volatile uint32_t DEMCR; } CoreDebug_Type;

extern DWT_Type       g_stub_dwt;
extern CoreDebug_Type g_stub_coredebug;

#define DWT                         (&g_stub_dwt)
#define CoreDebug                   (&g_stub_coredebug)
#define DWT_CTRL_CYCCNTENA_Msk      0x1u
#define CoreDebug_DEMCR_TRCENA_Msk  0x1u
#define SystemCoreClock             0u
#define __HAL_RCC_GPIOB_CLK_ENABLE() do { } while (0)

void          HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init);
void          HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void          HAL_Delay(uint32_t ms);
uint32_t      HAL_GetTick(void);

/* ---- 故障注入旋钮（fault_shim_ 前缀是 fault_lint R4 的判据） ---- */
void    fault_shim_reset(void);
void    fault_shim_set_nack(int on);            /* 从机不应答：应答位恒 1 */
void    fault_shim_set_sda_stuck(int level);    /* 0/1：SDA 恒低/恒高 */
void    fault_shim_set_whoami(uint8_t who);     /* WHO_AM_I 寄存器回读值（0x68 = 正常） */
void    fault_shim_set_read_byte(uint8_t byte);
uint8_t fault_shim_last_written_byte(void);
int     fault_shim_start_edge(void);
int     fault_shim_stop_edge(void);

#endif /* STM32F1XX_HAL_STUB_H */
