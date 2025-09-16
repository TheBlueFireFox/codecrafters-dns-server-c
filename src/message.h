#ifndef MESSAGE_H
#define MESSAGE_H
#include <stddef.h>
#include <stdint.h>

#include "vector.h"

#define MESSAGE_SIZE 512

#define HEADER_SIZE 12

enum RCode {
  NoError = 0,
  NotImplemented = 4,
};

enum QR {
  QRQuery = 0,
  QRResponse = 1,
};

enum Opcode {
  OpcodeQuery = 0,
  OpcodeIQuery = 1,
  OpcodeStatus = 2,
};

//                                 1  1  1  1  1  1
//   0  1  2  3  4  5  6  7  8  9  0  1  2  3  4  5
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |                      ID                       |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |QR|   Opcode  |AA|TC|RD|RA|   Z    |   RCODE   |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |                    QDCOUNT                    |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |                    ANCOUNT                    |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |                    NSCOUNT                    |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
// |                    ARCOUNT                    |
// +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
struct Header {
  uint16_t id;
  uint8_t qr;
  uint8_t opcode;
  uint8_t aa;
  uint8_t tc;
  uint8_t rd;
  uint8_t ra;
  uint8_t z;
  uint8_t rcode;
  uint16_t qdcount;
  uint16_t ancount;
  uint16_t nscount;
  uint16_t arcount;
};

typedef struct Header Header;

size_t parseHeader(const uint8_t *const buf, Header *header);

size_t writeHeader(uint8_t *const buf, Header *header);

enum Type {
  A = 1,      // a host address
  NS = 2,     // an authoritative name server
  MD = 3,     // a mail destination (Obsolete - use MX)
  MF = 4,     // a mail forwarder (Obsolete - use MX)
  CNAME = 5,  // the canonical name for an alias
  SOA = 6,    // marks the start of a zone of authority
  MB = 7,     // a mailbox domain name (EXPERIMENTAL)
  MG = 8,     // a mail group member (EXPERIMENTAL)
  MR = 9,     // a mail rename domain name (EXPERIMENTAL)
  TNULL = 10, // a null RR (EXPERIMENTAL)
  WKS = 11,   // a well known service description
  PTR = 12,   // a domain name pointer
  HINFO = 13, // host information
  MINFO = 14, // mailbox or mail list information
  MX = 15,    // mail exchange
  TXT = 16,   // text strings
};

enum Class {
  IN = 1, // the Internet
  CS = 2, // the CSNET class (Obsolete - used only for examples in some obsolete
          // RFCs)
  CH = 3, // the CHAOS class
  HS = 4, // Hesiod [Dyer 87]

};

struct Label {
  size_t len;
  bool owned;
  union {
    const uint8_t *str;
    uint8_t *string;
  };
};

typedef struct Label Label;

void printLabel(Label *label);
void copyLabel(Label *src, Label *dst);

size_t parseLabel(const uint8_t *const buf, size_t bufSize, Label *label);

size_t writeLabel(uint8_t *const buf, size_t bufSize, Label *const label);

void initLabel(Label *label);
void freeLabel(Label *label);

typedef Vector(Label) Labels;

struct OffsetMap {
  size_t offsetMsg;
  size_t idxLabels;
  Labels *labels;
};

typedef struct OffsetMap OffsetMap;

typedef Vector(OffsetMap) OffsetMapping;

void initOffsetMapping(OffsetMapping *map);
void freeOffsetMapping(OffsetMapping *map);

bool isOffset(OffsetMapping *map, Labels *labels, size_t idxLabels,
              OffsetMap *om);

void pushOffset(OffsetMapping *map, Labels *labels, size_t idxLabels,
                size_t offsetMsg);

void initLabels(Labels *labels);
void freeLabels(Labels *labels);

void printLabels(Labels *labels);

size_t parseLabels(const uint8_t *const orgBuf, size_t orgSize,
                   const uint8_t *const buf, size_t bufSize, Labels *questions);

size_t writeLabels(const uint8_t *const orgBuf, uint8_t *const buf,
                   size_t bufSize, Labels *const questions, OffsetMapping *map);

//                                    1  1  1  1  1  1
//      0  1  2  3  4  5  6  7  8  9  0  1  2  3  4  5
//    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
//    |                                               |
//    /                     QNAME                     /
//    /                                               /
//    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
//    |                     QTYPE                     |
//    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
//    |                     QCLASS                    |
//    +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
struct Question {
  Labels name;
  uint16_t qtype;
  uint16_t qclass;
};

typedef struct Question Question;

void initQuestion(Question *question);
void freeQuestion(Question *question);

size_t parseQuestion(const uint8_t *const orgBuf, size_t orgSize,
                     const uint8_t *const buf, size_t bufSize,
                     Question *question);

size_t writeQuestion(const uint8_t *const orgBuf, uint8_t *const buf,
                     size_t bufSize, Question *const question,
                     OffsetMapping *map);

typedef Vector(Question) Questions;

void initQuestions(Questions *questions);
void freeQuestions(Questions *questions);

size_t parseQuestions(const uint8_t *const orgBuf, size_t orgSize,
                      const uint8_t *const buf, size_t bufSize,
                      Questions *questions, size_t qdcount);

size_t writeQuestions(const uint8_t *const orgBuf, uint8_t *const buf,
                      size_t bufSize, Questions *const questions,
                      OffsetMapping *map);

struct ARData {
  uint8_t ip[4];
};

typedef struct ARData ARData;

size_t parseARData(const uint8_t *const buf, size_t bufSize,
                   ARData *const data);
size_t writeARData(uint8_t *const buf, size_t bufSize, ARData *data);

struct Answer {
  Labels name;
  uint16_t qtype;
  uint16_t qclass;
  uint32_t ttl;
  uint16_t rdlength;
  union {
    ARData ardata;
  } rdata;
};

typedef struct Answer Answer;

void initAnswer(Answer *answer);
void freeAnswer(Answer *answer);

size_t parseAnswer(const uint8_t *const orgBuf, size_t orgSize,
                   const uint8_t *const buf, size_t bufSize,
                   Answer *const answer);

size_t writeAnswer(const uint8_t *const orgBuf, uint8_t *const buf,
                   size_t bufSize, Answer *const answer, OffsetMapping *map);

typedef Vector(Answer) Answers;

void initAnswers(Answers *answers);
void freeAnswers(Answers *answers);

size_t parseAnswers(const uint8_t *const orgBuf, size_t orgSize,
                    const uint8_t *const buf, size_t bufSize, Answers *answers,
                    size_t ancount);

size_t writeAnswers(const uint8_t *const orgBuf, uint8_t *const buf,
                    size_t bufSize, Answers *const answers, OffsetMapping *map);

struct Message {
  Header header;
  Questions questions;
  Answers answers;
};

typedef struct Message Message;

void initMessage(Message *message);
void freeMessage(Message *message);

size_t parseMessage(const uint8_t *const buf, size_t bufSize, Message *message);

size_t writeMessage(uint8_t *const buf, size_t bufSize, Message *const message);

#endif
