#include "packet.h"
#include "system/state_machine.h"
#include <stdint.h>

static uint32_t _p_id=0;
packet_t create_packet(state_machine_t *state ,system_context_t *sys_ctx, sensors_t *sensors, gps_t* gps_data){
    packet_t packet;

    packet.packet_id = _p_id++;
    packet.uptime = to_ms_since_boot(get_absolute_time())/1000;
    packet.state_m = *state;
    packet.system_ctx = *sys_ctx;
    packet.temperature = (int16_t)(sensors->bme280.temperature * 100);
    packet.pressure = (uint32_t)(sensors->bme280.pressure * 100);
    packet.humidity = (uint16_t)(sensors->bme280.humidity * 100);

    packet.imu_accel_x = (int16_t)(sensors->imu.acc_X * 100);
    packet.imu_accel_y = (int16_t)(sensors->imu.acc_Y * 100);
    packet.imu_accel_z = (int16_t)(sensors->imu.acc_Z * 100);

    packet.imu_gyro_x = (int16_t)(sensors->imu.gyro_X * 100);
    packet.imu_gyro_y = (int16_t)(sensors->imu.gyro_Y * 100);
    packet.imu_gyro_z = (int16_t)(sensors->imu.gyro_Z * 100);

    packet.mag_x = (int16_t)(sensors->hmc.x_axis * 100);
    packet.mag_y = (int16_t)(sensors->hmc.y_axis * 100);
    packet.mag_z = (int16_t)(sensors->hmc.z_axis * 100);

    packet.latitude = (int32_t)(gps_data->lat * 1000000);
    packet.longitude = (int32_t)(gps_data->lon * 1000000);
    packet.altitude = (int32_t)(gps_data->alt * 100);
    packet.valid = gps_data->valid;
    for(int i = 0; i < 16; i++){
        packet.time[i] = gps_data->time[i];
    }
    packet.hdop = (int16_t)(gps_data->hdop * 100);
    packet.vdop = (int16_t)(gps_data->vdop * 100);
    packet.pdop = (int16_t)(gps_data->pdop * 100);
    packet.sats_used = gps_data->sats_used;
    packet.sats_in_view = gps_data->sats_in_view;
    packet.fix_qty = gps_data->fix_qty;
    packet.fix_type = gps_data->fix_type;
    packet.knots = (int16_t)(gps_data->knots * 100);
    packet.crc16 = calc_crc16(&packet);


    
    return packet;
}



uint16_t calc_crc16(packet_t *_p){
    uint16_t _crc = CRC_INIT_VAL;
    size_t packet_size = sizeof(*_p) - 2;
    const uint8_t *byte = (const uint8_t* ) _p;
    for(size_t i = 0; i < packet_size; i++){
        _crc ^= byte[i];

        for(uint8_t bit = 0; bit < 8; bit++){
           if(_crc & 0x0001){
             _crc = (_crc >> 1) ^ 0xA001;
           }else{
            _crc = _crc >> 1;
           } 
        }
    }
    return _crc;

}
