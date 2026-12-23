#ifndef BMX_NETWORK_IO_TCP_STREAM_H
#define BMX_NETWORK_IO_TCP_STREAM_H
#include "byte_stream.h"
namespace bmx { namespace network { namespace io {
class TcpStream : public ByteStream {
public:
    virtual IoResult BeginConnect(const char *host, uint16_t port,
                                  const OperationContext &context) = 0;
    virtual IoResult PollConnect(const OperationContext &context) = 0;
};
// Production owner-core factory and clock; the RS232 ring facade depends on
// this seam, while host tests supply a controlled transport.
TcpStream *CreateNetworkTcpStream();
uint64_t NetworkMonotonicMicroseconds();
}}}
#endif
