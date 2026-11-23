#ifndef _RADIO__H_
#define _RADIO__H_

#include "system/status.h"
#include "telemetry/packet.h"

#include "config/hardware_config.h"

status_t radio_init(system_context_t* ctx);
status_t send_packet(packet_t *sys_packet);

#endif // _RADIO__H_