/**
 * @file    app_pedometer.c
 * @brief   基于 MPU-6050 三轴加速度的计步算法（FreeRTOS 任务）
 *
 * 采样流程（每 20ms / 50Hz）：
 *   1) 读 ACCEL_X/Y/Z（±2g，16384 LSB/g）
 *   2) mag = sqrt(ax^2+ay^2+az^2)，单位 mg，静止约 1000mg
 *   3) 基线低通跟踪重力：base += (mag - base)/8；动态分量 dyn = mag - base
 *   4) 每 1s 用窗口内 dyn 峰谷差更新阈值 thr=(max-min)*3/8，限幅 60~350mg
 *   5) 检测 dyn 局部峰（延迟一拍），峰 > thr 且距上峰 >=250ms 记为候选
 *   6) 连续 3 个候选（间隔 <=1200ms）才确认开始计步，补记 3 步；
 *      之后每个候选记 1 步；由相邻峰间隔换算步频 SPM
 *   7) 3s 无新步 → 判定静止，步频归零
 *
 * 兼容性：只用 xTaskGetTickCount() 做时基，不占 SysTick、不新增定时器；
 *         abort 暂停由 PEDO_SetPaused() 从显示模块传入，本模块不反向依赖 UI。
 */
#include "app_pedometer.h"
#include "bsp_mpu6050.h"
#include "FreeRTOS.h"
#include "task.h"

/* 可调参数 */
#define PEDO_SAMPLE_MS       20      /* 50Hz 采样 */
#define PEDO_MIN_STEP_MS     250     /* 两步最小间隔（防重复计数） */
#define PEDO_CAND_WINDOW_MS  1200    /* 连续候选峰窗口 */
#define PEDO_THR_MIN         60      /* 动态阈值下限 (mg) */
#define PEDO_THR_MAX         350     /* 动态阈值上限 (mg) */
#define PEDO_WINDOW_N        50      /* 50 个样本 = 1s 更新一次阈值 */
#define PEDO_IDLE_MS         3000    /* 3s 无步 → 静止 */
#define PEDO_ERR_LIMIT       20      /* 连续读失败次数上限 */
#define PEDO_RETRY_MS        2000    /* 掉线后重试间隔 */

/* ---------- 对外状态 ---------- */
static volatile uint32_t s_steps = 0;
static volatile uint16_t s_spm = 0;
static volatile uint8_t  s_ready = 0;
static volatile uint8_t  s_walking = 0;
static volatile uint8_t  s_paused = 0;

/* ---------- 算法内部状态 ---------- */
static int32_t  s_base;              /* 重力基线 (mg) */
static uint8_t  s_base_ok;
static int32_t  s_prev_dyn, s_prev2_dyn;
static uint8_t  s_prev_ok;
static int32_t  s_win_max, s_win_min;
static uint8_t  s_win_cnt;
static int32_t  s_thr;
static uint32_t s_last_cand_ms;
static uint32_t s_last_step_ms;
static uint8_t  s_cand;
static uint8_t  s_err;
static uint32_t s_retry_ms;

