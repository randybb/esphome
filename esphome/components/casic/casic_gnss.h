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

/// True for a sentence other than GGA, RMC and TXT, which the receiver sends only with its default settings. `line`
/// is NUL terminated and `len` long; the sentence starts at its last '$'.
bool is_unrequested_sentence(const char *line, size_t len);

/// A receiver with a CASIC chip (AT6558, AT6668; ATGM336H, Quectel L76K), set up with $PCAS sentences and read as
/// NMEA. The receiver answers no $PCAS sentence, so they are sent after the first valid sentence shows it runs, and
/// again when a sentence they turned off shows it was reset to its defaults.
class CASICGNSS final : public nmea::NMEAGNSS {
 public:
  void loop() override;
  void dump_config() override;

  void set_interval_ms(uint16_t ms) { this->interval_ms_ = ms; }
  void set_constellations(uint8_t mask) { this->constellations_ = mask; }

 protected:
  void configure_();
  void send_(const char *body);

  uint16_t interval_ms_{1000};
  uint8_t constellations_{0};  // $PCAS04 mode1 bits, 0 keeps the receiver's
  uint32_t configured_ms_{0};  // loop time of the last setup, to send it at most once per RECONFIGURE_MS
  bool configured_{false};
};

}  // namespace esphome::casic
