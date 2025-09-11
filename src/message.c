#include <stdio.h>
#include <string.h>

#include "message.h"
#include "utils.h"
#include "vector.h"

uint16_t toHost(uint16_t x) { return (x >> 8) | (x << 8); }

#define toHostM(buf, off) toHost(*(const uint16_t *const)(buf + off))

#define getM(buf, off, x, m) (*(buf + off) >> x) & m
#define getV(buf, off, x) getM(buf, off, x, 0x01)

#define writeUint16(buf, off, v)                                               \
  buf[off] = (uint8_t)(v >> 8);                                                \
  buf[off + 1] = (uint8_t)v;

#define writeUint32(buf, off, v)                                               \
  buf[off] = (uint8_t)(v >> (8 * 3));                                          \
  buf[off + 1] = (uint8_t)(v >> (8 * 2));                                      \
  buf[off + 2] = (uint8_t)(v >> (8 * 1));                                      \
  buf[off + 3] = (uint8_t)v;

size_t parseHeader(const uint8_t *const buf, Header *header) {
  // 0
  header->id = toHostM(buf, 0);
  // 2
  header->rd = getV(buf, 2, 0);
  header->tc = getV(buf, 2, 1);
  header->aa = getV(buf, 2, 2);
  header->opcode = getM(buf, 2, 3, 0x0F);
  header->qr = getV(buf, 2, 7);
  // 3
  header->rcode = getM(buf, 3, 0, 0x0F);
  header->z = getM(buf, 3, 4, 0x07);
  header->ra = getV(buf, 7, 0);
  // 4
  header->qdcount = toHostM(buf, 4);
  // 6
  header->ancount = toHostM(buf, 6);
  // 6
  header->nscount = toHostM(buf, 8);
  // 6
  header->arcount = toHostM(buf, 10);

  return HEADER_SIZE;
}

size_t writeHeader(uint8_t *const buf, Header *const header) {
  // 0
  writeUint16(buf, 0, header->id);
  // 2
  uint8_t p1 = 0;
  p1 = (p1 << 1) | header->qr;
  p1 = (p1 << 4) | header->opcode;
  p1 = (p1 << 1) | header->aa;
  p1 = (p1 << 1) | header->tc;
  p1 = (p1 << 1) | header->rd;
  buf[2] = p1;
  // 3
  uint8_t p2 = 0;
  p2 = (p2 << 1) | header->ra;
  p2 = (p2 << 3) | header->z;
  p2 = (p2 << 4) | header->rcode;
  buf[3] = p2;
  writeUint16(buf, 4, header->qdcount);
  writeUint16(buf, 6, header->ancount);
  writeUint16(buf, 8, header->nscount);
  writeUint16(buf, 10, header->arcount);

  return HEADER_SIZE;
}
const uint8_t LabelPtrMask = (0b11 << 6);

static size_t isLabelPtr(const uint8_t *const buf, size_t bufSize) {
  ASSERT(bufSize >= 2);
  if (!(buf[0] & LabelPtrMask)) {
    return 0;
  }
  uint16_t off = (buf[0] & (~LabelPtrMask));
  off <<= 8;
  off |= buf[1];
  return off;
}

size_t parseLabel(const uint8_t *const buf, size_t bufSize, Label *label) {
  if (buf[0] == 0) {
    return 0;
  }

  ASSERT(!(buf[0] & LabelPtrMask));
  ASSERT(buf[0] < bufSize);

  label->len = buf[0];
  label->str = buf + 1;

  return label->len + 1;
}

size_t writeLabel(uint8_t *const buf, size_t bufSize, Label *const label) {
  size_t len = label->len + 1;
  ASSERT(bufSize >= len);

  buf[0] = (uint8_t)label->len;

  memcpy(buf + 1, label->str, label->len);

  return len;
}

void initLabels(Labels *labels) { init_vector(labels); }

void freeLabels(Labels *labels) { free_vector(labels); }

size_t parseLabels(const uint8_t *const orgBuf, size_t orgSize,
                   const uint8_t *const buf, size_t bufSize, Labels *labels) {
  size_t i = 0;
  while (buf[i] != '\0') {
    Label l;
    size_t off = isLabelPtr(buf + i, bufSize - i);

    if (off) {
      parseLabels(orgBuf, orgSize, orgBuf + off, bufSize - off, labels);
      i += 2;
      return i;
    }

    size_t s = parseLabel(buf + i, bufSize - i, &l);
    push_vector(labels, l);
    i += s;
  }

  return i + 1;
}

size_t writeLabels(uint8_t *const buf, size_t bufSize,
                   Labels *const questions) {
  size_t i = 0;
  for (each_vector(l, questions)) {
    size_t s = writeLabel(buf + i, bufSize - i, l);
    i += s;
  }

  buf[i] = '\0';

  return i + 1;
}

