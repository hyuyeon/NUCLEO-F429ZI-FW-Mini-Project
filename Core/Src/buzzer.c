#include "buzzer.h"
//#include "stm32f429xx.h"

/*
 * CubeMX PLL Clock 가정
 *
 * SYSCLK = 180MHz
 * APB1 Timer Clock = 90MHz
 *
 * TIM7 tick = 1us
 */

#define APB1_TIMER_CLK_HZ   90000000UL
#define TIM7_TICK_HZ        1000000UL
#define TIM7_PSC_VALUE      ((APB1_TIMER_CLK_HZ / TIM7_TICK_HZ) - 1)

typedef struct
{
    uint32_t freq_hz;
    uint32_t duration_ms;
} Tone_t;

/*
 * 완료음: 높은 도 - 높은 미 - 높은 솔 - 더 높은 도
 * C6 - E6 - G6 - C7
 */
static const Tone_t exit_melody[] =
{
    {1047, 150},
    {1319, 150},
    {1568, 150},
    {2093, 250},
};

#define EXIT_MELODY_LEN  (sizeof(exit_melody) / sizeof(exit_melody[0]))

volatile uint8_t buzzer_busy = 0;
volatile uint8_t melody_playing = 0;

static volatile uint8_t melody_index = 0;
static volatile uint32_t buzzer_toggle_count = 0;
static volatile uint32_t buzzer_target_toggle_count = 0;

/* 내부 함수 */
static void Buzzer_StartTone_Force(uint32_t freq_hz, uint32_t duration_ms);

/* =========================
 * Buzzer GPIO Init
 * PC0 -> GPIO Output
 * ========================= */
void Buzzer_GPIO_Init(void)
{
    // GPIOC clock enable
    RCC->AHB1ENR |= (0x1 << 2);

    // PC0 Output mode: 01
    GPIOC->MODER &= ~(0x3 << (0 * 2));
    GPIOC->MODER |=  (0x1 << (0 * 2));

    // PC0 Push-pull
    GPIOC->OTYPER &= ~(0x1 << 0);

    // PC0 No pull-up / No pull-down
    GPIOC->PUPDR &= ~(0x3 << (0 * 2));

    // PC0 LOW
    GPIOC->BSRR = (0x1 << (0 + 16));
}

/* =========================
 * TIM7 Buzzer Init
 * TIM7 tick = 1us
 * ========================= */
void TIM7_Buzzer_Init(void)
{
    // TIM7 clock enable
    RCC->APB1ENR |= (0x1 << 5);

    /*
     * APB1 Timer Clock = 90MHz
     * PSC = 90 - 1
     * 90MHz / 90 = 1MHz
     * TIM7 tick = 1us
     */
    TIM7->PSC = TIM7_PSC_VALUE;

    // 초기 ARR
    TIM7->ARR = 1000 - 1;

    // Update interrupt enable
    TIM7->DIER |= (0x1 << 0);

    // Update event
    TIM7->EGR |= (0x1 << 0);

    // UIF clear
    TIM7->SR &= ~(0x1 << 0);

    // NVIC TIM7 interrupt enable
    NVIC_EnableIRQ(TIM7_IRQn);

    // 처음에는 TIM7 정지
    TIM7->CR1 &= ~(0x1 << 0);
}

/* =========================
 * Buzzer Stop
 * ========================= */
void Buzzer_Stop(void)
{
    // TIM7 stop
    TIM7->CR1 &= ~(0x1 << 0);

    // TIM7 update flag clear
    TIM7->SR &= ~(0x1 << 0);

    // PC0 LOW
    GPIOC->BSRR = (0x1 << (0 + 16));

    buzzer_busy = 0;
    buzzer_toggle_count = 0;
    buzzer_target_toggle_count = 0;
}

/* =========================
 * 내부용 Tone Start
 *
 * 재생 중 여부와 상관없이 새 음 시작
 * 멜로디에서 다음 음으로 넘어갈 때 사용
 * ========================= */
