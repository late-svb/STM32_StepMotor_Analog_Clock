/*
 * MotorClock.h
 *
 *  Created on: 2026. 10. 23.
 *      Author: kccistc
 */

#ifndef SRC_AP_MOTORCLOCK_MOTORCLOCK_H_
#define SRC_AP_MOTORCLOCK_MOTORCLOCK_H_

#include "../../driver/StepMotor/StepMotor.h"

void MotorClock_init(void);
void MotorClock_ISR(void);
void MotorClock_setTime(uint8_t hour, uint8_t min, uint8_t sec);

#endif /* SRC_AP_MOTORCLOCK_MOTORCLOCK_H_ */
