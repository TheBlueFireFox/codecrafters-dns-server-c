#include "message.h"
#include "utils.h"

uint16_t toHost(uint16_t x) { return (x >> 8) | (x << 8); }

#define toHostM(buf, off) toHost(*(const uint16_t *const)(buf + off))

#define getM(buf, off, x, m) (*(buf + off) >> x) & m
#define getV(buf, off, x) getM(buf, off, x, 0x01)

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

#define writeUint16(buf, off, v)                                               \
  buf[off] = (uint8_t)(v >> 8);                                                \
  buf[off + 1] = (uint8_t)v;

size_t writeHeader(uint8_t *const buf, const Header *header) {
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

size_t parseMessage(const uint8_t *const buf, size_t bufSize,
                    Message *message) {

  ASSERT(bufSize >= HEADER_SIZE);

  size_t hSize = parseHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);

  // TODO: parse questions
  return hSize;
}

size_t writeMessage(uint8_t *const buf, size_t bufSize,
                    const Message *message) {
  ASSERT(bufSize >= MESSAGE_SIZE);

  size_t hSize = writeHeader(buf, &message->header);
  ASSERT(hSize == HEADER_SIZE);

  // TODO: write questions

  return hSize;
}
