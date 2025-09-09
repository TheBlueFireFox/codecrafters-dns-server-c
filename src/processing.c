#include "processing.h"
#include "message.h"
#include "utils.h"

size_t processing(const uint8_t *bufIn, size_t bufInSize, uint8_t *bufOut,
                  size_t bufOutSize) {

  ASSERT(bufOutSize == 512);

  Message mIn = {0};
  (void)parseMessage(bufIn, bufInSize, &mIn);

  Message mOut = {0};
  mOut.header.id = mIn.header.id;
  mOut.header.qr = Response;
  mOut.header.opcode = mIn.header.opcode;
  mOut.header.rd = NoError;

  return writeMessage(bufOut, bufOutSize, &mOut);
}
