#include "casic_gnss.h"
#include "esphome/core/log.h"
#include <cstdio>

namespace esphome::casic {

ESPHOME_LOG_TAG(TAG, "casic");

size_t build_sentence(const char *body, char *out, size_t size) {
  uint8_t checksum = 0;
  for (const char *c = body; *c != '\0'; c++)
    checksum ^= static_cast<uint8_t>(*c);
  const int len = snprintf(out, size, "$%s*%02X\r\n", body, checksum);
  return len > 0 && static_cast<size_t>(len) < size ? len : 0;
}

void CASICGNSS::dump_config() {
  ESP_LOGCONFIG(TAG,
                "CASIC:\n"
                "  Update interval of the receiver: %u ms",
                this->interval_ms_);
  if (this->constellations_ != 0)
    ESP_LOGCONFIG(TAG, "  Constellations ($PCAS04 mode1): 0x%02X", this->constellations_);
  LOG_UPDATE_INTERVAL(this);
}

void CASICGNSS::loop() {
  nmea::NMEAGNSS::loop();
  if (this->configured_ || !this->sentence_seen_)
    return;
  this->configured_ = true;
  // Only GGA and RMC, which carry all the parser reads; the fields after the eighth keep the receiver's settings
  this->send_("PCAS03,1,0,0,0,1,0,0,0");
  char body[16];
  snprintf(body, sizeof(body), "PCAS02,%u", this->interval_ms_);
  this->send_(body);
  if (this->constellations_ != 0) {
    snprintf(body, sizeof(body), "PCAS04,%X", this->constellations_);
    this->send_(body);
  }
  ESP_LOGD(TAG, "Receiver set up");
}

void CASICGNSS::send_(const char *body) {
  char sentence[PCAS_MAX_LEN];
  const size_t len = build_sentence(body, sentence, sizeof(sentence));
  ESP_LOGV(TAG, "Sending %.*s", static_cast<int>(len) - 2, sentence);
  this->write_array(reinterpret_cast<const uint8_t *>(sentence), len);
}

}  // namespace esphome::casic
