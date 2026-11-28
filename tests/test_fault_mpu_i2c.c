/* 故障路径用例（MPU6050 总线 + 驱动探测）：
 *   1. 模块没插 / 地址不对 → MPU6050_Init 必须报错退出，不能假装成功；
 *   2. WHO_AM_I 读回垃圾（0xFF）→ 必须判失败，不能把垃圾当有效器件；
 *   3. 总线层：NACK/ACK 判定、读位序 MSB-first、写位序、Start/Stop 时序。
 *
 * 注意：健康路径（WHO_AM_I=0x68）不做端到端 Init——Init 里的陀螺零点校准要
 * 等 g_millis 推进 100×10ms，host 上没有时基源，会死等。本用例只钉失败路径；
 * 健康路径由真机门禁（v0.10 13/13）兜。
 */
#include <stdio.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"
#include "mpu6050_i2c.h"
#include "mpu6050.h"

static int s_total;
static int s_fail;

#define EQ(actual, expected, msg)                                   \
    do {                                                            \
        int _a = (int)(actual);                                     \
        int _e = (int)(expected);                                   \
        s_total++;                                                  \
        if (_a != _e) {                                             \
            s_fail++;                                               \
            printf("FAIL %s (got %d, want %d)", (msg), _a, _e);     \
            puts("");                                               \
        }                                                           \
    } while (0)

int main(void)
{
    /* 1. 没有从机（全 NACK）：Init 必须返回 1，且不进入校准 */
    fault_shim_reset();
    fault_shim_set_nack(1);
    EQ(MPU6050_Init(), 1, "全 NACK → Init 报错");

    /* 2. 地址有应答但 WHO_AM_I 是垃圾：也不能当成功 */
    fault_shim_reset();
    fault_shim_set_whoami(0xFF);
    EQ(MPU6050_Init(), 1, "WHO_AM_I=0xFF → Init 报错");

    /* 3. 总线层：应答位判定 */
    fault_shim_reset();
    fault_shim_set_nack(1);
    EQ(MPU6050_I2C_ReceiveAck(), 1, "NACK 判定");
    fault_shim_reset();
    EQ(MPU6050_I2C_ReceiveAck(), 0, "ACK 判定");

    /* 4. 读位序：MSB first */
    fault_shim_reset();
    fault_shim_set_read_byte(0x5A);
    MPU6050_I2C_Start();
    EQ(MPU6050_I2C_ReceiveByte(), 0x5A, "读位序 MSB-first（0x5A）");
    fault_shim_reset();
    fault_shim_set_read_byte(0xA5);
    MPU6050_I2C_Start();
    EQ(MPU6050_I2C_ReceiveByte(), 0xA5, "读位序 MSB-first（0xA5）");

    /* 5. 写位序：MSB first */
    fault_shim_reset();
    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(0xD0);
    EQ(fault_shim_last_written_byte(), 0xD0, "写位序 MSB-first（0xD0 设备地址）");

    /* 6. Start/Stop 时序 */
    fault_shim_reset();
    MPU6050_I2C_Start();
    EQ(fault_shim_start_edge(), 1, "Start = SCL 高时 SDA 下降");
    fault_shim_reset();
    MPU6050_I2C_Stop();
    EQ(fault_shim_stop_edge(), 1, "Stop = SCL 高时 SDA 上升");

    printf("== MPU6050 故障路径: %d/%d 通过 ==\n", s_total - s_fail, s_total);
    return s_fail ? 1 : 0;
}
