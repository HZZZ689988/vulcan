#include "aircraft_presence.h"

#include "main.h"

#include <string.h>

static aircraft_presence_state_t s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
static aircraft_presence_sample_t s_aircraft_presence_last_sample = {0};
static bool s_aircraft_presence_last_sample_valid = false;

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample)
{
  (void)out_sample;
  return false;
}

aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample)
{
  (void)sample;
  return s_aircraft_presence_state;
}

aircraft_presence_state_t aircraft_presence_get_state(void)
{
  return s_aircraft_presence_state;
}

bool aircraft_presence_get_last_sample(aircraft_presence_sample_t *out_sample)
{
  if ((out_sample == NULL) || !s_aircraft_presence_last_sample_valid)
  {
    return false;
  }

  *out_sample = s_aircraft_presence_last_sample;
  return true;
}

void aircraft_presence_reset(void)
{
  s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
  s_aircraft_presence_last_sample_valid = false;
  (void)memset(&s_aircraft_presence_last_sample, 0, sizeof(s_aircraft_presence_last_sample));
}

bool aircraft_presence_is_uncertain_sample(const aircraft_presence_sample_t *sample)
{
  (void)sample;
  return false;
}
