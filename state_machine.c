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
#include "state_machine.h"
#include <assert.h>
#include <stdlib.h>

state_machine_t *state_machine_create(state_id_t initial_state) {
  // Zeroing is required, assumed zeroed initial state
  state_machine_t *state_machine = (state_machine_t *)calloc(1, sizeof(state_machine_t));
  assert(state_machine != NULL);
  state_machine->initial_state = initial_state;
  state_machine->current_state = initial_state;
  return state_machine;
}

void state_machine_destroy(state_machine_t *state_machine) {
  assert(state_machine != NULL);
  free(state_machine);
}

void state_machine_event(state_machine_t *state_machine, event_t event) {
  assert(state_machine != NULL);

  // Check if there is a transition for the event
  state_machine_transition_t *state_transitions = state_machine->state_transitions[state_machine->current_state];
  state_machine_transition_t *transition = NULL;

  #if ESM_SAVE_SPACE == 0
  // Direct index by event id (fast path). Requires event_id < MAX_EVENTS_PER_STATE.
  if (event.event_id < MAX_EVENTS_PER_STATE) {
    state_machine_transition_t *candidate = &state_transitions[event.event_id];
    if (candidate->init && candidate->event_id == event.event_id) {
      if (!candidate->guard || candidate->guard(event)) {
        transition = candidate;
      }
    }
  }
  #else
  // Dense pack + linear lookup: MAX_EVENTS_PER_STATE is max transitions per state,
  // so sparse/large event ids do not force a huge table.
  for (int i = 0; i < (int)state_machine->state_table[state_machine->current_state].registered_event_count; i++) {
    if (state_transitions[i].init && state_transitions[i].event_id == event.event_id) {
      if (state_transitions[i].guard && !state_transitions[i].guard(event)) {
        continue;
      }
      transition = &state_transitions[i];
      break;
    }
  }
  #endif // ESM_SAVE_SPACE == 0

  if (transition == NULL) {
    return;
  }

  state_table_entry_t *current_state = &state_machine->state_table[state_machine->current_state];

  // Call the on exit function if it exists
  if (current_state->state_on_exit) {
    current_state->state_on_exit(event);
  }

  if (transition->on_transition) {
    transition->on_transition(event);
  }
  state_machine->current_state = transition->next_state;
  current_state = &state_machine->state_table[state_machine->current_state];

  // Call the on enter function if it exists
  if (current_state->state_on_enter) {
    current_state->state_on_enter(event);
  }
}

void state_machine_add_transition_with_guard(
    state_machine_t *state_machine,
    state_id_t state_a,
    state_id_t state_b,
    event_id_t event_id,
    state_machine_event_handler_t on_transition,
    state_machine_guard_t guard) {
  assert(state_machine != NULL);
  assert(state_a < STATE_MACHINE_STATE_MAX);
  assert(state_b < STATE_MACHINE_STATE_MAX);

  #if ESM_SAVE_SPACE == 0
  // Index by event id; re-adding the same event_id overwrites that slot.
  assert(event_id < MAX_EVENTS_PER_STATE);
  state_machine_transition_t *transition = &state_machine->state_transitions[state_a][event_id];
  #else
  // Dense pack: replace an existing slot with the same event_id, otherwise append.
  state_machine_transition_t *transition = NULL;
  unsigned int registered = state_machine->state_table[state_a].registered_event_count;
  for (unsigned int i = 0; i < registered; i++) {
    if (state_machine->state_transitions[state_a][i].event_id == event_id) {
      transition = &state_machine->state_transitions[state_a][i];
      break;
    }
  }
  if (transition == NULL) {
    assert(registered < MAX_EVENTS_PER_STATE);
    transition = &state_machine->state_transitions[state_a][registered];
    state_machine->state_table[state_a].registered_event_count++;
  }
  #endif // ESM_SAVE_SPACE == 0

  transition->init = 1;
  transition->current_state = state_a;
  transition->next_state = state_b;
  transition->event_id = event_id;
  transition->guard = guard;
  transition->on_transition = on_transition;
}

void state_machine_add_transition(
    state_machine_t *state_machine,
    state_id_t state_a,
    state_id_t state_b,
    event_id_t event_id,
    state_machine_event_handler_t on_transition) {
  state_machine_add_transition_with_guard(state_machine, state_a, state_b, event_id, on_transition, NULL);
}

void state_machine_assign_on_enter_handler(state_machine_t *state_machine, state_id_t state, state_machine_event_handler_t on_enter) {
  assert(state_machine != NULL);
  assert(state < STATE_MACHINE_STATE_MAX);
  state_machine->state_table[state].state_on_enter = on_enter;
}

void state_machine_assign_on_exit_handler(state_machine_t *state_machine, state_id_t state, state_machine_event_handler_t on_exit) {
  assert(state_machine != NULL);
  assert(state < STATE_MACHINE_STATE_MAX);
  state_machine->state_table[state].state_on_exit = on_exit;
}
