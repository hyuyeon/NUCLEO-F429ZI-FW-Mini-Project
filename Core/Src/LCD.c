#include <stdio.h>
#include <string.h>
#include "LCD.h"

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart3;

void I2C_Scan() { // 통신할 디바이스를 찾아서 그 주소를 먼저 보내줘야하기 때문에 사용
    char info[] = "Scanning I2C bus...\r\n";
    HAL_UART_Transmit(&huart3, (uint8_t*)info, strlen(info), HAL_MAX_DELAY); // F429ZI는 huart3 사용

    HAL_StatusTypeDef res;
    for(uint16_t i = 0; i < 128; i++) {
        res = HAL_I2C_IsDeviceReady(&hi2c1, i << 1, 1, 10);
        if(res == HAL_OK) { // 주소 찾았을때
            char msg[64];
            sprintf(msg, "0x%02X found!\r\n", i);
            HAL_UART_Transmit(&huart3, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
        }
    }
    HAL_UART_Transmit(&huart3, (uint8_t*)"Scan Done.\r\n", 12, HAL_MAX_DELAY);
}

HAL_StatusTypeDef LCD_SendInternal(uint8_t lcd_addr, uint8_t data, uint8_t flags) { // flag : PIN_RS
    uint8_t up = (data & 0xF0) | flags | BACKLIGHT; //상위 비트
    uint8_t lo = ((data << 4) & 0xF0) | flags | BACKLIGHT; // 하위비트

    uint8_t data_arr[4];
    data_arr[0] = up | PIN_EN;
    data_arr[1] = up;
    data_arr[2] = lo | PIN_EN;
    data_arr[3] = lo;

    HAL_StatusTypeDef res = HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, data_arr, sizeof(data_arr), HAL_MAX_DELAY);
    HAL_Delay(LCD_DELAY_MS);
    return res;
}

void LCD_SendCommand(uint8_t lcd_addr, uint8_t cmd) {
    LCD_SendInternal(lcd_addr, cmd, 0); // RS=0 -> 명령 레지스터
}

void LCD_SendData(uint8_t lcd_addr, uint8_t data) {
    LCD_SendInternal(lcd_addr, data, PIN_RS); // RS=1 -> 데이터 레지스터
}

void LCD_Init(uint8_t lcd_addr) {

    LCD_SendCommand(lcd_addr, 0x33);
    LCD_SendCommand(lcd_addr, 0x32);
    LCD_SendCommand(lcd_addr, 0x28);
    LCD_SendCommand(lcd_addr, 0x0C);
    LCD_SendCommand(lcd_addr, 0x01);
}

void LCD_SendString(uint8_t lcd_addr, char *str) {
    while(*str) {
        LCD_SendData(lcd_addr, (uint8_t)(*str));
        str++;
    }
}

void init() {
    I2C_Scan();
    LCD_Init(LCD_ADDR);

    LCD_SendCommand(LCD_ADDR, 0x80);
    LCD_SendString(LCD_ADDR, "Press");

    LCD_SendCommand(LCD_ADDR, 0xC0);
    LCD_SendString(LCD_ADDR, "Button");
}

void Display(char mode){
	LCD_SendCommand(LCD_ADDR, 0x80); // 1번째 줄

	if(mode == '1'){
		LCD_SendString(LCD_ADDR, "Mode: Normal   ");
	} else if(mode == '2'){
	    LCD_SendString(LCD_ADDR, "Mode: Heavy    ");
	} else if(mode == '3'){
	    LCD_SendString(LCD_ADDR, "Mode: DRY      ");
	} else {
	    LCD_SendString(LCD_ADDR, "Mode: None     ");
	}
	LCD_SendCommand(LCD_ADDR, 0xC0); // 2번째 줄
	LCD_SendString(LCD_ADDR, "1.NM 2.HVY 3.DRY   ");
}


