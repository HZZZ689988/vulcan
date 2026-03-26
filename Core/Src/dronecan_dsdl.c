#include "dronecan_dsdl.h"
#include "canard.h"
#include <string.h>

static uint8_t dronecan_strnlen(const char *text, uint8_t max_len)
{
  uint8_t len = 0U;

  if (text == NULL)
  {
    return 0U;
  }

  while ((len < max_len) && (text[len] != '\0'))
  {
    len++;
  }

  return len;
}

uint16_t uavcan_protocol_node_status_encode(uint8_t *buffer,
                                            uint16_t buffer_size,
                                            const uavcan_protocol_node_status_t *msg)
{
  uint32_t bit = 0U;
  uint16_t needed_bytes = 7U;

  if ((buffer == NULL) || (msg == NULL) || (buffer_size < needed_bytes))
  {
    return 0U;
  }

  memset(buffer, 0, needed_bytes);

  canardEncodeScalar(buffer, bit, 32U, &msg->uptime_sec);
  bit += 32U;

  canardEncodeScalar(buffer, bit, 2U, &msg->health);
  bit += 2U;

  canardEncodeScalar(buffer, bit, 3U, &msg->mode);
  bit += 3U;

  canardEncodeScalar(buffer, bit, 3U, &msg->sub_mode);
  bit += 3U;

  canardEncodeScalar(buffer, bit, 16U, &msg->vendor_specific_status_code);
  bit += 16U;

  return (uint16_t)((bit + 7U) / 8U);
}

uint16_t uavcan_protocol_get_node_info_response_encode(
  uint8_t *buffer,
  uint16_t buffer_size,
  const uavcan_protocol_get_node_info_response_t *msg)
{
  uint32_t bit = 0U;
  uint8_t name_len = 0U;
  uint8_t cert_len = 0U;
  uint16_t needed_bytes;

  if ((buffer == NULL) || (msg == NULL))
  {
    return 0U;
  }

  name_len = dronecan_strnlen(msg->name, UAVCAN_NODE_NAME_MAX_LEN);

  cert_len = msg->hardware_version.certificate_len;

  needed_bytes = (uint16_t)((328U + ((uint32_t)cert_len * 8U) + ((uint32_t)name_len * 8U) + 7U) / 8U);
  if (buffer_size < needed_bytes)
  {
    return 0U;
  }

  memset(buffer, 0, needed_bytes);

  /* NodeStatus */
  canardEncodeScalar(buffer, bit, 32U, &msg->status.uptime_sec);
  bit += 32U;
  canardEncodeScalar(buffer, bit, 2U, &msg->status.health);
  bit += 2U;
  canardEncodeScalar(buffer, bit, 3U, &msg->status.mode);
  bit += 3U;
  canardEncodeScalar(buffer, bit, 3U, &msg->status.sub_mode);
  bit += 3U;
  canardEncodeScalar(buffer, bit, 16U, &msg->status.vendor_specific_status_code);
  bit += 16U;

  /* SoftwareVersion */
  canardEncodeScalar(buffer, bit, 8U, &msg->software_version.major);
  bit += 8U;
  canardEncodeScalar(buffer, bit, 8U, &msg->software_version.minor);
  bit += 8U;
  canardEncodeScalar(buffer, bit, 8U, &msg->software_version.optional_field_flags);
  bit += 8U;
  canardEncodeScalar(buffer, bit, 32U, &msg->software_version.vcs_commit);
  bit += 32U;
  canardEncodeScalar(buffer, bit, 64U, &msg->software_version.image_crc);
  bit += 64U;

  /* HardwareVersion */
  canardEncodeScalar(buffer, bit, 8U, &msg->hardware_version.major);
  bit += 8U;
  canardEncodeScalar(buffer, bit, 8U, &msg->hardware_version.minor);
  bit += 8U;
  for (uint8_t i = 0U; i < 16U; i++)
  {
    canardEncodeScalar(buffer, bit, 8U, &msg->hardware_version.unique_id[i]);
    bit += 8U;
  }
  canardEncodeScalar(buffer, bit, 8U, &cert_len);
  bit += 8U;
  for (uint8_t i = 0U; i < cert_len; i++)
  {
    canardEncodeScalar(buffer, bit, 8U, &msg->hardware_version.certificate[i]);
    bit += 8U;
  }

  /* Name: tail array optimization (no length prefix because it's the last field) */
  for (uint8_t i = 0U; i < name_len; i++)
  {
    uint8_t ch = (uint8_t)msg->name[i];
    canardEncodeScalar(buffer, bit, 8U, &ch);
    bit += 8U;
  }

  return (uint16_t)((bit + 7U) / 8U);
}
