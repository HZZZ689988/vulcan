#ifndef RK_CTRL_H
#define RK_CTRL_H

#include <stdbool.h>
#include "app_types.h"

bool rk_ctrl_submit(rk_ctrl_request_t req);
bool rk_ctrl_try_fetch(rk_ctrl_request_t *out_req);

#endif /* RK_CTRL_H */
