#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "message.h"
#include "processing.h"
#include "utils.h"
#include "vector.h"

static void handleQuestion(Message *msg, size_t idxQ, Question *qn) {
  Question q;
  get_vector(&msg->questions, idxQ, &q);

  for (size_t i = 0; i < len_vector(&q.name); i += 1) {
    Label l;
    initLabel(&l);
    get_vector(&q.name, i, &l);
    push_vector(&qn->name, l);
  }
  qn->qtype = q.qtype;
  qn->qclass = q.qclass;
}

static size_t handleQuestions(Message *msg, Questions *res) {
  for (size_t i = 0; i < len_vector(&msg->questions); i += 1) {
    Question qn;
    initQuestion(&qn);
    handleQuestion(msg, i, &qn);

    push_vector(res, qn);
  }
  return len_vector(res);
}

static void msgSetupHeader(Message *mIn, Message *mOut) {
  mOut->header.id = mIn->header.id;
  mOut->header.qr = QRResponse;
  mOut->header.opcode = mIn->header.opcode;
  mOut->header.rd = mIn->header.rd;
  mOut->header.rcode =
      mIn->header.opcode == OpcodeQuery ? NoError : NotImplemented;
}

static size_t forwardMsg(ForwardServerAddr *fsa, uint8_t *buf, size_t msgSize,
                         size_t bufSize) {

  printf("Forward Sending :\n");
  printHex(buf, msgSize);

  ssize_t nrSend =
      sendto(fsa->udpServer, buf, msgSize, 0, fsa->serverAddr->ai_addr,
             fsa->serverAddr->ai_addrlen);

  ASSERT(nrSend != -1);
  ASSERT((size_t)nrSend == msgSize);

  struct sockaddr *addr = NULL;
  socklen_t len = 0;

  ssize_t nrRecv = recvfrom(fsa->udpServer, buf, bufSize, 0, addr, &len);

  printf("Forward Received :\n");
  printHex(buf, nrRecv);
  return nrRecv;
}

static void copyAnswer(Answer *src, Answer *dest) {
  for (size_t i = 0; i < len_vector(&src->name); i += 1) {
    Label l;
    initLabel(&l);

    get_vector(&src->name, i, &l);

    const uint8_t *ptr = l.str;

    l.string = malloc(l.len);
    ASSERT(l.string != NULL);

    memcpy(l.string, ptr, l.len);

    l.owned = true;

    push_vector(&dest->name, l);
  }

  dest->qtype = src->qtype;
  dest->qclass = src->qclass;
  dest->ttl = src->ttl;
  dest->rdlength = src->rdlength;
  dest->rdata = src->rdata;
}

static size_t handleAnswers(Message *msg, Answers *res,
                            ForwardServerAddr *fsa) {
  for (size_t i = 0; i < len_vector(&msg->questions); i += 1) {
    // 1) create Message out (via current question)
    Message mOut, mIn;
    initMessage(&mIn);
    initMessage(&mOut);
    // 1.1) setup Message mIn Header
    msgSetupHeader(msg, &mOut);
    msg->header.id += 1 * (1 + i);

    // 1.2) setup Question
    Question q;
    handleQuestion(msg, i, &q);
    push_vector(&mOut.questions, q);
    mOut.header.qdcount = len_vector(&mOut.questions);
    mOut.header.qr = QRQuery;

    uint8_t buf[MESSAGE_SIZE] = {0};
    size_t msgSize = writeMessage(buf, MESSAGE_SIZE, &mOut);

    // 2) send Message to forward server
    // 3) get Message from forward server
    msgSize = forwardMsg(fsa, buf, msgSize, MESSAGE_SIZE);

    ASSERT(msgSize >= 1);

    // 4) parse Message mIn
    parseMessage(buf, msgSize, &mIn);

    // 5) get Message mIn answer
    for (each_vector(a, &mIn.answers)) {
      // 6) copy answer into res
      Answer an;
      initAnswer(&an);
      copyAnswer(a, &an);
      push_vector(res, an);
    }

    freeMessage(&mOut);
    freeMessage(&mIn);
  }
  return msg->header.qdcount;
}

size_t processing(const uint8_t *bufIn, size_t bufInSize, uint8_t *bufOut,
                  size_t bufOutSize, ForwardServerAddr *fsa) {

  ASSERT(bufOutSize == 512);

  Message mIn = {0};
  initMessage(&mIn);
  (void)parseMessage(bufIn, bufInSize, &mIn);

  Message mOut = {0};
  initMessage(&mOut);

  msgSetupHeader(&mIn, &mOut);

  size_t qdcount = handleQuestions(&mIn, &mOut.questions);

  mOut.header.qdcount = qdcount;

  size_t ancount = handleAnswers(&mIn, &mOut.answers, fsa);
  mOut.header.ancount = ancount;

  size_t s = writeMessage(bufOut, bufOutSize, &mOut);

  freeMessage(&mOut);
  freeMessage(&mIn);

  return s;
}
