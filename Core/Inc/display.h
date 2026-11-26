/*
 * display.h
 *
 *  Created on: 9 lis 2026
 *      Author: wojus
 */

#ifndef DISPLAY_H_
#define DISPLAY_H_

#include <stdint.h>
#include <stdbool.h>
#include "virtual_clock.h"
#include "parking_manager.h"
/**Performs a hardware reset of the I2C1 peripherial and initializes OLED display*/
void Display_Init(void);

/**Refreshes the OLED with virtual time, ultrasonic reading, if the barrier is closed, free slots,
 * total slots and the lates parking fee
 * function recieves true or false if the barrier is closes, structure containing time nad tariff,
 * number of free and total slots and pointer to the receipt structure
 * returns none
 */
void Display_Update(uint32_t distance_cm,
                    bool is_closed,
                    VirtualClock_t clock_time,
                    uint8_t free_slots,
                    uint8_t total_slots,
                    const ParkingReceipt_t *last_receipt);

#endif /* INC_DISPLAY_H_ */
