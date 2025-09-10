#include <string.h>

#include "message.h"
#include "processing.h"
#include "utils.h"
#include "vector.h"

size_t handleQuestions(Message *msg, Questions *res) {
  (void)msg;
  Question q;
  initQuestion(&q);

  // codecrafters.io
  const char *name[] = {"codecrafters", "io"};
  for (size_t i = 0; i < (sizeof name / sizeof name[0]); i += 1) {
    Label l;
    l.str = (const uint8_t *)name[i];
    l.len = strlen(name[i]);
    push_vector(&q.name, l);
  }
  q.qtype = A;
  q.qclass = IN;

  push_vector(res, q);

  return len_vector(res);
}

size_t handleAnswers(Message *msg, Answers *res) {
  (void)msg;

  Answer a;
  initAnswer(&a);

  // codecrafters.io
  const char *name[] = {"codecrafters", "io"};
  for (size_t i = 0; i < (sizeof name / sizeof name[0]); i += 1) {
    Label l;
    l.str = (const uint8_t *)name[i];
    l.len = strlen(name[i]);
    push_vector(&a.name, l);
  }
  a.qtype = A;
  a.qclass = IN;
  a.ttl = 60;
  a.rdata.ardata = (ARData){.ip = {8, 8, 8, 8}};

  push_vector(res, a);

  return len_vector(res);
}

size_t processing(const uint8_t *bufIn, size_t bufInSize, uint8_t *bufOut,
                  size_t bufOutSize) {

  ASSERT(bufOutSize == 512);

  Message mIn = {0};
  initMessage(&mIn);
  (void)parseMessage(bufIn, bufInSize, &mIn);

  Message mOut = {0};
  initMessage(&mOut);

  mOut.header.id = mIn.header.id;
  mOut.header.qr = QRResponse;
  mOut.header.opcode = mIn.header.opcode;
  mOut.header.rd = mIn.header.rd;
  mOut.header.rcode =
      mIn.header.opcode == OpcodeQuery ? NoError : NotImplemented;

  size_t qdcount = handleQuestions(&mIn, &mOut.questions);

  mOut.header.qdcount = qdcount;

  size_t ancount = handleAnswers(&mIn, &mOut.answers);
  mOut.header.ancount = ancount;

  size_t s = writeMessage(bufOut, bufOutSize, &mOut);

  freeMessage(&mOut);
  freeMessage(&mIn);

  return s;
}
