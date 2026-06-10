/*
 * RTC.h
 *
 *  Created on: May 14, 2026
 *      Author: 한국전파진흥협회
 */

#ifndef SRC_RTC_H_
#define SRC_RTC_H_

#include "main.h"

extern RTC_HandleTypeDef hrtc;

void RTC_SetDateTime(void);
void RTC_PrintDateTime(void);
void RTC_PrintTime(void);
void RTC_SetAlarm(int i_hour, int i_min, int i_sec);

#endif /* SRC_RTC_H_ */
