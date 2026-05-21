#include <stdio.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#define LED_PIN       2
#define BUTTON_PIN    0

#define PWM_MODE      LEDC_LOW_SPEED_MODE
#define PWM_TIMER     LEDC_TIMER_0
#define PWM_CHANNEL   LEDC_CHANNEL_0
#define PWM_RES       LEDC_TIMER_10_BIT
#define PWM_FREQ      5000
#define MAX_DUTY      1023

 bool button_pressed = false;
volatile int64_t stop_time = 0;
int start_time = 0;

 void IRAM_ATTR button_isr(void *arg)
{
    stop_time = esp_timer_get_time();
    button_pressed = true;
}

void app_main(void)
{
    ledc_timer_config_t ledc_timer = {
        .speed_mode = PWM_MODE,
        .timer_num = PWM_TIMER,
        .duty_resolution = PWM_RES,
        .freq_hz = PWM_FREQ,
        .clk_cfg = LEDC_AUTO_CLK
    };

    ledc_channel_config_t ledc_channel = {
        .speed_mode = PWM_MODE,
        .channel = PWM_CHANNEL,
        .timer_sel = PWM_TIMER,
        .gpio_num = LED_PIN,
        .duty = 0,
        .hpoint = 0
    };

    gpio_config_t button = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };

    ledc_timer_config(&ledc_timer);
    ledc_channel_config(&ledc_channel);

    gpio_config(&button);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr, NULL);

    while (1)
    {
        button_pressed = false;

        printf("Wachten...\n");
        vTaskDelay(pdMS_TO_TICKS(2000));

        printf("LED aan! Druk op de knop.\n");

        ledc_set_duty(PWM_MODE, PWM_CHANNEL, MAX_DUTY);
        ledc_update_duty(PWM_MODE, PWM_CHANNEL);

        start_time = esp_timer_get_time();

        while (!button_pressed)
        {
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        ledc_set_duty(PWM_MODE, PWM_CHANNEL, 0);
        ledc_update_duty(PWM_MODE, PWM_CHANNEL);

        printf("Reactietijd: %lld ms\n", (stop_time - start_time) / 1000);

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}