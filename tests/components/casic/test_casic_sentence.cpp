#include <gtest/gtest.h>

#include <cstring>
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

TEST(CasicUnrequestedSentence, OnlyDefaultSentencesCount) {
  const auto check = [](const char *line) { return is_unrequested_sentence(line, strlen(line)); };
  EXPECT_FALSE(check("$GNGGA,122750.00,4803.22896,N,01721.92287,E,1,04,14.8,134.54,M,43.94,M,,*4E"));
  EXPECT_FALSE(check("$GNRMC,122750.00,A,4803.22896,N,01721.92287,E,0.40,,301126,,,A,V*2F"));
  EXPECT_FALSE(check("$GPTXT,01,01,01,ANTENNA OPEN*25"));
  EXPECT_TRUE(check("$GPGSV,1,1,03,10,07,283,25,12,71,265,26,13,61,267,,1*59"));
  EXPECT_TRUE(check("$GNZDA,122204.00,30,11,2026,00,00*7A"));
  EXPECT_TRUE(check("noise$GNGSA,A,1,,,,,,,,,,,,,25.5,25.5,25.5,3*03"));
  EXPECT_FALSE(check("$GNGS"));
  EXPECT_FALSE(check("no sentence"));
}

}  // namespace esphome::casic::testing
