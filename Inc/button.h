#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include "stm32f103xb.h"

typedef enum {
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_SHORT_PRESS,
    BUTTON_EVENT_LONG_PRESS
} ButtonEvent_t;

void Button_Init(void);
ButtonEvent_t Button_Poll(void);

#endif // BUTTON_H