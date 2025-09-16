#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "message.h"
#include "utils.h"
#include "vector.h"

uint16_t toHost(uint16_t x) { return (x >> 8) | (x << 8); }

#define toHostM(buf, off) toHost(*(const uint16_t *const)(buf + off))

#define getM(buf, off, x, m) (*(buf + off) >> x) & m
#define getV(buf, off, x) getM(buf, off, x, 0x01)

#define getUint16(buf, off) (((uint16_t)buf[off]) << 8) | buf[off + 1]
#define getUint32(buf, off)                                                    \
  (((uint32_t)buf[off]) << 24) | (((uint32_t)buf[off + 1]) << 16) |            \
      (((uint32_t)buf[off + 2]) << 8) | buf[off + 3]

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

  if ((buf[0] & LabelPtrMask) == 0) {
    return 0;
  }

  ASSERT((buf[0] & LabelPtrMask) == LabelPtrMask);

  uint16_t off = (buf[0] & (~LabelPtrMask));
  off <<= 8;
  off |= buf[1];
  return off;
}

void printLabel(Label *label) {
  const uint8_t *ptr = label->owned ? label->string : label->str;

  for (size_t i = 0; i < label->len; i += 1) {
    printf("%c", ptr[i]);
  }
}

void copyLabel(Label *src, Label *dst) {

  dst->string = malloc(src->len);
  ASSERT(dst->string != NULL);
  memcpy(dst->string, src->str, src->len);

  dst->len = src->len;
  dst->owned = true;
}

size_t parseLabel(const uint8_t *const buf, size_t bufSize, Label *label) {
  ASSERT(buf[0] != 0);
  ASSERT((buf[0] & LabelPtrMask) == 0);
  ASSERT(buf[0] < bufSize);

  label->len = buf[0];
  label->str = buf + 1;
  label->owned = false;

  return label->len + 1;
}

size_t writeLabel(uint8_t *const buf, size_t bufSize, Label *const label) {
  size_t len = label->len + 1;
  ASSERT(bufSize >= len);

  buf[0] = (uint8_t)label->len;

  const uint8_t *ptr = label->owned ? label->string : label->str;

  memcpy(buf + 1, ptr, label->len);

  return len;
}

void initLabel(Label *label) {
  label->owned = false;
  label->str = NULL;
  label->len = 0;
}

void freeLabel(Label *label) {
  if (label->owned) {
    free(label->string);
  }
}

void initLabels(Labels *labels) { init_vector(labels); }

void freeLabels(Labels *labels) {
  for (each_vector(l, labels)) {
    freeLabel(l);
  }
  free_vector(labels);
}

void printLabels(Labels *labels) {
  for (each_vector(l, labels)) {
    printLabel(l);
  }
}

size_t parseLabels(const uint8_t *const orgBuf, size_t orgSize,
                   const uint8_t *const buf, size_t bufSize, Labels *labels) {
  size_t i = 0;
  while (buf[i] != '\0') {
    size_t off = isLabelPtr(buf + i, bufSize - i);

    if (off) {
      parseLabels(orgBuf, orgSize, orgBuf + off, orgSize - off, labels);
      i += 2;
      return i;
    }

    Label l;
    initLabel(&l);

    size_t s = parseLabel(buf + i, bufSize - i, &l);
    push_vector(labels, l);
    i += s;
  }

  return i + 1;
}

