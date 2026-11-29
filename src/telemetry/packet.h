#ifndef __PACKET_H__
#define __PACKET_H__

#include "drivers/GPS/gps.h"

#define CRC_INIT_VAL 0xFFFF
typedef struct __attribute__((packed)) {
  // uint32 could potentionally hold packet ids for 24 days
  uint32_t packet_id;
  uint32_t uptime;
  state_machine_t state_m;
  system_context_t system_ctx;

  int16_t temperature;
  uint32_t pressure;
  uint16_t humidity;

  int16_t imu_accel_x;
  int16_t imu_accel_y;
  int16_t imu_accel_z;

  int16_t imu_gyro_x;
  int16_t imu_gyro_y;
  int16_t imu_gyro_z;

  int16_t mag_x;
  int16_t mag_y;
  int16_t mag_z;

  int32_t latitude;
  int32_t longitude;
  int32_t altitude;

  uint8_t valid;
  char time[16];
  int16_t hdop, vdop, pdop;
  uint8_t sats_used, sats_in_view, fix_qty;
  uint8_t fix_type;
  int16_t knots;


  uint16_t crc16;

} packet_t;
// @Note gps_data needs to be parsed beforehand - TODO
packet_t create_packet(state_machine_t *state, system_context_t *sys_ctx,
                       sensors_t *sensors, gps_t *gps_data);

uint16_t calc_crc16(packet_t *_p);
#endif // PACKET HEADER