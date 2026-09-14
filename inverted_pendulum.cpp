#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/uart.h"
#include "stdio.h"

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

    int sens_addr = 0x36;
    int u = 0;
    stdio_init_all();

    while (true) {

        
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
        
    }
}
