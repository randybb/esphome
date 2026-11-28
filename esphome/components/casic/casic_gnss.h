#pragma once

#include "esphome/components/nmea/nmea_gnss.h"
#include <cstddef>
#include <cstdint>

namespace esphome::casic {

/// Longest $PCAS sentence this platform sends, with checksum and CR LF
static constexpr size_t PCAS_MAX_LEN = 40;

/// Frames `body` (the text between '$' and '*') as "$body*CS\r\n" into `out`; returns its length, 0 if it does
/// not fit.
size_t build_sentence(const char *body, char *out, size_t size);

/// A receiver with a CASIC chip (AT6558, AT6668; ATGM336H, Quectel L76K), set up with $PCAS sentences and read as
/// NMEA. The receiver answers no $PCAS sentence, so they are sent once, after the first valid sentence shows it runs.
class CASICGNSS final : public nmea::NMEAGNSS {
 public:
  void loop() override;
  void dump_config() override;

  void set_interval_ms(uint16_t ms) { this->interval_ms_ = ms; }
  void set_constellations(uint8_t mask) { this->constellations_ = mask; }

 protected:
  void send_(const char *body);

  uint16_t interval_ms_{1000};
  uint8_t constellations_{0};  // $PCAS04 mode1 bits, 0 keeps the receiver's
  bool configured_{false};
};

}  // namespace esphome::casic
