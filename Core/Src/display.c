/*
 * display.c
 *
 *  Created on: 9 lis 2026
 *      Author: wojus
 */

#include "display.h"
#include "ssd1306.h"
#include "fonts.h"
#include "main.h"
#include "stm32f0xx_hal.h"
#include "parking_fsm.h"
#include "parking_manager.h"
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;
static uint32_t last_update_time = 0;

static const char* GetFsmStateLabel(ParkingFSM_State_t state)
{
    switch (state) {
        case FSM_STATE_IDLE:
            return "STAN: GOTOWY      ";
        case FSM_STATE_ENTRY_OPENING:
        case FSM_STATE_EXIT_OPENING:
            return "STAN: OTWIERANIE  ";
        case FSM_STATE_EXIT_WAIT_VEHICLE:
            return "STAN: WYJAZD AUTO ";
        case FSM_STATE_VEHICLE_PASSING:
            return "STAN: PRZEJAZD    ";
        case FSM_STATE_CLOSING:
            return "STAN: ZAMYKANIE   ";
        default:
            return "STAN: NIEZNANY    ";
    }
}

void Display_Init(void)
{
    /* Hardware reset peryferium I2C1 */
    __HAL_RCC_I2C1_FORCE_RESET();
    HAL_Delay(10);
    __HAL_RCC_I2C1_RELEASE_RESET();
    HAL_Delay(10);

    HAL_I2C_Init(&hi2c1);

    SSD1306_Init();
    SSD1306_Clear();
    SSD1306_UpdateScreen();
}

void Display_Update(uint32_t distance_cm,
                    bool is_closed,
                    VirtualClock_t clock_time,
                    uint8_t free_slots,
                    uint8_t total_slots,
                    const ParkingReceipt_t *last_receipt)
{
    (void)distance_cm;
    (void)is_closed;

    if (HAL_GetTick() - last_update_time < 50) {
        return;
    }
    last_update_time = HAL_GetTick();

    if (HAL_I2C_GetState(&hi2c1) != HAL_I2C_STATE_READY) {
        return;
    }

    char buf[32];

    /* 1. Godzina i taryfa (DZIEN / NOC) */
    SSD1306_GotoXY(0, 0);
    sprintf(buf, "%02u:%02u TARYFA:%s",
            clock_time.hours,
            clock_time.minutes,
            clock_time.is_day_tariff ? "DZIEN" : "NOC  ");
    SSD1306_Puts(buf, &Font_7x10, 1);

    /* 2. Aktualny stan szlabanu / maszyny stanow */
    SSD1306_GotoXY(0, 17);
    SSD1306_Puts((char*)GetFsmStateLabel(ParkingFSM_GetState()), &Font_7x10, 1);

    /* 3. Liczba wolnych miejsc lub komunikat o braku miejsc */
    SSD1306_GotoXY(0, 34);
    if (free_slots == 0U) {
        SSD1306_Puts("BRAK WOLNYCH MIEJSC", &Font_7x10, 1);
    } else {
        sprintf(buf, "WOLNE MIEJSCA: %u/%u ", free_slots, total_slots);
        SSD1306_Puts(buf, &Font_7x10, 1);
    }

    /* 4. Wybrany slot (S1..S4), ID pojazdu oraz oplata */
    uint8_t sel_slot = ParkingFSM_GetSelectedSlot();
    const ParkingSlot_t *slot_info = Parking_GetSlotInfo(sel_slot);

    SSD1306_GotoXY(0, 51);
    if (slot_info != NULL && slot_info->is_occupied) {
        /* Podglad biezacej oplaty dla wybranego zajetego miejsca */
        uint32_t zl = 0U;
        uint32_t gr = 0U;
        if (last_receipt != NULL && last_receipt->vehicle_id == slot_info->vehicle_id) {
            zl = last_receipt->total_fee_gr / 100U;
            gr = last_receipt->total_fee_gr % 100U;
        }
        sprintf(buf, "S%u #%lu %lu.%02lu PLN   ",
                sel_slot,
                (unsigned long)slot_info->vehicle_id,
                (unsigned long)zl,
                (unsigned long)gr);
        SSD1306_Puts(buf, &Font_7x10, 1);
    } else if (last_receipt != NULL && last_receipt->total_minutes > 0U &&
               ParkingFSM_GetState() != FSM_STATE_IDLE) {
        /* Wyswietlenie rachunku koncowego podczas wyjazdu auta */
        uint32_t zl = last_receipt->total_fee_gr / 100U;
        uint32_t gr = last_receipt->total_fee_gr % 100U;
        sprintf(buf, "WYJ #%lu %lu.%02lu PLN  ",
                (unsigned long)last_receipt->vehicle_id,
                (unsigned long)zl,
                (unsigned long)gr);
        SSD1306_Puts(buf, &Font_7x10, 1);
    } else {
        sprintf(buf, "S%u: PUSTE MIEJSCE ", sel_slot);
        SSD1306_Puts(buf, &Font_7x10, 1);
    }

    SSD1306_UpdateScreen();
}