size_t writeLabels(const uint8_t *const orgBuf, uint8_t *const buf,
                   size_t bufSize, Labels *const labels, OffsetMapping *map) {
  size_t off = 0;
  for (size_t idx = 0; idx < len_vector(labels); idx++) {
    Label l;
    initLabel(&l);

    get_vector(labels, idx, &l);

    OffsetMap om = {0};
    if (isOffset(map, labels, idx, &om)) {
      buf[off] = 0xc0 | (uint8_t)(om.offsetMsg >> 8);
      buf[off + 1] = (uint8_t)om.offsetMsg;
      off += 2;
      return off;
    }

    size_t s = writeLabel(buf + off, bufSize - off, &l);

    pushOffset(map, labels, idx, buf - orgBuf);

    off += s;
  }

  buf[off] = '\0';

  return off + 1;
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

size_t writeQuestion(const uint8_t *const orgBuf, uint8_t *const buf,
                     size_t bufSize, Question *const question,
                     OffsetMapping *map) {

  size_t s = writeLabels(orgBuf, buf, bufSize, &question->name, map);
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

size_t writeQuestions(const uint8_t *const orgBuf, uint8_t *const buf,
                      size_t bufSize, Questions *const questions,
                      OffsetMapping *map) {
  size_t off = 0;
  for (each_vector(q, questions)) {
    off += writeQuestion(orgBuf, buf + off, bufSize - off, q, map);
  }

  return off;
}

size_t parseARData(const uint8_t *const buf, size_t bufSize,
                   ARData *const data) {
  ASSERT(bufSize >= 4);

  for (size_t i = 0; i < 4; i += 1) {
    data->ip[i] = buf[i];
  }

  return 4;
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

size_t parseAnswer(const uint8_t *const orgBuf, size_t orgBufSize,
                   const uint8_t *const buf, size_t bufSize,
                   Answer *const answer) {
  size_t s = parseLabels(orgBuf, orgBufSize, buf, bufSize, &answer->name);
  ASSERT(bufSize - s >= 12);
  answer->qtype = getUint16(buf, s);
  s += 2;
  answer->qclass = getUint16(buf, s);
  s += 2;
  answer->ttl = getUint32(buf, s);
  s += 4;
  answer->rdlength = getUint16(buf, s);
  s += 2;

  switch (answer->qtype) {
  case A:
    s += parseARData(buf + s, bufSize - s, &answer->rdata.ardata);
    break;
  default:
    printf("Unsupported type %d\n", answer->qtype);
    return 0;
  }

  return s;
}

size_t writeAnswer(const uint8_t *const orgBuf, uint8_t *const buf,
                   size_t bufSize, Answer *const answer, OffsetMapping *map) {

  size_t s = writeLabels(orgBuf, buf, bufSize, &answer->name, map);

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
    printf("Unsupported type %d\n", answer->qtype);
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

size_t parseAnswers(const uint8_t *const orgBuf, size_t orgSize,
                    const uint8_t *const buf, size_t bufSize, Answers *answers,
                    size_t ancount) {

  size_t off = 0;
  for (size_t i = 0; i < ancount; i += 1) {
    Answer a;
    initAnswer(&a);
    off += parseAnswer(orgBuf, orgSize, buf + off, bufSize - off, &a);
    if (off == 0) {
      freeAnswer(&a);
      return 0;
    }
    push_vector(answers, a);
  }

  return off;
}

size_t writeAnswers(const uint8_t *const orgBuf, uint8_t *const buf,
                    size_t bufSize, Answers *const answers,
                    OffsetMapping *map) {
  size_t off = 0;
  for (each_vector(a, answers)) {
    off += writeAnswer(orgBuf, buf + off, bufSize - off, a, map);
  }

  return off;
}

void initMessage(Message *message) {
  message->header = (Header){0};
  initQuestions(&message->questions);
  initAnswers(&message->answers);
}

void freeMessage(Message *message) {
  freeAnswers(&message->answers);
  freeQuestions(&message->questions);
}

size_t parseMessage(const uint8_t *const buf, size_t bufSize,
                    Message *message) {

  ASSERT(bufSize >= HEADER_SIZE);

  size_t hSize = parseHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);

  size_t qSize = parseQuestions(buf, bufSize, buf + hSize, bufSize - hSize,
                                &message->questions, message->header.qdcount);

  size_t aSize =
      parseAnswers(buf, bufSize, buf + hSize + qSize, bufSize - hSize - qSize,
                   &message->answers, message->header.ancount);

  return hSize + qSize + aSize;
}

size_t writeMessage(uint8_t *const buf, size_t bufSize,
                    Message *const message) {
  ASSERT(bufSize >= MESSAGE_SIZE);
  OffsetMapping om;
  initOffsetMapping(&om);

  size_t hSize = writeHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);

  size_t qSize = writeQuestions(buf, buf + hSize, bufSize - hSize,
                                &message->questions, &om);

  size_t aSize = writeAnswers(buf, buf + hSize + qSize, bufSize - hSize - qSize,
                              &message->answers, &om);

  freeOffsetMapping(&om);
  return hSize + qSize + aSize;
}

void initOffsetMapping(OffsetMapping *map) { init_vector(map); }
void freeOffsetMapping(OffsetMapping *map) { free_vector(map); }

bool isOffset(OffsetMapping *map, Labels *labels, size_t idxLabels,
              OffsetMap *om) {
  for (each_vector(m, map)) {

    if (len_vector(m->labels) - m->idxLabels !=
        len_vector(labels) - idxLabels) {
      continue;
    }
    bool done = true;

    for (size_t idxM = m->idxLabels, idxL = idxLabels;
         idxL < len_vector(labels) && idxM < len_vector(m->labels);
         idxL += 1, idxM += 1) {

      Label ml, pl;
      initLabel(&ml);
      initLabel(&pl);

      get_vector(m->labels, idxM, &ml);
      get_vector(labels, idxL, &pl);

      if (ml.len != pl.len) {
        done = false;
        break;
      }

      const uint8_t *mptr = ml.owned ? ml.str : ml.string;
      const uint8_t *pptr = pl.owned ? pl.str : pl.string;

      if (memcmp(mptr, pptr, pl.len) != 0) {
        done = false;
        break;
      }
    }

    if (done) {
      *om = *m;
      return true;
    }
  }
  return false;
}

void pushOffset(OffsetMapping *map, Labels *labels, size_t idxLabels,
                size_t offsetMsg) {
  OffsetMap om = {
      .idxLabels = idxLabels,
      .labels = labels,
      .offsetMsg = offsetMsg,
  };

  push_vector(map, om);
}
