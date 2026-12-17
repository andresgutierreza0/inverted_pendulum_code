#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/uart.h"
#include "stdio.h"
#include "pico/multicore.h"
#include "hardware/i2c.h"
#include "pico/time.h"

#include <stdio.h>
#include <atomic>
#include <cstdint>
#include <cmath>

#define I2C_PORT i2c1
#define SENSOR_ADDR 0x36
#define SDA_PIN 10
#define SCL_PIN 11
#define REG_RAW_ANGLE_1 0x0C

#define EN_PIN 1
#define MS1_PIN 2
#define MS2_PIN 3
#define MS3_PIN 4
#define STEP_PIN 7
#define DIR_PIN 8
#define I2C_SDA_PIN 10
#define I2C_SCL_PIN 11

#define controller_period_us 1000000
#define limit_rise_up_angle 114 //(4096/360)*10 = 114
#define P 1
#define I 0
#define D 0


constexpr std::uint16_t ANGLE_ZERO_OFFSET = -6;

std::atomic<std::int16_t> step_period_us{1000};

constexpr std::int64_t STEP_PULSE_WIDTH_US = 2;
bool step_pin_high = false;

std::int64_t get_step_period_us() {
    const std::int32_t period_us = step_period_us.load(std::memory_order_relaxed);
    return period_us > STEP_PULSE_WIDTH_US ? period_us : STEP_PULSE_WIDTH_US + 1;
}

bool motor_step_timer_callback(repeating_timer_t *timer) {
    if (step_pin_high) {
        gpio_put(STEP_PIN, 0);
        step_pin_high = false;
        timer->delay_us = -(get_step_period_us() - STEP_PULSE_WIDTH_US);
    } else {
        gpio_put(STEP_PIN, 1);
        step_pin_high = true;
        timer->delay_us = -STEP_PULSE_WIDTH_US;
    }
    return true;
}

void core1_entry_motor_step() {
    alarm_pool_t *alarm_pool = alarm_pool_create_with_unused_hardware_alarm(1);
    if (!alarm_pool) {
        panic("Failed to create core 1 alarm pool");
    }

    repeating_timer_t step_timer;
    if (!alarm_pool_add_repeating_timer_us(
            alarm_pool, -get_step_period_us(), motor_step_timer_callback, nullptr, &step_timer)) {
        panic("Failed to create motor step timer");
    }

    while (true) {
        __wfi();
    }
}

int read_angle_from_sensor() {
    const uint8_t reg = REG_RAW_ANGLE_1;
    uint8_t raw_angle[2];

    if (i2c_write_blocking(I2C_PORT, SENSOR_ADDR, &reg, 1, true) != 1) {
        return -1;
    }
    if (i2c_read_blocking(I2C_PORT, SENSOR_ADDR, raw_angle, 2, false) != 2) {
        return -1;
    }
    
    const int angle = ((raw_angle[0] & 0x0F) << 8) | raw_angle[1];
    return (angle - ANGLE_ZERO_OFFSET + 4096) % 4096;
}

int sign(int x) {
    return (x > 0) - (x < 0);
}

int main() 
{
    stdio_init_all();

    

    i2c_init(i2c1, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);
    
    gpio_init(EN_PIN);
    gpio_set_dir(EN_PIN, GPIO_OUT);
    gpio_put(EN_PIN, 0);

    gpio_init(DIR_PIN);
    gpio_set_dir(DIR_PIN, GPIO_OUT);
    gpio_put(DIR_PIN, 1);

    gpio_init(MS1_PIN);
    gpio_set_dir(MS1_PIN, GPIO_OUT);
    gpio_put(MS1_PIN, 1);

    gpio_init(MS2_PIN);
    gpio_set_dir(MS2_PIN, GPIO_OUT);
    gpio_put(MS2_PIN, 1);

    gpio_init(MS3_PIN);
    gpio_set_dir(MS3_PIN, GPIO_OUT);
    gpio_put(MS3_PIN, 1);

    gpio_init(STEP_PIN);
    gpio_set_dir(STEP_PIN, GPIO_OUT);
    gpio_put(STEP_PIN, 0);

    int raw_angle = 0;
    int u = 0;
    int controller_output = 0;
    int prev_raw_angle = 0;
    int speed_angle = 0;
    stdio_init_all();

    multicore_launch_core1(core1_entry_motor_step);

    while (true) {
        printf("Core 0 is running\n");
        raw_angle = read_angle_from_sensor();
        speed_angle = (raw_angle - prev_raw_angle)/controller_period_us;
        prev_raw_angle = raw_angle;

        if (raw_angle < 0) {
            printf("AS5600 I2C read failed\n");
        } else {
            printf("Raw angle: %d\n", raw_angle);
        }

        if (limit_rise_up_angle < raw_angle && raw_angle < 4096 - limit_rise_up_angle) {
            controller_output = -10000 * sign(speed_angle) * sign(cos(raw_angle * 2 * 3.14159 / 4095));
        }
        else{
            controller_output = P*(raw_angle - 2048) + I*speed_angle + D*(speed_angle - prev_raw_angle);

        }
        //The output of the contoller is between -10000 to 10000, -10000 being the maximum speed in one direction and 10000 being the maximum speed in the other direction. The output of the controller is used to set the step period of the stepper motor. The step period is calculated as follows:
        //max speed. min step period in microseconds: 100
        //min speed. max step period in microseconds: 10000
        step_period_us = 1000;
        if (controller_output < 100 && controller_output > -100) {
            //speed close to zero
            step_period_us = 20000;
        }
        else if (controller_output > 99) {
            step_period_us = 10000 - (controller_output * 9000 / 10000);
            gpio_put(DIR_PIN, 1);
        } else if (controller_output < 0) {
            step_period_us = 10000 + (controller_output * 9000 / 10000);
            gpio_put(DIR_PIN, 0);
        }
        
    
        sleep_us(controller_period_us);
    }

     while (false) {
        int a = 100;
        int b = 200; 
        
        printf("Moving forward\n");
        u = 0;
        gpio_put(DIR_PIN, 1);
        while (u < a) {
            gpio_put(STEP_PIN, 1);
            sleep_us(b);
            gpio_put(STEP_PIN, 0);
            sleep_us(b);
            u++;
        }


        printf("Moving backward\n");
        u = 0;
        gpio_put(DIR_PIN, 0);
        while (u < a) {
            gpio_put(STEP_PIN, 1);
            sleep_us(b);
            gpio_put(STEP_PIN, 0);
            sleep_us(b);
            u++;
        }
    }
}
