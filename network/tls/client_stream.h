#ifndef BMX_NETWORK_TLS_CLIENT_STREAM_H
#define BMX_NETWORK_TLS_CLIENT_STREAM_H

#include "network/io/tcp_stream.h"

class CNetSubSystem;
namespace CircleMbedTLS {
class CTLSSimpleSupport;
class CTLSSimpleClientSocket;
}  // namespace CircleMbedTLS
struct mbedtls_x509_crt;

namespace bmx {
namespace network {
namespace tls {

// Production admission limit; consumers must handle an unavailable slot.
static const unsigned kMaximumClientStreams = 2;
static const size_t kMaximumAuthorityBytes = 256U * 1024U;

struct Certificate {
    const uint8_t* data;
    size_t size;
};
enum class CertificateTimePolicy : uint8_t {
    Strict,
    // Explicit opt-in for a trusted lower-bound clock. Expiry is still checked.
    AllowNotYetValid
};
struct ClientOptions {
    const Certificate* authorities;
    size_t authority_count;
    uint64_t (*utc_seconds)(void*);
    void* clock_context;
    uint64_t minimum_trusted_epoch;
    CertificateTimePolicy time_policy;
};

// All calls belong to the transport's single scheduler-core owner. Owns tcp;
// support must outlive this object. Begin copies/parses options and certificates;
// only clock_context remains borrowed. No CA/identity/session cache is shared.
class ClientStream : public io::ByteStream {
   public:
    ClientStream(io::TcpStream* tcp, CircleMbedTLS::CTLSSimpleSupport* support);
    ~ClientStream() override;
    io::IoResult Begin(const char* host, uint16_t port, const ClientOptions& options,
                       const io::OperationContext& context);
    io::IoResult PollConnect(const io::OperationContext& context);
    io::IoResult ReadSome(void* buffer, size_t capacity,
                          const io::OperationContext& context) override;
    // At most 4096 plaintext bytes per write. After Pending, retry the same
    // prefix (contents and length), possibly at another address. No caller
    // buffer is retained. Do not interleave ReadSome with a pending write.
    io::IoResult WriteSome(const void* buffer, size_t size,
                           const io::OperationContext& context) override;
    void Close() override;  // abortive, no blocking TLS shutdown
   private:
    ClientStream(const ClientStream&) = delete;
    ClientStream& operator=(const ClientStream&) = delete;
    enum class State { Closed, Connecting, Handshake, Open, Terminal };
    io::IoResult Check(const io::OperationContext& context);
    io::IoResult Fail(io::IoResult result);
    io::IoResult Translate(int result, bool handshake = false);
    void StartStep(const io::OperationContext& context);
    int Transfer(bool write, void* buffer, size_t size);
    static int Send(void*, const unsigned char*, size_t);
    static int Receive(void*, unsigned char*, size_t);
    static int Verify(void*, mbedtls_x509_crt*, int, uint32_t*);
    bool ClockAvailable(uint64_t* now) const;

    io::TcpStream* tcp_;
    CircleMbedTLS::CTLSSimpleSupport* support_;
    CircleMbedTLS::CTLSSimpleClientSocket* socket_;
    State state_;
    io::IoResult terminal_;
    ClientOptions options_;
    io::OperationContext step_;
    io::IoResult transport_result_;
    unsigned bio_calls_;
    bool read_eof_;
    size_t pending_write_;
    uint8_t write_buffer_[4096];
};

// Shared hardware entropy/threading environment, separate TLS state per stream.
ClientStream* CreateNetworkTlsStream(CNetSubSystem* network);
uint64_t NetworkUtcSeconds(void*);

}  // namespace tls
}  // namespace network
}  // namespace bmx
#endif
