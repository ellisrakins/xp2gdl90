#include "xp2gdl90/traffic_converter.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace traffic {
namespace {

constexpr double kFeetPerMeter = 3.28083989501312;
constexpr double kMetersPerSecondToKnots = 1.94384;
constexpr uint32_t kAddressMask = 0xFFFFFFu;
constexpr uint32_t kSyntheticTrackPrefix = 0xF00000u;

template <typename Int>
Int ClampDoubleToInt(double value) {
  static_assert(std::numeric_limits<Int>::is_integer, "Int must be integral");
  if (!std::isfinite(value)) {
    return Int{0};
  }
  const double lo = static_cast<double>(std::numeric_limits<Int>::min());
  const double hi = static_cast<double>(std::numeric_limits<Int>::max());
  if (value <= lo) return std::numeric_limits<Int>::min();
  if (value >= hi) return std::numeric_limits<Int>::max();
  return static_cast<Int>(value);
}

int16_t EncodeVerticalSpeed(double fpm) {
  if (!std::isfinite(fpm)) {
    return std::numeric_limits<int16_t>::min();
  }
  constexpr double kMin =
      static_cast<double>(std::numeric_limits<int16_t>::min() + 1);
  constexpr double kMax =
      static_cast<double>(std::numeric_limits<int16_t>::max());
  return static_cast<int16_t>((std::max)(kMin, (std::min)(kMax, fpm)));
}

uint16_t NormalizeTrack(double degrees) {
  if (!std::isfinite(degrees)) {
    return 0;
  }
  double normalized = std::fmod(degrees, 360.0);
  if (normalized < 0.0) normalized += 360.0;
  return ClampDoubleToInt<uint16_t>(normalized);
}

std::string HexAddress(uint32_t address) {
  std::ostringstream text;
  text << std::uppercase << std::hex << std::setw(6) << std::setfill('0')
       << (address & kAddressMask);
  return text.str();
}

std::string AiFallbackCallsign(int slot) {
  std::ostringstream text;
  text << "AI" << std::setfill('0') << std::setw(2)
       << (std::max)(0, slot);
  return text.str();
}

}  // namespace

bool IsPopulatedTarget(const TcasTargetSample& sample) {
  if (sample.slot <= 0 || !std::isfinite(sample.latitude) ||
      !std::isfinite(sample.longitude) ||
      !std::isfinite(sample.elevation_m) || sample.latitude < -90.0 ||
      sample.latitude > 90.0 || sample.longitude < -180.0 ||
      sample.longitude > 180.0) {
    return false;
  }

  // Empty TCAS array elements are zero-filled. X-Plane AI aircraft are still
  // valid when their Mode-S ID or flight ID is missing, so position/motion and
  // transponder state are also accepted as evidence that a sparse slot is in
  // use. This retains valid traffic near (0, 0) when any identity is present.
  constexpr double kEpsilon = 1e-6;
  return (sample.mode_s_id & kAddressMask) != 0 || !sample.flight_id.empty() ||
         sample.ssr_mode != 0 || std::fabs(sample.latitude) > kEpsilon ||
         std::fabs(sample.longitude) > kEpsilon ||
         std::fabs(sample.elevation_m) > kEpsilon ||
         (std::isfinite(sample.speed_mps) &&
          std::fabs(sample.speed_mps) > kEpsilon) ||
         (std::isfinite(sample.vertical_speed_fpm) &&
          std::fabs(sample.vertical_speed_fpm) > kEpsilon);
}

uint32_t SyntheticTrackAddress(const TcasTargetSample& sample,
                               uint32_t ownship_address) {
  // FNV-1a creates a deterministic address for the life of a TCAS slot while
  // keeping synthetic IDs in a separate Track File namespace. The GDL90
  // address type disambiguates this from a real ICAO allocation.
  uint32_t hash = 2166136261u;
  const auto mix = [&hash](uint8_t byte) {
    hash ^= byte;
    hash *= 16777619u;
  };
  mix(static_cast<uint8_t>(sample.slot & 0xFF));
  for (unsigned char ch : sample.flight_id) {
    mix(ch);
  }

  uint32_t address = kSyntheticTrackPrefix | (hash & 0x0FFFFFu);
  const uint32_t ownship = ownship_address & kAddressMask;
  if (address == ownship) {
    address = kSyntheticTrackPrefix | ((address + 1u) & 0x0FFFFFu);
  }
  return address;
}

std::optional<gdl90::PositionData> ConvertTcasTarget(
    const TcasTargetSample& sample, const ConversionOptions& options) {
  if (!IsPopulatedTarget(sample)) {
    return std::nullopt;
  }

  const uint32_t reported_address = sample.mode_s_id & kAddressMask;
  const uint32_t ownship_address = options.ownship_address & kAddressMask;
  if (reported_address != 0 && reported_address == ownship_address) {
    return std::nullopt;
  }
  const bool has_icao_address = reported_address != 0;
  const uint32_t address = has_icao_address
                               ? reported_address
                               : SyntheticTrackAddress(sample, ownship_address);

  gdl90::PositionData data{};
  data.latitude = sample.latitude;
  data.longitude = sample.longitude;
  data.altitude = ClampDoubleToInt<int32_t>(
      sample.elevation_m * kFeetPerMeter +
      options.pressure_altitude_offset_ft);
  const double speed_knots = sample.speed_mps * kMetersPerSecondToKnots;
  data.h_velocity = ClampDoubleToInt<uint16_t>(speed_knots);
  data.v_velocity = EncodeVerticalSpeed(sample.vertical_speed_fpm);
  data.track = NormalizeTrack(sample.true_track_deg);
  data.track_type = gdl90::TrackType::TRUE_TRACK;
  if (sample.weight_on_wheels == 0 || sample.weight_on_wheels == 1) {
    data.airborne = sample.weight_on_wheels == 0;
  } else {
    data.airborne = speed_knots >= 30.0 ||
                    std::fabs(sample.vertical_speed_fpm) >= 100.0;
  }
  data.icao_address = address;
  data.callsign = sample.flight_id;
  if (data.callsign.empty()) {
    data.callsign = has_icao_address ? HexAddress(address)
                                    : AiFallbackCallsign(sample.slot);
  }
  data.emitter_category = gdl90::EmitterCategory::NO_INFO;
  data.address_type = has_icao_address
                          ? gdl90::AddressType::ADSB_ICAO
                          : gdl90::AddressType::TISB_TRACK_FILE;
  data.nic = options.nic;
  data.nacp = options.nacp;
  data.alert_status = 0;
  data.emergency_code = 0;
  return data;
}

}  // namespace traffic
