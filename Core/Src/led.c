#include <stdint.h>
#include <led.h>
//#include "stm32f429xx.h"

/*
 * CubeMX PLL Clock 가정
 *
 * SYSCLK = 180MHz
 * APB1 Timer Clock = 90MHz
 * APB2 Timer Clock = 180MHz
 *
 * PE5 -> TIM9_CH1 PWM
 *
 * TIM9 : PWM 밝기 제어
 * TIM6 : 일정 주기마다 ON/OFF 토글
 */



volatile uint16_t g_duty = 0;
volatile uint8_t led_state = 0;   // 0: OFF, 1: ON

/*
 * TIM9 PWM Init
 *
 * duty: 0 ~ 9999
 *
 * 예)
 * TIM9_PWM_Init(8000);
 * -> 80% 밝기
 */
void TIM9_PWM_Init(uint16_t duty)
{
    if (duty > PWM_PERIOD - 1)
    {
        duty = PWM_PERIOD - 1;
    }

    g_duty = duty;

    /*
     * 1. GPIOE, TIM9 클럭 활성화
     */
    RCC->AHB1ENR |= (0x1 << 4);   // GPIOE clock enable
    RCC->APB2ENR |= (0x1 << 16);  // TIM9 clock enable

    /*
     * 2. PE5 -> Alternate Function mode
     * PE5 MODER[11:10] = 10
     */
    GPIOE->MODER &= ~(0x3 << 10);
    GPIOE->MODER |=  (0x2 << 10);

    /*
     * 3. PE5 -> AF3, TIM9_CH1
     * PE5 AFR[0] bit[23:20]
     */
    GPIOE->AFR[0] &= ~(0xF << 20);
    GPIOE->AFR[0] |=  (0x3 << 20);

    /*
     * 4. PE5 Push-pull
     */
    GPIOE->OTYPER &= ~(0x1 << 5);

    /*
     * 5. PE5 High speed
     */
    GPIOE->OSPEEDR &= ~(0x3 << 10);
    GPIOE->OSPEEDR |=  (0x3 << 10);

    /*
     * 6. PE5 No pull-up / No pull-down
     */
    GPIOE->PUPDR &= ~(0x3 << 10);

    /*
     * 7. TIM9 PWM 설정
     *
     * CubeMX PLL 기준:
     *
     * TIM9는 APB2 Timer
     * APB2 Timer Clock = 180MHz 가정
     *
     * PSC = 180 - 1
     * 180MHz / 180 = 1MHz
     *
     * ARR = 10000 - 1
     * 1MHz / 10000 = 100Hz
     *
     * PWM 주파수 = 100Hz
     */
    TIM9->PSC = 180 - 1;
    TIM9->ARR = PWM_PERIOD - 1;

    /*
     * 8. TIM9_CH1 PWM Mode 1 설정
     *
     * CC1S = 00 : output mode
     * OC1M = 110 : PWM mode 1
     * OC1PE = 1 : preload enable
     */
    TIM9->CCMR1 &= ~((0x3 << 0) | (0x7 << 4));
    TIM9->CCMR1 |=  (0x6 << 4);   // PWM Mode 1
    TIM9->CCMR1 |=  (0x1 << 3);   // OC1PE

    /*
     * 9. Active High
     * CC1P = 0
     */
    TIM9->CCER &= ~(0x1 << 1);

    /*
     * 10. CH1 output enable
     * CC1E = 1
     */
    TIM9->CCER |= (0x1 << 0);

    /*
     * 11. 시작은 ON 상태
     */
    TIM9->CCR1 = g_duty;
    led_state = 1;

    /*
     * 12. ARPE enable
     */
    TIM9->CR1 |= (0x1 << 7);

    /*
     * 13. 강제 업데이트
     */
    TIM9->EGR |= (0x1 << 0);

    /*
     * 14. Timer enable
     */
    TIM9->CR1 |= (0x1 << 0);
}

/*
 * TIM6 Init
 *
 * period_ms: 몇 ms마다 ON/OFF 토글할지
 *
 * 예)
 * TIM6_Init(1000);
 * -> 1초마다 ON/OFF 전환
 */
void TIM6_Init(uint16_t period_ms)
{
    if (period_ms == 0)
    {
        period_ms = 1;
    }

    /*
     * 1. TIM6 클럭 활성화
     */
    RCC->APB1ENR |= (0x1 << 4);   // TIM6 clock enable

    /*
     * 2. TIM6 주기 설정
     *
     * CubeMX PLL 기준:
     *
     * TIM6는 APB1 Timer
     * APB1 Timer Clock = 90MHz 가정
     *
     * PSC = 9000 - 1
     * 90MHz / 9000 = 10kHz
     *
     * 10kHz = 0.1ms마다 CNT 1 증가
     *
     * 1ms = 10 count
     * 따라서 period_ms마다 인터럽트 발생하려면
     *
     * ARR = period_ms * 10 - 1
     *
     * 예)
     * period_ms = 1000
     * ARR = 1000 * 10 - 1 = 9999
     * -> 1초마다 Update Interrupt 발생
     */
    TIM6->PSC = 9000 - 1;
    TIM6->ARR = (period_ms * 10) - 1;

    /*
     * 3. Update interrupt enable
     */
    TIM6->DIER |= (0x1 << 0);

    /*
     * 4. 강제 업데이트
     */
    TIM6->EGR |= (0x1 << 0);

    /*
     * 5. NVIC TIM6 interrupt enable
     */
    NVIC_EnableIRQ(TIM6_DAC_IRQn);

    /*
     * 6. TIM6 counter enable
     */
    TIM6->CR1 |= (0x1 << 0);
}

/*
 * TIM6 Interrupt Handler
 *
 * TIM6 주기마다 LED ON/OFF 상태 전환
 */
void TIM6_DAC_IRQHandler(void)
{
    if (TIM6->SR & (0x1 << 0))
    {
        /*
         * UIF clear
         */
        TIM6->SR &= ~(0x1 << 0);

        if (led_state == 1)
        {
            /*
             * LED OFF
             */
            TIM9->CCR1 = LED_OFF;
            led_state = 0;
        }
        else
        {
            /*
             * LED ON
             */
            TIM9->CCR1 = g_duty;
            led_state = 1;
        }
    }
}

/*
 * System Exit
 *
 * 시스템 종료 시 TIM6, TIM9 정지
 * PE5 PWM 출력도 LOW로 고정
 */
void LED_System_Exit(void)
{
    /*
     * 1. TIM6 정지
     */
    TIM6->DIER &= ~(0x1 << 0);
    TIM6->CR1  &= ~(0x1 << 0);
    TIM6->SR   &= ~(0x1 << 0);

    NVIC_DisableIRQ(TIM6_DAC_IRQn);

    /*
     * 2. TIM9 PWM 정지
     */
    TIM9->CCR1 = 0;
    TIM9->CCER &= ~(0x1 << 0);
    TIM9->CR1  &= ~(0x1 << 0);

    /*
     * 3. 상태 변수 초기화
     */
    g_duty = 0;
    led_state = 0;

    /*
     * 4. PE5를 GPIO Output LOW로 변경
     */
    GPIOE->MODER &= ~(0x3 << 10);
    GPIOE->MODER |=  (0x1 << 10);

    GPIOE->BSRR = (0x1 << (5 + 16));

    /*
     * 5. TIM 클럭 disable
     */
    RCC->APB2ENR &= ~(0x1 << 16);  // TIM9 clock disable
    RCC->APB1ENR &= ~(0x1 << 4);   // TIM6 clock disable
}

