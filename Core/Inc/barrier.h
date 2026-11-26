/*
 * barrier.h
 *
 *  Created on: 29 paź 2026
 *      Author: wojus
 */

#ifndef SOFT_TIMER_H_
#define SOFT_TIMER_H_

#include "main.h"
/**PWM pulse widths in microsecond for closed and open barrier8*/
#define BARRIER_CLOSED_PULSE 1000
#define BARRIER_OPEN_PULSE 2000

/**delay between single servo movement steps*/
#define BARRIER_STEP_DELAY_MS 15

/**Function initializing the barrier servo PWM timer, setting initial closed postition and generating the PWM,
 * recieves pointer to TIM_HandleTYpeDef and PWM channel number
 */
void Barrier_Init(TIM_HandleTypeDef *htim, uint32_t Channel);

/**
 * Function starting opening sequence of the barrier servo*/
void Barrier_StartOpening(void);

/**
 * Function starting a closing sequence of the barrier servo */
void Barrier_StartClosing(void);

/**
 * Function updating the servo PWM duty cycle step-by-step during movement.
 * Should be called periodically in the main loop
 */
void Barrier_Update(void);

/**
 * Function checking whether the barrier is currently in the closed position.
 * returns true if barrier is closed or false otherwise
 */
uint8_t Barrier_IsClosed(void);

#endif
