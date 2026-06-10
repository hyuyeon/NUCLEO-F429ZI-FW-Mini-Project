//AHB1ENR, MODER, OTYPER 를 각각 초기화 해준다
//LD1, LD2, LD3 한 꺼번에 초기화
#include <device.h>

void LED_Init(void){
	RCC->AHB1ENR |= (1U << 1);
	GPIOB->MODER = (GPIOB->MODER & (~((0x3U)| (0x3U << 14)| (0x3U << 28)))) | ((0x1U) | (0x1U <<14) | (0x1U << 28));
	GPIOB -> OTYPER &= ~( (0x1U) | (0x1U <<7) | (0x1U << 14));
}


void KEY_Init()
{
	RCC->AHB1ENR |= (1<<3);
	GPIOC->PUPDR &= ~(3<<(13*2));
	GPIOC->MODER &= ~(3<<(13*2));
	GPIOC->MODER |= (0<<(13*2));

}
