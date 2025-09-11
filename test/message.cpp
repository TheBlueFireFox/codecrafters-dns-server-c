#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

extern "C" {
#include "message.h"
#include "vector.h"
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

void testLabel(Label *label, size_t size, const uint8_t *startBuf,
               const uint8_t *endBuf) {
  ASSERT_EQ(size, label->len);

  ASSERT_THAT(std::vector(label->str, label->str + label->len),
              testing::ElementsAreArray(startBuf, endBuf));
}

TEST(TestLabel, parsing) {
  // \x06google
  std::vector<uint8_t> buf = {0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65};

  Label label;

  parseLabel(buf.data(), buf.size(), &label);
  testLabel(&label, 6, buf.data() + 1, buf.data() + buf.size());
}

TEST(TestLabel, writing) {
  // \x06google
  std::vector<uint8_t> res = {0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65};

  Label label = {
      6,
      res.data() + 1,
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
  parseLabels(buf, sizeof(buf), buf, sizeof(buf), &l);

  ASSERT_EQ(2, len_vector(&l));

  Label label;
  get_vector(&l, 0, &label);

  testLabel(&label, 6, buf + 1, buf + 7);

  get_vector(&l, 1, &label);
  testLabel(&label, 3, buf + 8, buf + 11);

  free_vector(&l);
}

TEST(TestLabels, DISABLED_multiParsing) {
  // \x06google\x03com\x06google\x03ch\x00
  uint8_t buf[] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, // google
      0x03, 0x63, 0x6f, 0x6d,                   // com
      0xc0, 0x00,                               // ptr to start
      0x02, 0x63, 0x68,                         // ch
      0x00,                                     // done
  };
  Labels l;
  init_vector(&l);
  parseLabels(buf, sizeof(buf), buf, sizeof(buf), &l);

  ASSERT_EQ(4, len_vector(&l));

  Label label;
  get_vector(&l, 0, &label);

  testLabel(&label, 6, buf + 1, buf + 7);

  get_vector(&l, 1, &label);
  testLabel(&label, 3, buf + 8, buf + 11);

  get_vector(&l, 2, &label);
  testLabel(&label, 6, buf + 1, buf + 7);

  get_vector(&l, 3, &label);
  testLabel(&label, 2, buf + 14, buf + 16);

  free_vector(&l);
}

TEST(TestLabels, writing) {
  // \x06google\x03com\x00
  uint8_t buf[12] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, 0x03, 0x63, 0x6f, 0x6d, 0x00,
  };
  Labels l;
  init_vector(&l);
  size_t s = parseLabels(buf, sizeof(buf), buf, sizeof(buf), &l);

  ASSERT_EQ(2, len_vector(&l));

  Label label;
  get_vector(&l, 0, &label);
  testLabel(&label, 6, buf + 1, buf + 7);

  get_vector(&l, 1, &label);
  testLabel(&label, 3, buf + 8, buf + 11);

  uint8_t got[512] = {0};

  s = writeLabels(got, sizeof got, &l);

  ASSERT_EQ(s, sizeof buf);

  ASSERT_THAT(std::vector(got, got + s),
              testing::ElementsAreArray(buf, buf + sizeof buf));

  free_vector(&l);
}

TEST(TestQuestion, parsing) {
  // \x06google\x03com\x00
  Question msg;
  initQuestion(&msg);

  uint8_t buf[] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, // google
      0x03, 0x63, 0x6f, 0x6d,                   // com
      0x00,                                     // done
      0x00, 0x01,                               // type
      0x00, 0x01                                // class
  };
  size_t s = parseQuestion(buf, sizeof(buf), buf, sizeof(buf), &msg);

  ASSERT_EQ(s, sizeof buf);

  ASSERT_EQ(2, len_vector(&msg.name));

  ASSERT_EQ(msg.qtype, A);
  ASSERT_EQ(msg.qclass, IN);

  freeQuestion(&msg);
}

void setupQuestion(Question *q, std::vector<std::string> &strs) {
  initQuestion(q);
  q->qtype = A;
  q->qclass = IN;

  for (const auto &p : strs) {
    Label label;
    label.str = (const uint8_t *)p.data();
    label.len = p.size();
    push_vector(&q->name, label);
  }
}

TEST(TestQuestion, writing) {
  // \x06google\x03com\x00
  const uint8_t exp[] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, // google
      0x03, 0x63, 0x6f, 0x6d,                   // com
      0x00,                                     // done
      0x00, 0x01,                               // type
      0x00, 0x01                                // class
  };

  std::vector<std::string> strs = {"google", "com"};
  Question q;
  setupQuestion(&q, strs);

  uint8_t buf[512] = {0};

  size_t s = writeQuestion(buf, sizeof buf, &q);

  EXPECT_EQ(s, sizeof exp);

  ASSERT_THAT(std::vector(buf, buf + s),
              testing::ElementsAreArray(exp, exp + sizeof exp));

  freeQuestion(&q);
}

TEST(TestQuestions, writing) {
  // \x06google\x03com\x00
  const uint8_t exp[] = {
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, // google
      0x03, 0x63, 0x6f, 0x6d,                   // com
      0x00,                                     // done
      0x00, 0x01,                               // type
      0x00, 0x01,                               // class
      0x06, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, // google
      0x02, 0x63, 0x68,                         // ch
      0x00,                                     // done
      0x00, 0x01,                               // type
      0x00, 0x01                                // class
  };

  Questions questions;
  initQuestions(&questions);

  std::vector<std::string> strs = {"google", "com"};
  Question q;
  setupQuestion(&q, strs);
  push_vector(&questions, q);

  std::vector<std::string> strs2 = {"google", "ch"};
  setupQuestion(&q, strs2);
  push_vector(&questions, q);

  uint8_t buf[512] = {0};

  size_t s = writeQuestions(buf, sizeof buf, &questions);

  EXPECT_EQ(s, sizeof exp);

  ASSERT_THAT(std::vector(buf, buf + s),
              testing::ElementsAreArray(exp, exp + sizeof exp));

  freeQuestions(&questions);
}

TEST(TestMessage, parse) {
  // Sending Request: (Messages with >>> prefix are part of this log)
  // >>> ;; opcode: QUERY, status: NOERROR, id: 34441
  // >>> ;; flags: rd; QUERY: 2, ANSWER: 0, AUTHORITY: 0, ADDITIONAL: 0
  // >>>
  // >>> ;; QUESTION SECTION:
  // >>> ;abc.longassdomainname.com.  IN       A
  // >>> ;def.longassdomainname.com.  IN       A

  const uint8_t send[] = {
      0x86, 0x89, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00,       // header
      0x03, 0x61, 0x62, 0x63, // abc
      0x11, 0x6c, 0x6f, 0x6e, 0x67, 0x61, 0x73, 0x73, 0x64,
      0x6f, 0x6d, 0x61, 0x69, 0x6e, 0x6e, 0x61, 0x6d, 0x65, // longassdomainname
      0x03, 0x63, 0x6f, 0x6d,                               // com
      0x00,                                                 // done labels
      0x00, 0x01,                                           // type
      0x00, 0x01,                                           // class
      0x03, 0x64, 0x65, 0x66,                               // def
      0xc0, 0x10,                                           // ptr to 0x10
      0x00, 0x01,                                           // type
      0x00, 0x01,                                           // class
  };
  Message msg;
  initMessage(&msg);
  size_t msgSize = parseMessage(send, sizeof send, &msg);

  ASSERT_EQ(msgSize, sizeof send);
}
