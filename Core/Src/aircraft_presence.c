#include "aircraft_presence.h"

#include "main.h"

#include <string.h>

#define AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV 1400U
#define AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV 920U
#define AIRCRAFT_PRESENCE_ADC_REF_MV       3300U
#define AIRCRAFT_PRESENCE_ADC_MAX_COUNT    4095U
#define AIRCRAFT_PRESENCE_ADC_TIMEOUT_MS   10U

extern ADC_HandleTypeDef hadc1;

static aircraft_presence_state_t s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
static aircraft_presence_sample_t s_aircraft_presence_last_sample = {0};
static bool s_aircraft_presence_last_sample_valid = false;

static uint16_t aircraft_presence_raw_to_mv(uint32_t raw_value)
{
  return (uint16_t)((raw_value * AIRCRAFT_PRESENCE_ADC_REF_MV) / AIRCRAFT_PRESENCE_ADC_MAX_COUNT);
}

static bool aircraft_presence_read_channel_mv(uint32_t channel,
                                              uint32_t rank,
                                              uint16_t *out_raw,
                                              uint16_t *out_mv)
{
  ADC_ChannelConfTypeDef sConfig = {0};
  uint32_t raw_value;

  if ((out_raw == NULL) || (out_mv == NULL))
  {
    return false;
  }

  sConfig.Channel = channel;
  sConfig.Rank = rank;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    return false;
  }

  if (HAL_ADC_Start(&hadc1) != HAL_OK)
  {
    return false;
  }

  if (HAL_ADC_PollForConversion(&hadc1, AIRCRAFT_PRESENCE_ADC_TIMEOUT_MS) != HAL_OK)
  {
    (void)HAL_ADC_Stop(&hadc1);
    return false;
  }

  raw_value = HAL_ADC_GetValue(&hadc1);
  (void)HAL_ADC_Stop(&hadc1);

  *out_raw = (uint16_t)raw_value;
  *out_mv = aircraft_presence_raw_to_mv(raw_value);
  return true;
}

static aircraft_presence_state_t aircraft_presence_classify_sample(const aircraft_presence_sample_t *sample)
{
  if (sample == NULL)
  {
    return AIRCRAFT_PRESENCE_UNKNOWN;
  }

  if ((sample->det1_mv < AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV) &&
      (sample->det2_mv > AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV))
  {
    return AIRCRAFT_PRESENCE_PRESENT;
  }

  if ((sample->det1_mv > AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV) &&
      (sample->det2_mv < AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV))
  {
    return AIRCRAFT_PRESENCE_ABSENT;
  }

  return AIRCRAFT_PRESENCE_UNKNOWN;
}

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample)
{
  aircraft_presence_sample_t sample = {0};

  if (out_sample == NULL)
  {
    return false;
  }

  if (!aircraft_presence_read_channel_mv(ADC_CHANNEL_1,
                                         ADC_REGULAR_RANK_1,
                                         &sample.det1_raw,
                                         &sample.det1_mv))
  {
    return false;
  }

  if (!aircraft_presence_read_channel_mv(ADC_CHANNEL_8,
                                         ADC_REGULAR_RANK_1,
                                         &sample.det2_raw,
                                         &sample.det2_mv))
  {
    return false;
  }

  s_aircraft_presence_last_sample = sample;
  s_aircraft_presence_last_sample_valid = true;
  *out_sample = sample;
  return true;
}

aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample)
{
  aircraft_presence_state_t classified_state;

  if (sample == NULL)
  {
    return s_aircraft_presence_state;
  }

  classified_state = aircraft_presence_classify_sample(sample);
  if (classified_state != AIRCRAFT_PRESENCE_UNKNOWN)
  {
    s_aircraft_presence_state = classified_state;
  }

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
  return aircraft_presence_classify_sample(sample) == AIRCRAFT_PRESENCE_UNKNOWN;
}