static void Buzzer_StartTone_Force(uint32_t freq_hz, uint32_t duration_ms)
{
    uint32_t half_period_us;

    if (freq_hz == 0 || duration_ms == 0)
    {
        Buzzer_Stop();
        return;
    }

    // 실습용 주파수 제한
    if (freq_hz < 50)
    {
        freq_hz = 50;
    }

    if (freq_hz > 5000)
    {
        freq_hz = 5000;
    }

    /*
     * TIM7 tick = 1us
     *
     * 예: 1000Hz
     * 전체 주기 = 1000us
     * 반주기 = 500us
     */
    half_period_us = 1000000UL / (freq_hz * 2UL);

    if (half_period_us == 0)
    {
        half_period_us = 1;
    }

    // TIM7 정지 후 설정
    TIM7->CR1 &= ~(0x1 << 0);

    // 반주기마다 interrupt
    TIM7->ARR = half_period_us - 1;
    TIM7->CNT = 0;

    /*
     * duration_ms 동안 필요한 toggle 횟수
     *
     * 1초 동안 toggle 수 = freq_hz * 2
     * duration_ms 동안 toggle 수 = freq_hz * 2 * duration_ms / 1000
     */
    buzzer_toggle_count = 0;
    buzzer_target_toggle_count = (freq_hz * 2UL * duration_ms) / 1000UL;

    if (buzzer_target_toggle_count == 0)
    {
        buzzer_target_toggle_count = 1;
    }

    // 설정 반영
    TIM7->EGR |= (0x1 << 0);

    // EGR로 생긴 UIF clear
    TIM7->SR &= ~(0x1 << 0);

    buzzer_busy = 1;

    // TIM7 start
    TIM7->CR1 |= (0x1 << 0);
}

/* =========================
 * 외부 호출용 단일 음 출력
 *
 * 이미 재생 중이면 무시
 * 반복 호출 지지직 방지
 * ========================= */
void Buzzer_Play_ms(uint32_t freq_hz, uint32_t duration_ms)
{
    if (buzzer_busy || melody_playing)
    {
        return;
    }

    Buzzer_StartTone_Force(freq_hz, duration_ms);
}

/* =========================
 * 종료음 시작
 *
 * non-blocking
 * 호출 후 바로 리턴
 * ========================= */
void Buzzer_StartExitMelody(void)
{
    if (buzzer_busy || melody_playing)
    {
        return;
    }

    melody_playing = 1;
    melody_index = 0;

    Buzzer_StartTone_Force(exit_melody[0].freq_hz,
                           exit_melody[0].duration_ms);
}

/* =========================
 * TIM7 IRQ 내부 처리 함수
 *
 * stm32f4xx_it.c의 TIM7_IRQHandler에서 호출
 * ========================= */
void TIM7_Buzzer_IRQHandler(void)
{
    if (TIM7->SR & (0x1 << 0))
    {
        // UIF clear
        TIM7->SR &= ~(0x1 << 0);

        if (buzzer_busy)
        {
            // PC0 toggle
            GPIOC->ODR ^= (0x1 << 0);

            buzzer_toggle_count++;

            if (buzzer_toggle_count >= buzzer_target_toggle_count)
            {
                // 현재 음 종료
                TIM7->CR1 &= ~(0x1 << 0);
                GPIOC->BSRR = (0x1 << (0 + 16));

                buzzer_busy = 0;
                buzzer_toggle_count = 0;
                buzzer_target_toggle_count = 0;

                /*
                 * 멜로디 재생 중이면 다음 음으로 이동
                 */
                if (melody_playing)
                {
                    melody_index++;

                    if (melody_index < EXIT_MELODY_LEN)
                    {
                        Buzzer_StartTone_Force(exit_melody[melody_index].freq_hz,
                                               exit_melody[melody_index].duration_ms);
                    }
                    else
                    {
                        melody_playing = 0;
                        Buzzer_Stop();
                    }
                }
            }
        }
        else
        {
            GPIOC->BSRR = (0x1 << (0 + 16));
        }
    }
}

/* =========================
 * System Exit
 *
 * 종료음 non-blocking 시작
 * ========================= */
void System_Exit(void)
{
    /*
     * 여기서 다른 종료 처리 가능
     * 예: LED 끄기, 모터 정지, 상태 변수 변경 등
     */

    Buzzer_StartExitMelody();
}

/* =========================
 * Buzzer DeInit
 *
 * 완전히 TIM7 clock까지 끔
 * 다시 쓰려면 TIM7_Buzzer_Init() 재호출 필요
 * ========================= */
void Buzzer_DeInit(void)
{
    Buzzer_Stop();

    TIM7->DIER &= ~(0x1 << 0);
    NVIC_DisableIRQ(TIM7_IRQn);

    TIM7->CR1 &= ~(0x1 << 0);
    TIM7->SR  &= ~(0x1 << 0);

    GPIOC->BSRR = (0x1 << (0 + 16));

    RCC->APB1ENR &= ~(0x1 << 5);
}
