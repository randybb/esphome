#pragma once

#include "esphome/components/geolocation/geolocation.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/line_reader.h"
#include "nmea_parser.h"

namespace esphome::nmea {

/// A receiver that sends NMEA 0183 sentences.
class NMEAGNSS : public geolocation::GeolocationComponent, public uart::UARTDevice {
 public:
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
  void dump_config() override;
  void loop() override;

 protected:
  void handle_line_(char *line, size_t len);
  /// Clears the values once no GGA or RMC has come for a while, so a silent receiver shows no value.
  void check_silence_();

  LineReader<NMEA_MAX_LINE + 1> line_reader_;
  bool sentence_seen_{false};     ///< a GGA or RMC sentence parsed, so the receiver runs at this baud rate
  uint32_t last_sentence_ms_{0};  ///< loop time of the last parsed GGA or RMC
};

}  // namespace esphome::nmea
