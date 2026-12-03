/*
 * Display.c
 *
 *  Created on: 2026. 10. 20.
 *      Author: kccistc
 */


#include "Display.h"
#include "../../driver/fnd/fnd.h"
#include "../../driver/led/led.h"
#include "../../driver/lcd/lcd.h"
#include <stdio.h>
#include <string.h>

enum {TIMECLOCK_MODE, STOPWATCH_MODE};
enum {STOPWATCH_STOP, STOPWATCH_RUN};

extern I2C_HandleTypeDef hi2c1;

stopWatchTime_t *pStopWatchTime;
timeClockTime_t *pTimeClockTime;
timeClockDate_t *pTimeClockDate;

led_t ledTimeClock, ledStopWatch;
led_t ledStopWatchRun, ledStopWatchStop;

void Disp_init(void)
{
	led_init(&ledTimeClock, GPIOB, GPIO_PIN_15);
	led_init(&ledStopWatch, GPIOB, GPIO_PIN_14);
	led_init(&ledStopWatchRun, GPIOB, GPIO_PIN_13);
	led_init(&ledStopWatchStop, GPIOC, GPIO_PIN_4);
	Lcd_init(&hi2c1);
}

void Disp_setMode(int mode)
{
	if (mode == TIMECLOCK_MODE){
		led_on(&ledTimeClock);
		led_off(&ledStopWatch);
		led_off(&ledStopWatchStop);
		led_off(&ledStopWatchRun);
	}
	else {
		led_off(&ledTimeClock);
		led_on(&ledStopWatch);
	}
}

void Disp_setStopWatchTime(stopWatchTime_t *pTime)
{
	pStopWatchTime = pTime;
	Disp_stopWatchTime();
}

void Disp_setTimeClockTime(timeClockTime_t *pTime)
{
	pTimeClockTime = pTime;
	Disp_timeClockTime();
}

void Disp_stopWatchTime(void)
{
	uint16_t num;
	num = ((pStopWatchTime->min % 10) * 1000) + (pStopWatchTime->sec * 10) + ((pStopWatchTime->msec/10)%10);
	fnd_set_num(num);

	if (pStopWatchTime->msec < 50) {
		fnd_set_dp(FND_DIGIT_3, FND_DP_ON);
	}
	else {
		fnd_set_dp(FND_DIGIT_3, FND_DP_OFF);
	}
	fnd_set_dp(FND_DIGIT_1, FND_DP_ON);
	fnd_set_dp(FND_DIGIT_2, FND_DP_OFF);

	char timeStr[30];
	sprintf(timeStr, "TIME:%02d:%02d:%02d", pTimeClockTime->hour, pTimeClockTime->min, pTimeClockTime->sec);
	Lcd_writeStringXY(0, 0, timeStr);

	Disp_StopWatchLcd();
//	char buff[50];
//	sprintf(buff, "S W :%02d:%02d:%02d:%02d", pStopWatchTime->hour, pStopWatchTime->min, pStopWatchTime->sec, pStopWatchTime->msec);
//	Lcd_writeStringXY(1, 0, buff);
}

void Disp_timeClockTime(void)
{
	uint16_t num;
	num = (pTimeClockTime->min * 100) + pTimeClockTime->sec;
	fnd_set_num(num);

	if (pTimeClockTime->msec < 50) {
		fnd_set_dp(FND_DIGIT_2, FND_DP_ON);
	}
	else {
		fnd_set_dp(FND_DIGIT_2, FND_DP_OFF);
	}
	fnd_set_dp(FND_DIGIT_1, FND_DP_OFF);
	fnd_set_dp(FND_DIGIT_3, FND_DP_OFF);

	Disp_timeClockDate();

	char timeStr[30];
	sprintf(timeStr, "TIME:%02d:%02d:%02d", pTimeClockTime->hour, pTimeClockTime->min, pTimeClockTime->sec);
	Lcd_writeStringXY(0, 0, timeStr);

	Disp_dateLcd();
}

void Disp_setStopWatchState(int state)
{
	if (state == STOPWATCH_RUN){
		led_on(&ledStopWatchRun);
		led_off(&ledStopWatchStop);
	}
	else {
		led_off(&ledStopWatchRun);
		led_on(&ledStopWatchStop);
	}
}

void Disp_dateLcd()
{
	char dateStr[30];
	char *strDay[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
	sprintf(dateStr, "20%02d-%02d-%02d [%s]",
			pTimeClockDate->year, pTimeClockDate->month,
			pTimeClockDate->date, strDay[pTimeClockDate->day-1]);
	Lcd_writeStringXY(1, 0, dateStr);
}

void Disp_StopWatchLcd()
{
	char buff[50];
	sprintf(buff, "S W :%02d:%02d:%02d:%02d", pStopWatchTime->hour, pStopWatchTime->min, pStopWatchTime->sec, pStopWatchTime->msec);
	Lcd_writeStringXY(1, 0, buff);
}

//void Disp_LCD(void)
//{
//	char buff[50];
//
//	sprintf(buff, "Time:%02d:%02d:%02d:%02d", pTimeClockTime->hour, pTimeClockTime->min, pTimeClockTime->sec, pTimeClockTime->msec);
//	Lcd_writeStringXY(0, 0, buff);
//
//	sprintf(buff, "S W :%02d:%02d:%02d:%02d", pStopWatchTime->hour, pStopWatchTime->min, pStopWatchTime->sec, pStopWatchTime->msec);
//	Lcd_writeStringXY(1, 0, buff);
//}

void Disp_timeClockDate()
{
	static timeClockDate_t prevDate = {0};

	if (!memcmp(&prevDate, pTimeClockDate, sizeof(timeClockDate_t))) {
		return;
	}
	memcpy(&prevDate, pTimeClockDate, sizeof(timeClockDate_t));

	char dateStr[30];
	char *strDay[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
	sprintf(dateStr, "20%02d-%02d-%02d [%s]",
			pTimeClockDate->year, pTimeClockDate->month,
			pTimeClockDate->date, strDay[pTimeClockDate->day-1]);
	Lcd_writeStringXY(1, 0, dateStr);
}

void Disp_setTimeClockDate(timeClockDate_t *pDate)
{
	pTimeClockDate = pDate;
	Disp_timeClockDate();
}

void Disp_ISR(void)
{
	fnd_show_number();
}
