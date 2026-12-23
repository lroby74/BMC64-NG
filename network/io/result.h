#ifndef BMX_NETWORK_IO_RESULT_H
#define BMX_NETWORK_IO_RESULT_H

#include <stddef.h>
#include <stdint.h>

namespace bmx {
namespace network {
namespace io {

// Neutral result vocabulary shared by byte streams and their consumers.
// The owner supplies cancellation and deadline snapshots per operation.
// TLS reads can require writing, and TLS writes can require reading.
enum class IoStatus : uint8_t {
    Progress = 0,
    PendingRead,
    PendingWrite,
    EndOfStream,
    Canceled,
    TimedOut,
    Error
};

struct IoResult {
    IoStatus status;
    // For byte I/O, Progress consumes a positive number of bytes. All other
    // statuses consume zero. Report progress before a subsequent EOF/error.
    // For connect/handshake operations, Progress with zero bytes means ready.
    size_t bytes;
    // Backend diagnostic code for Error only; zero for other statuses.
    // Consumers translate errors into their own protocol/UI result types.
    int native_error;
};

}  // namespace io
}  // namespace network
}  // namespace bmx

#endif  // BMX_NETWORK_IO_RESULT_H
