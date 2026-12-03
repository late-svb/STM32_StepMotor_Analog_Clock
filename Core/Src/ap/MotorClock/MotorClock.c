/*
 * MotorClock.c
 *
 *  Created on: 2026. 10. 23.
 *      Author: kccistc
 */

#include "MotorClock.h"

#define NEEDLE_STEPS_PER_REV	4096

static stepMotor_pin_t stepMotorPinSec = {
		.port = {GPIOA, GPIOA, GPIOA, GPIOB},
		.pin = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_4, GPIO_PIN_0}
};

stepMotor_t static motor_sec = {
		.pin = &stepMotorPinSec,
		.stepCounter = 0
};

static stepMotor_pin_t stepMotorPinMin = {
		.port = {GPIOC, GPIOC, GPIOC, GPIOC},
		.pin = {GPIO_PIN_9, GPIO_PIN_8, GPIO_PIN_6, GPIO_PIN_5}
};

stepMotor_t static motor_min = {
		.pin = &stepMotorPinMin,
		.stepCounter = 0
};

static stepMotor_pin_t stepMotorPinHour = {
		.port = {GPIOC, GPIOC, GPIOC, GPIOD},
		.pin = {GPIO_PIN_10, GPIO_PIN_11, GPIO_PIN_12, GPIO_PIN_2}
};

stepMotor_t static motor_hour = {
		.pin = &stepMotorPinHour,
		.stepCounter = 0
};
typedef struct {
    stepMotor_t *motor; // 이 바늘이 돌릴 모터를 가르키는 역할
    stepMotor_dir_t dir; // 시계 방향으로 만들기 위함
    uint16_t cur; // 현재 바늘이 가르키고 있는 상태
    volatile uint16_t target; // watch, stopwatch에서 실제로 돌고있는 시간
} ClockNeedle_t;

static ClockNeedle_t needle_sec = {
    .motor = &motor_sec, .dir = STEP_MOTOR_DIR_CW
};

static ClockNeedle_t needle_min = {
    .motor = &motor_min, .dir = STEP_MOTOR_DIR_CCW
};

static ClockNeedle_t needle_hour = {
    .motor = &motor_hour, .dir = STEP_MOTOR_DIR_CCW
};

void MotorClock_init(void)
{
	needle_sec.cur = 0;
	needle_sec.target = 0;
	needle_min.cur = 0;
	needle_min.target = 0;
	needle_hour.cur = 0;
	needle_hour.target = 0;
}

static void MotorClock_moveNeedle(ClockNeedle_t *needle)
{
	if (needle->cur == needle->target) {
		return;
	}

	StepMotor_stepPhase(needle->motor, needle->dir);

	needle->cur++;

	if (needle->cur >= NEEDLE_STEPS_PER_REV) {
		needle->cur = 0;
	}
}

void MotorClock_ISR(void)
{
	MotorClock_moveNeedle(&needle_sec);
	MotorClock_moveNeedle(&needle_min);
	MotorClock_moveNeedle(&needle_hour);
}

void MotorClock_setTime(uint8_t hour, uint8_t min, uint8_t sec)
{
	needle_sec.target = (uint32_t)sec * NEEDLE_STEPS_PER_REV / 60;
	needle_min.target = (uint32_t)min * NEEDLE_STEPS_PER_REV / 60;
	needle_hour.target = ((uint32_t)hour%12) * NEEDLE_STEPS_PER_REV / 12;
}
