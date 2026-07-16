#ifndef XP2GDL90_TRAFFIC_CONVERTER_H
#define XP2GDL90_TRAFFIC_CONVERTER_H

#include <cstdint>
#include <optional>
#include <string>

#include "xp2gdl90/gdl90_encoder.h"

namespace traffic {

// A simulator-independent snapshot of one X-Plane TCAS array slot. Keeping
// this type outside the plugin entry point makes AI-target handling directly
// unit testable without loading XPLM.
struct TcasTargetSample {
  int slot = 0;
  uint32_t mode_s_id = 0;
  int ssr_mode = 0;
  std::string flight_id;
  double latitude = 0.0;
  double longitude = 0.0;
  double elevation_m = 0.0;
  double vertical_speed_fpm = 0.0;
  double true_track_deg = 0.0;
  double speed_mps = 0.0;
  // X-Plane uses 0 for airborne and 1 for on-ground. -1 means unavailable.
  int weight_on_wheels = -1;
};

struct ConversionOptions {
  uint32_t ownship_address = 0;
  double pressure_altitude_offset_ft = 0.0;
  uint8_t nic = 8;
  uint8_t nacp = 8;
};

bool IsPopulatedTarget(const TcasTargetSample& sample);
uint32_t SyntheticTrackAddress(const TcasTargetSample& sample,
                               uint32_t ownship_address);
std::optional<gdl90::PositionData> ConvertTcasTarget(
    const TcasTargetSample& sample, const ConversionOptions& options);

}  // namespace traffic

#endif  // XP2GDL90_TRAFFIC_CONVERTER_H
