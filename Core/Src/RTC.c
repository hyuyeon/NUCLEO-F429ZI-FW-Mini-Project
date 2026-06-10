/*
 * RTC.c
 *
 *  Created on: May 14, 2026
 *      Author: 한국전파진흥협회
 */

#include <stdio.h>
#include <stdarg.h>
#include "RTC.h"
#include "uart.h"


void RTC_SetDateTime(void)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    sTime.Hours = 12;
    sTime.Minutes = 0;
    sTime.Seconds = 0;

    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);

    sDate.Year = 26;              // 2026?��
    sDate.Month = RTC_MONTH_MAY;
    sDate.Date = 14;
    sDate.WeekDay = RTC_WEEKDAY_THURSDAY;

    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    Uart3_Printf("Time set: 2026-05-14 12:00:00\r\n");
}

void RTC_PrintDateTime(void)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    Uart3_Printf("20%02d-%02d-%02d %02d:%02d:%02d\r\n",
                 date.Year,
                 date.Month,
                 date.Date,
                 time.Hours,
                 time.Minutes,
                 time.Seconds);
}

void RTC_PrintTime(void)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    Uart3_Printf("Current time: %02d:%02d:%02d\r\n",
                 time.Hours,
                 time.Minutes,
                 time.Seconds);
}


void RTC_SetAlarm(int i_hour, int i_min, int i_sec)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

	HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    RTC_AlarmTypeDef sAlarm = {0};


    int set_sec = time.Seconds + i_sec;
    int set_min = time.Minutes + i_min;
    int set_hour = time.Hours + i_hour;

    sAlarm.AlarmTime.Seconds = set_sec % 60;

    set_min += (set_sec / 60);
    sAlarm.AlarmTime.Minutes = set_min % 60;

    set_hour += (set_min / 60);
    sAlarm.AlarmTime.Hours = set_hour % 24;



    //
    sAlarm.AlarmMask = RTC_ALARMMASK_DATEWEEKDAY;

    sAlarm.AlarmDateWeekDaySel = RTC_ALARMDATEWEEKDAYSEL_DATE;
    sAlarm.AlarmDateWeekDay = 1;

    sAlarm.Alarm = RTC_ALARM_A;

    HAL_RTC_SetAlarm_IT(&hrtc, &sAlarm, RTC_FORMAT_BIN);

    Uart3_Printf("Alarm set: %02d:%02d:%02d\r\n",
    				 sAlarm.AlarmTime.Hours,
					 sAlarm.AlarmTime.Minutes,
					 sAlarm.AlarmTime.Seconds);

}

