/*
 * ap_main.c
 *
 *  Created on: 2026. 10. 16.
 *      Author: rhoblack
 */

#include "ap_main.h"
#include "StopWatch/StopWatch.h"
#include "TimeClock/TimeClock.h"
#include "Display/Display.h"
#include "MotorClock/MotorClock.h"
#include "../driver/lcd/lcd.h"
#include "../driver/fnd/fnd.h"
#include "../driver/button/button.h"
#include "../driver/led/led.h"




enum {TIME_CLOCK_MODE, STOP_WATCH_MODE};

extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim9;

button_t btnMode;

int modeState = TIME_CLOCK_MODE;


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) {
//		fnd_show_number();
		Disp_ISR();
	}
	else if (htim->Instance == TIM4) {
		TimeClock_ISR();
		StopWatch_ISR();
	}
	else if (htim->Instance == TIM9) {
		MotorClock_ISR();
	}
}

void ap_init()
{
	StopWatch_init();
	TimeClock_init();
	Disp_init();
	MotorClock_init();

	button_init(&btnMode, GPIOC, GPIO_PIN_0);

	HAL_TIM_Base_Start_IT(&htim3);
	HAL_TIM_Base_Start_IT(&htim4);
	HAL_TIM_Base_Start_IT(&htim9);
}

void ap_timeClockMode(void)
{
	if (button_getState(&btnMode) == ACT_RELEASE) {
		modeState = STOP_WATCH_MODE;
	}
	TimeClock_task();

	TimeClock_t *pTimeClockTime = TimeClock_getTimeData();
	Disp_setTimeClockTime((timeClockTime_t *)pTimeClockTime);

	MotorClock_setTime(pTimeClockTime->hour, pTimeClockTime->min, pTimeClockTime->sec);

	TimeDate_t *pTimeDate = TimeClock_getDateData();
	Disp_setTimeClockDate((timeClockDate_t *)pTimeDate);

	Disp_setMode(modeState);

}

void ap_stopWatchMode(void)
{
	if (button_getState(&btnMode) == ACT_RELEASE) {
		modeState = TIME_CLOCK_MODE;
	}
	StopWatch_task();

	stopWatch_t *pStopWatchTime = StopWatch_getTimeData(); // stopWatch 시간 data Request 하고 리턴된 시간값이 저장된 주소를 *pStopWatchTime에 저장.
	Disp_setStopWatchTime((stopWatchTime_t *)pStopWatchTime); // stopWatch에서 리턴된 시간값을 Display에 전달. (casting이유 : Datatype을 맞추기 위해서.)
	Disp_setMode(modeState);

	MotorClock_setTime(pStopWatchTime->hour, pStopWatchTime->min, pStopWatchTime->sec);

	stopWatch_state_t stopWatchState = StopWatch_getState();
	Disp_setStopWatchState(stopWatchState);
}

int ap_main(void)
{
	ap_init();
//	Lcd_init();

	while(1) // super loop
	{
		TimeClock_task();

		switch (modeState)
		{
		case TIME_CLOCK_MODE:
			ap_timeClockMode();
			break;
		case STOP_WATCH_MODE:
			ap_stopWatchMode();
			break;
		default:
			break;
		}
	}
	return 0;
}
