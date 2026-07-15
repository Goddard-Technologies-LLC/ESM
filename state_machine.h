/**
 * Copyright (c) 2025 Nicholas Daniell
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

#include "EEQ/event_queue.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

// Assign these macros in build config or before including this file
// to change these from the default.
// Max table width for state_transitions[][]. Meaning depends on ESM_SAVE_SPACE:
//   ESM_SAVE_SPACE == 0: event ids index the table, so this must be > max event id
//   ESM_SAVE_SPACE == 1: max transitions stored per state (dense); event ids may be sparse
#ifndef MAX_EVENTS_PER_STATE
#define MAX_EVENTS_PER_STATE 20
#endif
// Maximum number of states supported, states must be contiguous and numbered < STATE_MACHINE_STATE_MAX
#ifndef STATE_MACHINE_STATE_MAX
#define STATE_MACHINE_STATE_MAX 10
#endif
// Opt-in: pack transitions densely and look up by event id (linear scan).
// Allows a smaller MAX_EVENTS_PER_STATE when few transitions are needed per state,
// especially with non-sequential / large event ids. Default is off for O(1) dispatch.
// Re-adding a transition for the same (state, event_id) replaces the previous one
// in both modes (overwrite by index when ESM_SAVE_SPACE == 0; in-place replace when == 1).
#ifndef ESM_SAVE_SPACE
#define ESM_SAVE_SPACE 0
#endif

typedef uint32_t state_id_t;
typedef void (*state_machine_event_handler_t)(event_t event);
typedef int (*state_machine_guard_t)(event_t event);

typedef struct {
  state_id_t state;
  state_machine_event_handler_t state_on_enter;
  state_machine_event_handler_t state_on_exit;
  unsigned int registered_event_count;
} state_table_entry_t;

typedef struct {
  int init;
  state_id_t current_state;
  state_id_t next_state;
  event_id_t event_id;
  state_machine_event_handler_t on_transition;
  state_machine_guard_t guard;
} state_machine_transition_t;

typedef struct {
  state_table_entry_t state_table[STATE_MACHINE_STATE_MAX];
  state_id_t initial_state;
  state_id_t current_state;
  state_machine_transition_t state_transitions[STATE_MACHINE_STATE_MAX][MAX_EVENTS_PER_STATE];
} state_machine_t;


state_machine_t *state_machine_create(state_id_t initial_state);
void state_machine_destroy(state_machine_t *state_machine);
void state_machine_event(state_machine_t *state_machine, event_t event);
void state_machine_add_transition(
    state_machine_t *state_machine,
    state_id_t state_a,
    state_id_t state_b,
    event_id_t event_id,
    state_machine_event_handler_t on_transition);
void state_machine_add_transition_with_guard(
    state_machine_t *state_machine,
    state_id_t state_a,
    state_id_t state_b,
    event_id_t event_id,
    state_machine_event_handler_t on_transition,
    state_machine_guard_t guard);


void state_machine_assign_on_enter_handler(state_machine_t *state_machine, state_id_t state, state_machine_event_handler_t on_enter);
void state_machine_assign_on_exit_handler(state_machine_t *state_machine, state_id_t state, state_machine_event_handler_t on_exit);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif /* STATE_MACHINE_H */
