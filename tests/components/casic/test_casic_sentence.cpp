#include <gtest/gtest.h>

#include <string>

#include "esphome/components/casic/casic_gnss.h"

namespace esphome::casic::testing {

static std::string sentence(const char *body) {
  char out[PCAS_MAX_LEN];
  const size_t len = build_sentence(body, out, sizeof(out));
  return std::string(out, len);
}

// The examples of the CASIC protocol specification
TEST(CASICSentence, MatchesTheSpecificationExamples) {
  EXPECT_EQ(sentence("PCAS00"), "$PCAS00*01\r\n");
  EXPECT_EQ(sentence("PCAS01,1"), "$PCAS01,1*1D\r\n");
  EXPECT_EQ(sentence("PCAS02,1000"), "$PCAS02,1000*2E\r\n");
  EXPECT_EQ(sentence("PCAS03,1,1,1,1,1,1,0,1"), "$PCAS03,1,1,1,1,1,1,0,1*03\r\n");
  EXPECT_EQ(sentence("PCAS04,3"), "$PCAS04,3*1A\r\n");
  // The specification prints *1B for this one, which is not the XOR of its characters
  EXPECT_EQ(sentence("PCAS04,B"), "$PCAS04,B*6B\r\n");
}

TEST(CASICSentence, TooSmallABufferGivesNothing) {
  char out[8];
  EXPECT_EQ(build_sentence("PCAS02,1000", out, sizeof(out)), 0u);
}

}  // namespace esphome::casic::testing
