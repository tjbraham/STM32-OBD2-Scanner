#include "button.h"
#include "systick.h"

#define DEBOUNCE_DELAY_MS  50U   // Debounce delay in milliseconds
#define LONG_PRESS_MS      3000U // Hold time for long-press action

void Button_Init(void) {
    // enable clock for GPIOB
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    // clear MODE12 and CNF12 bits for PB12
    GPIOB->CRH &= ~(GPIO_CRH_MODE12 | GPIO_CRH_CNF12);

    // config PB12 as input with pull up / pull down (CNF12 = 10, MODE12 = 00)
    GPIOB->CRH |= GPIO_CRH_CNF12_1; // CNF12 = 10 (input with pull-up/pull-down)

    // enable internal pull-up resistor for PB12 (set ODR12 to 1)
    GPIOB->ODR |= GPIO_ODR_ODR12;
}

ButtonEvent_t Button_Poll(void) {
    static uint8_t  last_raw_state     = 0U; // Assume button is not pressed initially (pull-up)
    static uint8_t  stable_state       = 0U;
    static uint32_t last_debounce_time = 0U; // Last time the button was debounced
    static uint32_t press_start_time   = 0U; // Timestamp when button became stably pressed
    static uint8_t  long_press_fired   = 0U; // Prevents short press on release after a long press

    uint32_t now = SysTick_GetMs();

    // active low: 0v on PB12 means button is pressed (1)
    uint8_t raw_state = ((GPIOB->IDR & GPIO_IDR_IDR12) == 0U) ? 1U : 0U;

    // reset debounce timer when raw pin reading changes
    if (raw_state != last_raw_state) {
        last_debounce_time = now;
        last_raw_state = raw_state;
    }

    // only update stable state if the raw state has been stable for at least 50 ms
    if ((now - last_debounce_time) >= DEBOUNCE_DELAY_MS) {
        if (raw_state != stable_state) {
            stable_state = raw_state;

            if (stable_state == 1U) {
                // Button just pressed: start the hold timer, don't fire yet
                press_start_time = now;
                long_press_fired = 0U;
            } else {
                // Button just released: fire short press only if long press didn't already trigger
                if (!long_press_fired) {
                    return BUTTON_EVENT_SHORT_PRESS;
                }
            }
        }
    }

    // While stably held, fire long press once at 3 seconds
    if (stable_state == 1U && !long_press_fired && (now - press_start_time) >= LONG_PRESS_MS) {
        long_press_fired = 1U;
        return BUTTON_EVENT_LONG_PRESS;
    }

    return BUTTON_EVENT_NONE;
}