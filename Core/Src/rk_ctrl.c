#include "rk_ctrl.h"
#include <stddef.h>

static volatile bool s_req_pending = false;
static volatile rk_ctrl_request_t s_req_value = RK_CTRL_REQ_POWERKEY_PULSE;

bool rk_ctrl_submit(rk_ctrl_request_t req)
{
  if (s_req_pending)
  {
    return false;
  }

  s_req_value = req;
  s_req_pending = true;
  return true;
}

bool rk_ctrl_try_fetch(rk_ctrl_request_t *out_req)
{
  if ((out_req == NULL) || (!s_req_pending))
  {
    return false;
  }

  *out_req = s_req_value;
  s_req_pending = false;
  return true;
}
