#ifndef BMX_NETWORK_IO_BYTE_STREAM_H
#define BMX_NETWORK_IO_BYTE_STREAM_H

#include "deadline.h"
#include "result.h"

namespace bmx { namespace network { namespace io {

// Snapshot supplied by the owner on every call. No pointer is retained.
// A null deadline permits an indefinitely open stream (e.g. a modem session).
// Cancellation wins over expiry. Neither condition is reset by progress.
struct OperationContext {
    uint64_t now_microseconds;
    const MonotonicDeadline *deadline;
    bool canceled;
};

inline IoResult CheckOperation(const OperationContext &context) {
    if (context.canceled) return {IoStatus::Canceled, 0, 0};
    uint32_t remaining = 0;
    if (context.deadline && !RemainingDeadlineMilliseconds(
            *context.deadline, context.now_microseconds, UINT32_MAX, &remaining))
        return {IoStatus::TimedOut, 0, 0};
    return {IoStatus::Progress, 0, 0};
}

// Single owner on the network scheduler core; never call across cores.
// Read/Write copy only the reported bytes, retain no caller buffer and do not
// yield. Pending requires another owner poll; Close is idempotent and abortive.
class ByteStream {
public:
    virtual ~ByteStream() {}
    virtual IoResult ReadSome(void *buffer, size_t capacity,
                              const OperationContext &context) = 0;
    virtual IoResult WriteSome(const void *buffer, size_t size,
                               const OperationContext &context) = 0;
    virtual void Close() = 0;
};

}}}
#endif
