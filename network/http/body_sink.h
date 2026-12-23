#ifndef BMX_NETWORK_HTTP_BODY_SINK_H
#define BMX_NETWORK_HTTP_BODY_SINK_H
#include "network/io/result.h"
namespace bmx {
namespace network {
namespace http {
// Progress consumes 1..size bytes; PendingWrite consumes none. Errors are
// terminal. Callbacks must not retain the buffer or call into another core.
class BodySink {
   public:
    virtual ~BodySink() {}
    virtual io::IoResult WriteSome(const uint8_t* data, size_t size) = 0;
};
}  // namespace http
}  // namespace network
}  // namespace bmx
#endif
