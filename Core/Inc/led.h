#include "main.h"

#define PWM_PERIOD  10000
#define LED_OFF     0

void TIM9_PWM_Init(uint16_t duty);
void TIM6_Init(uint16_t period_ms);
void LED_System_Exit(void);
