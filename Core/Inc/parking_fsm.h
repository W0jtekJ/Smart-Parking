/*
 * parking_fsm.h
 *
 *  Created on: 3 gru 2026
 *      Author: wojus
 */

#ifndef INC_PARKING_FSM_H_
#define INC_PARKING_FSM_H_

#include <stdint.h>
#include "parking_manager.h"

/**
 *  Operational states of the smart parking barrier controller.
 */

typedef enum {
	FSM_STATE_IDLE = 0,
	FSM_STATE_ENTRY_OPENING,
	FSM_STATE_EXIT_OPENING,
	FSM_STATE_EXIT_WAIT_VEHICLE,
	FSM_STATE_VEHICLE_PASSING,
	FSM_STATE_CLOSING
} ParkingFSM_State_t;

/**
 *  Initializing the parking FSM, sets initial LED states, and closes the barrier.
 */
void ParkingFSM_Init(void);

/**
 * Executes one non-blocking step of the parking state machine.
 * recieves pm current_minutes Current simulated parking time in total minute and
 * distance_cm Current ultrasonic sensor reading in centimeters and sending out Pointer to receipt structure updated with live preview or final exit fee.
 */
void ParkingFSM_Update(uint32_t current_minutes, uint32_t distance_cm, ParkingReceipt_t *out_receipt);

/**
 * Returns the currently selected parking slot index
 */
uint8_t ParkingFSM_GetSelectedSlot(void);

/**
 * Returns the current state of the parking FSM.
 */
ParkingFSM_State_t ParkingFSM_GetState(void);


#endif /* INC_PARKING_FSM_H_ */
