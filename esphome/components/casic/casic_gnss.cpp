#include "casic_gnss.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"
#include <cstring>
#include <cstdio>

namespace esphome::casic {

ESPHOME_LOG_TAG(TAG, "casic");

// A receiver that ignores the setup would otherwise get it with every sentence
static constexpr uint32_t RECONFIGURE_MS = 5000;

bool is_unrequested_sentence(const char *line, size_t len) {
  const char *start = strrchr(line, '$');
  if (start == nullptr || line + len - start < 6)
    return false;
  const char *type = start + 3;  // after '$' and the two talker characters
  return strncmp(type, "GGA", 3) != 0 && strncmp(type, "RMC", 3) != 0 && strncmp(type, "TXT", 3) != 0;
}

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
  this->read_available([this](uint8_t c) {
    size_t len;
    char *line = this->line_reader_.feed(c, len);
    if (line == nullptr)
      return;
    // Checked before handle_line_(), which changes the line
    if (this->configured_ && is_unrequested_sentence(line, len) &&
        App.get_loop_component_start_time() - this->configured_ms_ > RECONFIGURE_MS) {
      ESP_LOGW(TAG, "Receiver back at its defaults, setting it up again");
      this->configured_ = false;
    }
    this->handle_line_(line, len);
  });
  this->check_silence_();
  if (!this->configured_ && this->sentence_seen_)
    this->configure_();
}

void CASICGNSS::configure_() {
  this->configured_ = true;
  this->configured_ms_ = App.get_loop_component_start_time();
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
