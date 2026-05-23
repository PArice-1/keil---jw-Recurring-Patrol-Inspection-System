#include "bsp.h"
#include "app_sensor.h"
#include "util_crc.h"
#include "util_systick.h"

/* 全局变量 */
uint16_t app_sensor_distance = 0;
uint16_t app_sensor_temperature = 0;

/* 配置定义 */
#define RADAR_ADDR        0x12
#define MODBUS_READ       0x03
#define MODBUS_WRITE      0x06
#define REG_DISTANCE      0x0100
#define REG_TEMPERATURE   0x0102
#define APP_SENSOR_PERIOD_MS 5000

// 这个模块不是“两个函数各自独立收发”，而是一个串行状态机：
// 每 5 秒先读距离，收到回包后立刻读温度，避免同一 USART 被两个请求同时占用。
typedef enum {
    APP_SENSOR_PHASE_IDLE = 0,
    APP_SENSOR_PHASE_WAIT_DISTANCE,
    APP_SENSOR_PHASE_WAIT_TEMPERATURE
} app_sensor_phase_t;

// 当前轮询阶段：空闲 / 等距离回包 / 等温度回包
static app_sensor_phase_t app_sensor_phase = APP_SENSOR_PHASE_IDLE;
// 下一轮轮询允许开始的时间点，基于 SysTick 计时
static uint32_t app_sensor_next_cycle_tick = 0;

/* =================================================================== */
/* Static 内部函数 */
/* =================================================================== */

static void _app_sensor_send_frame(uint8_t addr, uint8_t cmd, uint16_t reg_addr, uint16_t data);

static void _app_sensor_reset_flags(void)
{
    // 每次开启新事务前，先把上一轮留下的状态清干净
    sensor_state.re_flag = 0;
    sensor_state.error_flag = 0;
    sensor_state.dis_flag = 0;
    sensor_state.temp_flag = 0;
}

static uint16_t _app_sensor_parse_response(uint8_t addr, uint8_t cmd)
{
    // DMA 接收的是一整帧 Modbus 数据，CRC 解析通过才认为本次回包有效
    if (util_crc16(sensor_state.sensor_dma_rx_buffer, sensor_state.count) != 0)
    {
        sensor_state.error_flag = 1;
        return 0xFFFF;
    }

    // 再确认地址和命令，防止收到别的设备或者别的类型数据
    if (sensor_state.sensor_dma_rx_buffer[0] != addr ||
        sensor_state.sensor_dma_rx_buffer[1] != cmd)
    {
        sensor_state.error_flag = 1;
        return 0xFFFF;
    }

    // 当前协议里，数据放在第 4/5 个字节
    return (sensor_state.sensor_dma_rx_buffer[3] << 8) | sensor_state.sensor_dma_rx_buffer[4];
}

static void _app_sensor_finish_transaction(void)
{
    // 本轮事务完成后，重启 DMA 接收并释放 busy
    sensor_restart_rx();
    sensor_state.busy = 0;
}

static void _app_sensor_begin_distance(void)
{
    // 进入“距离请求”阶段：先发距离寄存器读命令，再等待 USART1 IDLE 中断
    _app_sensor_reset_flags();
    sensor_state.busy = 1;
    sensor_state.dis_flag = 1;
    _app_sensor_send_frame(RADAR_ADDR, MODBUS_READ, REG_DISTANCE, 1);
}

static void _app_sensor_begin_temperature(void)
{
    // 距离回包处理完后，立即切到“温度请求”阶段
    _app_sensor_reset_flags();
    sensor_state.busy = 1;
    sensor_state.temp_flag = 1;
    _app_sensor_send_frame(RADAR_ADDR, MODBUS_READ, REG_TEMPERATURE, 1);
}

static void _app_sensor_send_frame(uint8_t addr, uint8_t cmd, uint16_t reg_addr, uint16_t data)
{
    uint16_t crc;
    uint8_t frame[8];

    frame[0] = addr;
    frame[1] = cmd;
    frame[2] = (reg_addr >> 8) & 0xFF;
    frame[3] = reg_addr & 0xFF;
    frame[4] = (data >> 8) & 0xFF;
    frame[5] = data & 0xFF;

    crc = util_crc16(frame, 6);

    frame[6] = crc & 0xFF;         // CRC 低字节
    frame[7] = (crc >> 8) & 0xFF;  // CRC 高字节

    sensor_send_data(frame, 8);
}

/* =================================================================== */
/* 对外接口函数 */
/* =================================================================== */

void app_sensor_init(uint32_t baudrate)
{
    sensor_init(baudrate);
    // 初始化时不立刻发请求，等 service 轮询到 5 秒周期后再开始
    app_sensor_phase = APP_SENSOR_PHASE_IDLE;
    app_sensor_next_cycle_tick = util_systick_get_tick();
}

void app_sensor_service(void)
{
    uint32_t now_tick = util_systick_get_tick();

    if (app_sensor_phase == APP_SENSOR_PHASE_IDLE) {
        // 空闲阶段只负责“到点发起新一轮读取”
        if (sensor_state.busy == 0 && (now_tick - app_sensor_next_cycle_tick >= APP_SENSOR_PERIOD_MS))
        {
            _app_sensor_begin_distance();
            app_sensor_phase = APP_SENSOR_PHASE_WAIT_DISTANCE;
        }
        return;
    }

    if (app_sensor_phase == APP_SENSOR_PHASE_WAIT_DISTANCE) {
        if (sensor_state.re_flag != 1) {
            return;
        }

        if (sensor_state.dis_flag == 1) {
            // 第一帧：距离结果已经到达，先解析，再立刻发温度请求
            app_sensor_distance = _app_sensor_parse_response(RADAR_ADDR, MODBUS_READ);
            _app_sensor_finish_transaction();
            _app_sensor_begin_temperature();
            app_sensor_phase = APP_SENSOR_PHASE_WAIT_TEMPERATURE;
        }
        return;
    }

    if (app_sensor_phase == APP_SENSOR_PHASE_WAIT_TEMPERATURE) {
        if (sensor_state.re_flag != 1) {
            return;
        }

        if (sensor_state.temp_flag == 1) {
            // 第二帧：温度结果到达，解析完成后结束本轮周期
            app_sensor_temperature = _app_sensor_parse_response(RADAR_ADDR, MODBUS_READ);
            _app_sensor_finish_transaction();
            app_sensor_phase = APP_SENSOR_PHASE_IDLE;
            app_sensor_next_cycle_tick = now_tick;
        }
        return;
    }
}

uint16_t app_sensor_get_distance(void)
{
    return app_sensor_distance;
}

uint16_t app_sensor_get_temperature(void)
{
    return app_sensor_temperature;
}
