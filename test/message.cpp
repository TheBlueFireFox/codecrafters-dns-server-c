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

TEST(TestLabel, parsing) {
  // \x06google
  std::vector<uint8_t> buf = {0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65};

  Label label;

  size_t s = parseLabel(buf.data(), buf.size(), &label);
  ASSERT_EQ(6, label.len);

  ASSERT_THAT(std::vector(label.str, label.str + label.len),
              testing::ElementsAreArray(buf.begin() + 1, buf.end()));
}

TEST(TestLabel, writing) {
  // \x06google
  std::vector<uint8_t> res = {0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65};

  Label label = {
      .len = 6,
      .str = res.data() + 1,
  };

  uint8_t got[512] = {0};

  size_t s = writeLabel(got, sizeof got, &label);

  ASSERT_EQ(s, res.size());

  ASSERT_THAT(std::vector(got, got + s),
              testing::ElementsAreArray(res.begin(), res.end()));
}

TEST(TestLabels, parsing) {
  // \x06google\x03com\x00
  uint8_t buf[12] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, 0x03, 0x63, 0x6f, 0x6d, 0x00,
  };
  Labels l;
  init_vector(&l);
  size_t s = parseLabels(buf, sizeof(buf), &l);

  ASSERT_EQ(2, len_vector(&l));

  Label label;
  get_vector(&l, 0, &label);

  ASSERT_THAT(std::vector(label.str, label.str + label.len),
              testing::ElementsAreArray(std::vector(buf + 1, buf + 7)));

  get_vector(&l, 1, &label);
  ASSERT_THAT(std::vector(label.str, label.str + label.len),
              testing::ElementsAreArray(std::vector(buf + 8, buf + 11)));

  free_vector(&l);
}

TEST(TestLabels, writing) {
  // \x06google\x03com\x00
  uint8_t buf[12] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, 0x03, 0x63, 0x6f, 0x6d, 0x00,
  };
  Labels l;
  init_vector(&l);
  size_t s = parseLabels(buf, sizeof(buf), &l);

  ASSERT_EQ(2, len_vector(&l));

  Label label;
  get_vector(&l, 0, &label);

  ASSERT_THAT(std::vector(label.str, label.str + label.len),
              testing::ElementsAreArray(std::vector(buf + 1, buf + 7)));

  get_vector(&l, 1, &label);
  ASSERT_THAT(std::vector(label.str, label.str + label.len),
              testing::ElementsAreArray(std::vector(buf + 8, buf + 11)));

  uint8_t got[512] = {0};

  s = writeLabels(got, sizeof got, &l);

  ASSERT_EQ(s, sizeof buf);

  ASSERT_THAT(std::vector(got, got + s),
              testing::ElementsAreArray(buf, buf + sizeof buf));

  free_vector(&l);
}
