#include "test_harness.h"

#include <cmath>

#include "xp2gdl90/traffic_converter.h"

namespace {

traffic::TcasTargetSample ValidTarget() {
  traffic::TcasTargetSample sample;
  sample.slot = 4;
  sample.mode_s_id = 0xA1B2C3;
  sample.ssr_mode = 7;
  sample.flight_id = "DAL123";
  sample.latitude = 28.5;
  sample.longitude = -80.7;
  sample.elevation_m = 1000.0;
  sample.vertical_speed_fpm = 640.0;
  sample.true_track_deg = 91.0;
  sample.speed_mps = 100.0;
  sample.weight_on_wheels = 0;
  return sample;
}

}  // namespace

TEST_CASE("TCAS converter preserves reported ICAO traffic") {
  const auto sample = ValidTarget();
  traffic::ConversionOptions options;
  options.ownship_address = 0xABCDEF;
  options.pressure_altitude_offset_ft = 125.0;

  const auto converted = traffic::ConvertTcasTarget(sample, options);
  ASSERT_TRUE(converted.has_value());
  ASSERT_EQ(static_cast<uint32_t>(0xA1B2C3), converted->icao_address);
  ASSERT_EQ(static_cast<int>(gdl90::AddressType::ADSB_ICAO),
            static_cast<int>(converted->address_type));
  ASSERT_EQ(std::string("DAL123"), converted->callsign);
  ASSERT_EQ(static_cast<int32_t>(3405), converted->altitude);
  ASSERT_EQ(static_cast<uint16_t>(194), converted->h_velocity);
  ASSERT_TRUE(converted->airborne);
}

TEST_CASE("TCAS converter emits X-Plane AI without Mode-S identity") {
  auto sample = ValidTarget();
  sample.slot = 12;
  sample.mode_s_id = 0;
  sample.flight_id.clear();
  sample.ssr_mode = 0;
  sample.weight_on_wheels = 1;

  traffic::ConversionOptions options;
  options.ownship_address = 0xABCDEF;
  const auto converted = traffic::ConvertTcasTarget(sample, options);

  ASSERT_TRUE(converted.has_value());
  ASSERT_TRUE(converted->icao_address != 0);
  ASSERT_TRUE(converted->icao_address != options.ownship_address);
  ASSERT_EQ(static_cast<int>(gdl90::AddressType::TISB_TRACK_FILE),
            static_cast<int>(converted->address_type));
  ASSERT_EQ(std::string("AI12"), converted->callsign);
  ASSERT_TRUE(!converted->airborne);
}

TEST_CASE("Synthetic AI identity is stable and slot-specific") {
  auto first = ValidTarget();
  first.mode_s_id = 0;
  first.flight_id = "";
  auto same = first;
  auto other = first;
  other.slot = first.slot + 1;

  const auto first_id = traffic::SyntheticTrackAddress(first, 0x123456);
  ASSERT_EQ(first_id, traffic::SyntheticTrackAddress(same, 0x123456));
  ASSERT_TRUE(first_id != traffic::SyntheticTrackAddress(other, 0x123456));
}

TEST_CASE("TCAS converter rejects empty slots and ownship echoes") {
  traffic::TcasTargetSample empty;
  empty.slot = 8;
  ASSERT_TRUE(!traffic::ConvertTcasTarget(empty, {}).has_value());

  auto ownship_echo = ValidTarget();
  traffic::ConversionOptions options;
  options.ownship_address = ownship_echo.mode_s_id;
  ASSERT_TRUE(!traffic::ConvertTcasTarget(ownship_echo, options).has_value());
}

TEST_CASE("TCAS converter accepts identity-bearing traffic at zero coordinates") {
  auto sample = ValidTarget();
  sample.latitude = 0.0;
  sample.longitude = 0.0;
  sample.elevation_m = 0.0;
  sample.speed_mps = 0.0;
  sample.vertical_speed_fpm = 0.0;
  sample.weight_on_wheels = 1;

  ASSERT_TRUE(traffic::ConvertTcasTarget(sample, {}).has_value());
}
