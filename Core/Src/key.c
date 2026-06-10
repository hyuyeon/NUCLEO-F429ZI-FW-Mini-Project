#include "key.h"


void key_init(void){
	  //RCC clock 인가
	  RCC->APB2ENR |= (0x1 << 14); // SYSCFG clock enable

	  //SYSCFG_EXTICR4 → EXTI13에 PC13 연결 (0010 = Port C)
	  SYSCFG->EXTICR[3] &= ~(0xF << 4);   // EXTI13 비트 초기화
	  SYSCFG->EXTICR[3] |=  (0x2 << 4);   // 0010 = PC13 선택


	  //NVIC->ISER[1]의 40 - 32번 비트를 활성화

	  //GPIO 13번 Interrupt mask register (EXTI_IMR) 사용
	  EXTI->IMR |= (0x01<<13);

	  //posedge에서 인터럽트 발생하게 설정
	  EXTI->RTSR |= (0x01<<13);

	  //Pending register (EXTI_PR) 1로 초기화
	  EXTI->PR = (0x01<<13);

	  //NVIC에 인터럽트 추가
	 NVIC->ISER[1] |= ( 1 << (40 & 0x1F));

}
