#include "main.h"

#define LCD_ADDR (0x27 << 1) // i2c 주소 (HAL은 8bit로 주소를 받기 때문에 shift)
#define PIN_RS    (1 << 0) // RS핀 0=명령, 1=데이터
#define PIN_EN    (1 << 2) // rising edge에 데이터 래치
#define BACKLIGHT (1 << 3) // 백라이트 on/off

#define LCD_DELAY_MS 5 // 전송 후 대기시간

void I2C_Scan();
HAL_StatusTypeDef LCD_SendInternal(uint8_t lcd_addr, uint8_t data, uint8_t flags);
void LCD_SendCommand(uint8_t lcd_addr, uint8_t cmd);
void LCD_SendData(uint8_t lcd_addr, uint8_t data);
void LCD_Init(uint8_t lcd_addr);
void LCD_SendString(uint8_t lcd_addr, char *str);
void init();
void Display(char mode);
