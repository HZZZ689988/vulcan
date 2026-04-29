#ifndef AIRCRAFT_PRESENCE_H
#define AIRCRAFT_PRESENCE_H

#include "app_types.h"

#include <stdbool.h>
#include <stdint.h>

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample);
aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample);
aircraft_presence_state_t aircraft_presence_get_state(void);
bool aircraft_presence_get_last_sample(aircraft_presence_sample_t *out_sample);
void aircraft_presence_reset(void);
bool aircraft_presence_is_uncertain_sample(const aircraft_presence_sample_t *sample);
void aircraft_presence_set_diagnostic_logging(bool enabled);
bool aircraft_presence_get_adc_diag(aircraft_presence_adc_diag_t *out_diag);
const char *aircraft_presence_adc_stage_name(aircraft_presence_adc_stage_t stage);

#endif /* AIRCRAFT_PRESENCE_H */
