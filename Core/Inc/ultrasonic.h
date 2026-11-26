/*
 * ultrasonic.h
 *
 *  Created on: 2 lis 2026
 *      Author: wojus
 */

#ifndef INC_ULTRASONIC_H_
#define INC_ULTRASONIC_H_

#include "stm32f0xx_hal.h"

/**Struct representing the ultrasonic sensor instance and its configuration*/
typedef struct {
    TIM_HandleTypeDef *htim;
    GPIO_TypeDef *trig_port;
    uint16_t trig_pin;
    GPIO_TypeDef *echo_port;
    uint16_t echo_pin;

    uint32_t last_measurement_time;
    uint32_t distance_cm;
} Ultrasonic_t;

/**
 * Function initializing ultrasonic sensor structure with timer and GPIO pin assignments,
 * starting the base timer used for echo pulse measurement. Receives pointer to Ultrasonic_t handle,
 * pointer to TIM_HandleTypeDef, TRIG port, TRIG pin, and ECHO port, ECHO pin
 */
void Ultrasonic_Init(Ultrasonic_t *dev, TIM_HandleTypeDef *htim,
                     GPIO_TypeDef *trig_port, uint16_t trig_pin,
                     GPIO_TypeDef *echo_port, uint16_t echo_pin);

/**
 * Function triggering distance measurements at fixed intervals and calculating
 * the distance in cm from the echo pulse duration. Should be called in the main loop;
 * receives pointer to Ultrasonic_t handle
 */
void Ultrasonic_Update(Ultrasonic_t *dev);

/**
 * Function retrieving the latest measured distance from the ultrasonic sensor structure.
 * Receives pointer to Ultrasonic_t handle, returns distance in centimeters
 */
uint32_t Ultrasonic_GetDistance(Ultrasonic_t *dev);

#endif /* INC_ULTRASONIC_H_ */
