/*
 * parking_fsm.c
 *
 *  Created on: 3 gru 2026
 *      Author: wojus
 */

#include "parking_fsm.h"
#include "main.h"
#include "barrier.h"
#include <stddef.h>

#define ENTRY_TRIGGER_DIST_CM   15U
#define CLEAR_PASSAGE_DELAY_MS  2000U
#define EXIT_WAIT_TIMEOUT_MS    10000U /* Safety timeout if no car reaches sensor after exit press */
#define BARRIER_MOVE_DELAY_MS   1500U
#define DEBOUNCE_DELAY_MS       50U

static ParkingFSM_State_t current_state = FSM_STATE_IDLE;
static uint8_t selected_slot = 1U; /* 1-based indexing (1 .. PARKING_TOTAL_SLOTS) */
static uint32_t state_timer_ms = 0U;
static uint32_t clear_timer_ms = 0U;
static uint8_t show_final_receipt = 0U;

/* Debounce tracking variables */
static GPIO_PinState btn_select_stable = GPIO_PIN_SET;
static GPIO_PinState btn_select_last_raw = GPIO_PIN_SET;
static uint32_t btn_select_debounce_ms = 0U;

static GPIO_PinState btn_exit_stable = GPIO_PIN_SET;
static GPIO_PinState btn_exit_last_raw = GPIO_PIN_SET;
static uint32_t btn_exit_debounce_ms = 0U;

static void SetTrafficLights(uint8_t red_on, uint8_t green_on) {
    HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, red_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, green_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint8_t ReadButtonPressedEvent(GPIO_TypeDef *port, uint16_t pin,
                                      GPIO_PinState *stable_state,
                                      GPIO_PinState *last_raw,
                                      uint32_t *debounce_timer) {
    uint32_t now = HAL_GetTick();
    GPIO_PinState raw = HAL_GPIO_ReadPin(port, pin);

    if (raw != *last_raw) {
        *debounce_timer = now;
        *last_raw = raw;
    }

    if ((now - *debounce_timer) >= DEBOUNCE_DELAY_MS) {
        if (raw != *stable_state) {
            *stable_state = raw;
            if (*stable_state == GPIO_PIN_RESET) {
                return 1U;
            }
        }
    }
    return 0U;
}

void ParkingFSM_Init(void) {
    current_state = FSM_STATE_IDLE;
    selected_slot = 1U;
    show_final_receipt = 0U;
    state_timer_ms = HAL_GetTick();

    Barrier_StartClosing();
    SetTrafficLights(1U, 0U); /* RED ON, GREEN OFF */
}

void ParkingFSM_Update(uint32_t current_minutes, uint32_t distance_cm, ParkingReceipt_t *out_receipt) {
    uint32_t now = HAL_GetTick();

    /* Cycle through slots 1 .. PARKING_TOTAL_SLOTS using BTN_SELECT */
    if (ReadButtonPressedEvent(BTN_SELECT_GPIO_Port, BTN_SELECT_Pin,
                               &btn_select_stable, &btn_select_last_raw,
                               &btn_select_debounce_ms)) {
        selected_slot++;
        if (selected_slot > PARKING_TOTAL_SLOTS) {
            selected_slot = 1U;
        }
        show_final_receipt = 0U; /* Switch back to live preview when changing slot */
    }

    uint8_t exit_pressed = ReadButtonPressedEvent(BTN_EXIT_GPIO_Port, BTN_EXIT_Pin,
                                                  &btn_exit_stable, &btn_exit_last_raw,
                                                  &btn_exit_debounce_ms);

    switch (current_state) {
        case FSM_STATE_IDLE:
            SetTrafficLights(1U, 0U);

            /* Priority 1: Manual exit for currently selected occupied slot */
            if (exit_pressed) {
                const ParkingSlot_t *slot_info = Parking_GetSlotInfo(selected_slot);
                if (slot_info != NULL && slot_info->is_occupied) {
                    Parking_VehicleExit(selected_slot, current_minutes, out_receipt);
                    show_final_receipt = 1U;
                    Barrier_StartOpening();
                    SetTrafficLights(0U, 1U);
                    state_timer_ms = now;
                    current_state = FSM_STATE_EXIT_OPENING;
                    break;
                }
            }

            /* Priority 2: Automatic entry when vehicle approaches and free space exists */
            if ((distance_cm > 0U) && (distance_cm < ENTRY_TRIGGER_DIST_CM)) {
                if (!Parking_IsFull()) {
                    uint32_t new_id = 0U;
                    Parking_VehicleEnter(current_minutes, &new_id);
                    show_final_receipt = 0U;
                    Barrier_StartOpening();
                    SetTrafficLights(0U, 1U);
                    state_timer_ms = now;
                    current_state = FSM_STATE_ENTRY_OPENING;
                }
            }
            break;

        case FSM_STATE_ENTRY_OPENING:
        	if ((now - state_timer_ms) >= BARRIER_MOVE_DELAY_MS) {
        	                clear_timer_ms = now;
        	                current_state = FSM_STATE_VEHICLE_PASSING;
        	            }
        	            break;
        case FSM_STATE_EXIT_OPENING:
            if ((now - state_timer_ms) >= BARRIER_MOVE_DELAY_MS) {
                clear_timer_ms = now;
                current_state = FSM_STATE_EXIT_WAIT_VEHICLE;
            }
            break;

        case FSM_STATE_EXIT_WAIT_VEHICLE:
                    /* Wait until departing vehicle reaches the ultrasonic sensor on the other side */
                    if ((distance_cm > 0U) && (distance_cm < ENTRY_TRIGGER_DIST_CM)) {
                        clear_timer_ms = now;
                        current_state = FSM_STATE_VEHICLE_PASSING;
                    } else if ((now - state_timer_ms) >= EXIT_WAIT_TIMEOUT_MS) {
                        /* Fallback timeout if nobody drives through */
                        Barrier_StartClosing();
                        SetTrafficLights(1U, 0U);
                        state_timer_ms = now;
                        current_state = FSM_STATE_CLOSING;
                    }
                    break;

        case FSM_STATE_VEHICLE_PASSING:
                    /* Keep barrier open while vehicle is still in sensor beam; close 2s after it clears */
                    if ((distance_cm > 0U) && (distance_cm < ENTRY_TRIGGER_DIST_CM)) {
                        clear_timer_ms = now;
                    } else if ((now - clear_timer_ms) >= CLEAR_PASSAGE_DELAY_MS) {
                        Barrier_StartClosing();
                        SetTrafficLights(1U, 0U);
                        state_timer_ms = now;
                        current_state = FSM_STATE_CLOSING;
                    }
                    break;

        case FSM_STATE_CLOSING:
            if ((now - state_timer_ms) >= BARRIER_MOVE_DELAY_MS && Barrier_IsClosed()) {
                current_state = FSM_STATE_IDLE;
            }
            break;

        default:
            current_state = FSM_STATE_IDLE;
            break;
    }

    /* Update live fee preview for selected slot when not displaying a fresh exit receipt */
    if (!show_final_receipt && out_receipt != NULL) {
        const ParkingSlot_t *preview_slot = Parking_GetSlotInfo(selected_slot);
        if (preview_slot != NULL && preview_slot->is_occupied) {
            *out_receipt = Parking_CalculateFee(selected_slot, current_minutes);
        }
    }
}

uint8_t ParkingFSM_GetSelectedSlot(void) {
    return selected_slot;
}

ParkingFSM_State_t ParkingFSM_GetState(void) {
    return current_state;
}
