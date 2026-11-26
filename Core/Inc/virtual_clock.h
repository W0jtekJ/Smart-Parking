/*
 * virtual_clock.h
 *
 *  Created on: 19 lis 2026
 *      Author: wojus
 */

#ifndef INC_VIRTUAL_CLOCK_H_
#define INC_VIRTUAL_CLOCK_H_

#include <stdint.h>
#include <stdbool.h>

#define VCLOCK_MS_PER_VIRTUAL_MIN   200U /**time scale conversion(1 real second = 5 virtual minutes)*/
#define VCLOCK_MINS_PER_DAY         1440U

/**Day tariff start and end hours*/
#define DAY_TARIFF_START_HOUR       6U
#define DAY_TARIFF_END_HOUR         22U

/**Struct representing state of virtual clock*/
typedef struct {
    uint8_t  hours;
    uint8_t  minutes;
    uint32_t total_minutes;
    bool     is_day_tariff;
} VirtualClock_t;

/**
 *function initializing the virtual clock with given starting hour,
 *taking 2 arguments: initial hour and initial minute, return none
 */
void VClock_Init(uint8_t start_hour, uint8_t start_minute);


 /**Function updating virtual clock based on sysTick, should be called in the main loop*/
void VClock_Update(void);

/**Function retrieving the current virtual clock state, returning VirtualClock_t structure*/
VirtualClock_t VClock_GetTime(void);

/**function checking if a given minute of the day is at the day tariff,
 * recives current minute of the day, return true when minute is within the day tariff and false if it isnt
 */
bool VClock_IsDayMinute(uint32_t minute_of_day);




#endif /* INC_VIRTUAL_CLOCK_H_ */
