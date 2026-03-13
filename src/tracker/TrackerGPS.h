#pragma once

#include <cstdint>

enum TrackerGpsState
{
    TRACKER_GPS_HARDWARE_OFF = 0,
    TRACKER_GPS_NOT_PRESENT = 1,
    TRACKER_GPS_BOOTING = 2,
    TRACKER_GPS_SEARCHING = 3,
    TRACKER_GPS_FIX = 4,
    TRACKER_GPS_ERROR = 5,
};

struct TrackerGpsSnapshot
{
    TrackerGpsState state;
    bool has_valid_own_position;
    uint32_t last_valid_position_timestamp;
    uint32_t last_fix_millis;
};

class TrackerGPS
{
  public:
    static TrackerGpsSnapshot getSnapshot();
};
