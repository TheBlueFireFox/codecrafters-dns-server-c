#include <gmock/gmock.h>
#include <gtest/gtest.h>

extern "C" {
#include "message.h"
}

TEST(TestHeader, simpleParsing) {
  uint8_t buf[12] = {
      0x04,       0xd2, // id
      0b10001011,       // qr | opcode | aa | tc | rd
      0b11010000,       // ra | z      | rcodea
      0x01,       0xFA, // QDCOUNT
      0x02,       0x0F, // ANCOUNT
      0x01,       0xA0, // NSCOUNT
      0x10,       0xB0  // ARCOUNT
  };

  Header h;
  parseHeader(buf, &h);

  ASSERT_EQ(h.id, 0x04d2);

  ASSERT_EQ(h.qr, 0b1);
  ASSERT_EQ(h.opcode, 0b0001);
  ASSERT_EQ(h.aa, 0b0);
  ASSERT_EQ(h.tc, 0b1);
  ASSERT_EQ(h.rd, 0b1);

  ASSERT_EQ(h.ra, 0b1);
  ASSERT_EQ(h.z, 0b101);
  ASSERT_EQ(h.rcode, 0b0000);

  ASSERT_EQ(h.qdcount, 0x01fa);
  ASSERT_EQ(h.ancount, 0x020f);
  ASSERT_EQ(h.nscount, 0x01a0);
  ASSERT_EQ(h.arcount, 0x10b0);
}

TEST(TestHeader, simpleWriting) {
  uint8_t buf[12] = {
      0x04,       0xd2, // id
      0b10001011,       // qr | opcode | aa | tc | rd
      0b11010000,       // ra | z      | rcodea
      0x01,       0xFA, // QDCOUNT
      0x02,       0x0F, // ANCOUNT
      0x01,       0xA0, // NSCOUNT
      0x10,       0xB0  // ARCOUNT
  };

  Header h;
  parseHeader(buf, &h);

  uint8_t buf2[12] = {0};

  size_t got = writeHeader(buf2, &h);
  ASSERT_EQ(got, 12);

  ASSERT_THAT(buf2,
              testing::ElementsAreArray(buf, sizeof(buf) / sizeof(buf[0])));
}
