/* USER CODE BEGIN 0 */
#include <stdio.h>
#include <stdarg.h>
#include "uart.h"

void Uart3_Init(){

	// GPIOD clock enable
	    RCC->AHB1ENR |= (1U << 3);

	    // USART3 clock enable
	    RCC->APB1ENR |= (1U << 18);

	    // PD8, PD9 alternate function mode
	    GPIOD->MODER &= ~((0x3U << (8 * 2)) | (0x3U << (9 * 2)));
	    GPIOD->MODER |=  ((0x2U << (8 * 2)) | (0x2U << (9 * 2)));

	    // PD8, PD9 AF7 = USART3
	    GPIOD->AFR[1] &= ~((0xFU << 0) | (0xFU << 4));
	    GPIOD->AFR[1] |=  ((0x7U << 0) | (0x7U << 4));

	    // USART disable before config
	    USART3->CR1 &= ~(1U << 13);

	    // Baud rate
	    USART3->BRR = 0x16D;   // PCLK1=42MHz 기준 115200bps 근처

	    // 8 data bits, no parity, 1 stop bit
	    USART3->CR1 &= ~(1U << 12);          // M = 0, 8-bit
	    USART3->CR1 &= ~(1U << 10);          // PCE = 0, no parity
	    USART3->CR2 &= ~(0x3U << 12);        // STOP = 00, 1 stop bit

	    // RX, TX enable
	    USART3->CR1 |= (1U << 2);            // RE
	    USART3->CR1 |= (1U << 3);            // TE

	    // RX interrupt enable
	    USART3->CR1 |= (1U << 5);            // RXNEIE

	    // NVIC USART3 interrupt enable
	    NVIC->ISER[1] |= (1U << 7);          // USART3_IRQn = 39

	    // USART enable
	    USART3->CR1 |= (1U << 13);           // UE
}

void UART3_Send_Byte(char ch){
  if (ch=='\n'){                        // new line인 경우  '\n'을 추가전송
      USART3->DR = 0x0d;
      while (((USART3->SR >> 7)&0x1)==0);
  }
  USART3->DR = ch;
  while (((USART3->SR >> 7)&0x1)==0);    // wait TXE
}

void UART3_Send_String(char* p){
    while (*p){
        UART3_Send_Byte(*p++);            // 널문자 전까지 출력
    }
}

void Uart3_Printf(char *fmt,...)
{
  va_list ap;
  char string[256];

  va_start(ap,fmt);
  vsprintf(string,fmt,ap);
  va_end(ap);
  UART3_Send_String(string);
}

void Uart3_Echo_Back(void){
	char ch;
	while(1){
		if((USART3 -> SR >> 5) & 0x1){
			ch = USART3 -> DR;
			if(ch == '\r') {
				UART3_Send_Byte('\n');
			}else{
				UART3_Send_Byte(ch);
			}

			return;
		}
	}
}