/* 整数开方（避免浮点库，72MHz 无 FPU） */
static uint32_t isqrt32(uint32_t v)
{
    uint32_t res = 0;
    uint32_t bit = 1UL << 30;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= res + bit) {
            v -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

static void ResetAlgorithm(void)
{
    s_base = 1000;
    s_base_ok = 0;
    s_prev_dyn = 0;
    s_prev2_dyn = 0;
    s_prev_ok = 0;
    s_win_max = 0;
    s_win_min = 0;
    s_win_cnt = 0;
    s_thr = PEDO_THR_MIN;
    s_last_cand_ms = 0;
    s_cand = 0;
    s_err = 0;
}

void PEDO_ResetSteps(void)
{
    s_steps = 0;
    s_spm = 0;
    s_walking = 0;
    s_last_step_ms = 0;
    s_cand = 0;
}

void PEDO_SetPaused(uint8_t paused)
{
    s_paused = paused ? 1 : 0;
    if (s_paused) {
        s_cand = 0;
        s_prev_ok = 0;
    }
}

void PEDO_Init(void)
{
    s_ready = MPU6050_Init() ? 1 : 0;
    ResetAlgorithm();
    PEDO_ResetSteps();
    s_retry_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/* 一个有效峰：连续 3 峰确认后才累加步数，抑制单次晃动 */
static void OnPeak(uint32_t now)
{
    uint32_t dt;

    if (s_last_cand_ms && (now - s_last_cand_ms) > PEDO_CAND_WINDOW_MS) {
        s_cand = 0;
    }
    dt = (s_last_cand_ms && now > s_last_cand_ms) ? (now - s_last_cand_ms) : 0;
    s_cand++;
    s_last_cand_ms = now;

    if (dt >= PEDO_MIN_STEP_MS && dt <= 2000) {
        uint32_t sp = 60000UL / dt;
        if (sp > 240) sp = 240;
        s_spm = (uint16_t)sp;
    }

    if (s_cand == 3) {
        s_steps += 3;            /* 补记前两个候选峰 */
    } else if (s_cand > 3) {
        s_steps += 1;
    }
    if (s_cand >= 3) {
        s_last_step_ms = now;
        s_walking = 1;
    }
}

/* 一次采样 + 算法推进 */
static void PEDO_Poll(uint32_t now)
{
    int16_t ax, ay, az;
    int32_t x, y, z, mag, dyn;
    uint32_t sum;

    if (!MPU6050_ReadAccel(&ax, &ay, &az)) {
        if (++s_err >= PEDO_ERR_LIMIT) s_ready = 0;
        return;
    }
    s_err = 0;

    /* LSB → mg，再求三轴合成幅值 */
    x = ((int32_t)ax * 1000) / MPU_ACCEL_1G_LSB;
    y = ((int32_t)ay * 1000) / MPU_ACCEL_1G_LSB;
    z = ((int32_t)az * 1000) / MPU_ACCEL_1G_LSB;
    sum = (uint32_t)(x * x + y * y + z * z);
    mag = (int32_t)isqrt32(sum);

    /* 低通基线去掉重力分量 */
    if (!s_base_ok) { s_base = mag; s_base_ok = 1; }
    else s_base += (mag - s_base) / 8;
    dyn = mag - s_base;

    /* 1s 窗口的动态阈值 */
    if (dyn > s_win_max) s_win_max = dyn;
    if (dyn < s_win_min) s_win_min = dyn;
    if (++s_win_cnt >= PEDO_WINDOW_N) {
        int32_t t = (s_win_max - s_win_min) * 3 / 8;
        if (t < PEDO_THR_MIN) t = PEDO_THR_MIN;
        if (t > PEDO_THR_MAX) t = PEDO_THR_MAX;
        s_thr = t;
        s_win_max = dyn;
        s_win_min = dyn;
        s_win_cnt = 0;
    }

    /* 局部峰检测：中间样本大于两侧且高于阈值 */
    if (s_prev_ok &&
        s_prev_dyn > s_prev2_dyn && s_prev_dyn >= dyn &&
        s_prev_dyn >= s_thr &&
        (!s_last_cand_ms || (now - s_last_cand_ms) >= PEDO_MIN_STEP_MS)) {
        OnPeak(now);
    }

    s_prev2_dyn = s_prev_dyn;
    s_prev_dyn = dyn;
    s_prev_ok = 1;

    if (s_walking && s_last_step_ms && (now - s_last_step_ms) > PEDO_IDLE_MS) {
        s_walking = 0;
        s_spm = 0;
    }
}

void PEDO_Task(void *arg)
{
    uint32_t now;
    (void)arg;

    PEDO_Init();
    for (;;) {
        now = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        if (!s_ready) {
            /* 未接/掉线：每 2s 重试，插上传感器后自动恢复 */
            if ((now - s_retry_ms) >= PEDO_RETRY_MS) {
                s_retry_ms = now;
                if (MPU6050_Init()) {
                    s_ready = 1;
                    ResetAlgorithm();
                }
            }
        } else if (!s_paused) {
            PEDO_Poll(now);
        }

        vTaskDelay(PEDO_SAMPLE_MS / portTICK_PERIOD_MS);
    }
}

uint32_t PEDO_GetSteps(void)   { return s_steps; }
uint16_t PEDO_GetSpm(void)     { return s_spm; }
uint8_t  PEDO_IsReady(void)    { return s_ready; }
uint8_t  PEDO_IsWalking(void)  { return s_walking; }
