#include <string.h>

#include "message.h"
#include "utils.h"
#include "vector.h"

size_t handleQuestions(Message *msg, Questions *res) {
  for (each_vector(q, &msg->questions)) {
    Question qn;
    initQuestion(&qn);
    for (size_t i = 0; i < len_vector(&q->name); i += 1) {
      Label l;
      get_vector(&q->name, i, &l);
      push_vector(&qn.name, l);
    }
    qn.qtype = q->qtype;
    qn.qclass = q->qclass;
    push_vector(res, qn);
  }
  return len_vector(res);
}

size_t handleAnswers(Message *msg, Answers *res) {
  for (each_vector(q, &msg->questions)) {
    Answer a;
    initAnswer(&a);

    // codecrafters.io
    for (size_t i = 0; i < len_vector(&q->name); i += 1) {
      Label l;
      get_vector(&q->name, i, &l);
      push_vector(&a.name, l);
    }
    a.qtype = A;
    a.qclass = IN;
    a.ttl = 60;
    a.rdata.ardata = (ARData){.ip = {8, 8, 8, 8}};

    push_vector(res, a);
  }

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
