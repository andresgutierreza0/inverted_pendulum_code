#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/uart.h"
#include "stdio.h"
#include "pico/multicore.h"
#include "hardware/i2c.h"

#include <stdio.h>
#include <atomic>
#include <cstdint>

#define I2C_PORT i2c1
#define SENSOR_ADDR 0x36
#define SDA_PIN 10
#define SCL_PIN 11
#define REG_RAW_ANGLE_1 0x0C

std::atomic<std::uint32_t> step_period_us{1000};

void core1_entry_motor_step() {
    while (1) {
        printf("Core 1 is running\n");
        printf("Step period: %d us\n", step_period_us.load());
        sleep_ms(step_period_us.load());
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

    return ((raw_angle[0] & 0x0F) << 8) | raw_angle[1];
}

int main() 
{
    stdio_init_all();

    const uint EN_PIN = 1;
    const uint MS1_PIN = 2;
    const uint MS2_PIN = 3;
    const uint MS3_PIN = 4;
    const uint STEP_PIN = 7;
    const uint DIR_PIN = 8;
    const uint I2C_SDA_PIN = 10;
    const uint I2C_SCL_PIN = 11;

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
    stdio_init_all();

    multicore_launch_core1(core1_entry_motor_step);
    
    while (true) {
        printf("Core 0 is running\n");
        raw_angle = read_angle_from_sensor();
        if (raw_angle < 0) {
            printf("AS5600 I2C read failed\n");
        } else {
            printf("Raw angle: %d\n", raw_angle);
        }
        step_period_us = 1000;
        sleep_ms(100);
    }

    while (false) {

        
        printf("Moving forward\n");
        u = 0;
        gpio_put(DIR_PIN, 1);
        while (u < 20) {
            gpio_put(STEP_PIN, 1);
            sleep_us(2000);
            gpio_put(STEP_PIN, 0);
            sleep_us(2000);
            u++;
            
        }


        printf("Moving backward\n");
        u = 0;
        gpio_put(DIR_PIN, 0);
        while (u < 20) {
            gpio_put(STEP_PIN, 1);
            sleep_us(2000);
            gpio_put(STEP_PIN, 0);
            sleep_us(2000);
            u++;
        }
        if (step_period_us >2000) {
            step_period_us = 0;
        }
        step_period_us += 1;
    }
}