void initQuestion(Question *question) { initLabels(&question->name); }
void freeQuestion(Question *question) { freeLabels(&question->name); }

size_t parseQuestion(const uint8_t *const orgBuf, size_t orgSize,
                     const uint8_t *const buf, size_t bufSize,
                     Question *question) {
  size_t s = parseLabels(orgBuf, orgSize, buf, bufSize, &question->name);
  ASSERT(bufSize >= s + 4);

  question->qtype = toHostM(buf, s);
  question->qclass = toHostM(buf, s + 2);

  return s + 4;
}

size_t writeQuestion(uint8_t *const buf, size_t bufSize,
                     Question *const question) {

  size_t s = writeLabels(buf, bufSize, &question->name);
  ASSERT(bufSize >= s + 4);

  writeUint16(buf, s, question->qtype);
  writeUint16(buf, s + 2, question->qclass);

  return s + 4;
}

void initQuestions(Questions *questions) { init_vector(questions); }
void freeQuestions(Questions *questions) {
  for (each_vector(q, questions)) {
    freeQuestion(q);
  }

  free_vector(questions);
}

size_t parseQuestions(const uint8_t *const orgBuf, size_t orgSize,
                      const uint8_t *const buf, size_t bufSize,
                      Questions *questions, size_t qdcount) {
  size_t off = 0;
  for (size_t i = 0; i < qdcount; i += 1) {
    Question q;
    initQuestion(&q);
    off += parseQuestion(orgBuf, orgSize, buf + off, bufSize - off, &q);
    push_vector(questions, q);
  }

  return off;
}

size_t writeQuestions(uint8_t *const buf, size_t bufSize,
                      Questions *const questions) {
  size_t off = 0;
  for (each_vector(q, questions)) {
    off += writeQuestion(buf + off, bufSize - off, q);
  }

  return off;
}

size_t writeARData(uint8_t *const buf, size_t bufSize, ARData *data) {
  ASSERT(bufSize >= 4);

  for (size_t i = 0; i < 4; i += 1) {
    buf[i] = data->ip[i];
  }

  return 4;
}

void initAnswer(Answer *answer) { initLabels(&answer->name); }
void freeAnswer(Answer *answer) { freeLabels(&answer->name); }

size_t writeAnswer(uint8_t *const buf, size_t bufSize, Answer *const answer) {
  size_t s = writeLabels(buf, bufSize, &answer->name);

  ASSERT(bufSize - s >= 12);

  writeUint16(buf, s, answer->qtype);
  s += 2;

  writeUint16(buf, s, answer->qclass);
  s += 2;

  writeUint32(buf, s, answer->ttl);
  s += 4;

  // for rdlength
  s += 2;

  size_t rdlength = 0;

  switch (answer->qtype) {
  case A:
    rdlength = writeARData(buf + s, bufSize - s, &answer->rdata.ardata);
    break;
  default:
    printf("Unsupported type %d", answer->qtype);
    return 0;
  }

  answer->rdlength = rdlength;

  writeUint16(buf, s - 2, answer->rdlength);

  return s + rdlength;
}

void initAnswers(Answers *answers) { init_vector(answers); }
void freeAnswers(Answers *answers) {
  for (each_vector(a, answers)) {
    freeAnswer(a);
  }
  free_vector(answers);
}

size_t writeAnswers(uint8_t *const buf, size_t bufSize,
                    Answers *const answers) {
  size_t off = 0;
  for (each_vector(a, answers)) {
    off += writeAnswer(buf + off, bufSize - off, a);
  }

  return off;
}

void initMessage(Message *message) {
  message->header = (Header){0};
  initQuestions(&message->questions);
  initAnswers(&message->answers);
}

void freeMessage(Message *message) {
  freeQuestions(&message->questions);
  freeAnswers(&message->answers);
}

size_t parseMessage(const uint8_t *const buf, size_t bufSize,
                    Message *message) {

  ASSERT(bufSize >= HEADER_SIZE);

  size_t hSize = parseHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);
  size_t qSize = parseQuestions(buf, bufSize, buf + hSize, bufSize - hSize,
                                &message->questions, message->header.qdcount);

  return hSize + qSize;
}

size_t writeMessage(uint8_t *const buf, size_t bufSize,
                    Message *const message) {
  ASSERT(bufSize >= MESSAGE_SIZE);

  size_t hSize = writeHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);

  size_t qSize =
      writeQuestions(buf + hSize, bufSize - hSize, &message->questions);

  size_t aSize = writeAnswers(buf + hSize + qSize, bufSize - hSize - qSize,
                              &message->answers);

  return hSize + qSize + aSize;
}
