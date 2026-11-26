/*
 * parking_manager.h
 *
 *  Created on: 19 lis 2026
 *      Author: wojus
 */

#ifndef INC_PARKING_MANAGER_H_
#define INC_PARKING_MANAGER_H_

#include <stdint.h>
#include <stdbool.h>

/**Number of parking slots available */
#define PARKING_TOTAL_SLOTS         4U

/**Tariff rates expressed in 0.01 PLN per virtual hour*/
#define TARIFF_DAY_RATE_PER_HOUR_GR     600U
#define TARIFF_NIGHT_RATE_PER_HOUR_GR   300U

/**structure representing a single parking slot in RAM*/
typedef struct {
    uint8_t  slot_id;
    bool     is_occupied;
    uint32_t vehicle_id;
    uint32_t entry_time_min;
} ParkingSlot_t;

/**structure summarizing calculated parking fee*/
typedef struct {
    uint32_t vehicle_id;
    uint8_t  slot_id;
    uint32_t total_minutes;
    uint32_t day_minutes;
    uint32_t night_minutes;
    uint32_t total_fee_gr;
} ParkingReceipt_t;

/**function initializing parking slots as free and resets the vehicle ID counter*/
void Parking_Init(void);


/**function registering a new vehicle and assigning it to the first availabe parking slot
 * recieves current virtual time and vehcile id
 * returns assigned slot number or 0 if parking is full
 * */
uint8_t Parking_VehicleEnter(uint32_t current_time_min, uint32_t *assigned_vehicle_id);


/**function registering a vehicle exit from a given slot, setting it free and generating a fee receipt
 * recieves vacated parking slot number, current time and pointer to a ParkingReceipt structure
 *returns true if exit was succesfull and false if slot ID was invalid of the slot was already free
 */
bool Parking_VehicleExit(uint8_t slot_id, uint32_t current_time_min, ParkingReceipt_t *receipt);

/**function calculating the current parking fee for a specific slot
 * recieves target parking slot number and current time
 * returns ParkingReceipt_t structure with duration and fee
 */
ParkingReceipt_t Parking_CalculateFee(uint8_t slot_id, uint32_t current_time_min);

/*function returning the current number of free parking slots.
 * returns true if all slots are taken, and false if at least one free slot is available
 */
uint8_t Parking_GetFreeSlotsCount(void);



/*function checking whether parking is full
 * returns number of free slots
 */
bool    Parking_IsFull(void);

/*read only-pointer to the data structure of specific spot
 * recieves parking slot number ID
 * returns Read-only pointer to slot data or null if ID is out of range
 */
const ParkingSlot_t* Parking_GetSlotInfo(uint8_t slot_id);



#endif /* INC_PARKING_MANAGER_H_ */
