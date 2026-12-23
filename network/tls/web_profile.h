#ifndef BMX_NETWORK_TLS_WEB_PROFILE_H
#define BMX_NETWORK_TLS_WEB_PROFILE_H
#include "client_stream.h"
namespace bmx { namespace network { namespace tls {
// A lower bound, not synchronized wall time. Callers explicitly opt into the
// not-before exception; expiry, identity and chain verification stay required.
class LowerBoundClock {
public:
    using Read = uint64_t (*)(void *);
    LowerBoundClock(uint64_t epoch, Read monotonic_us, Read trusted_utc, void *context);
    uint64_t Now();
    static uint64_t Seconds(void *clock);
private:
    uint64_t epoch_, start_, last_;
    Read monotonic_, trusted_utc_;
    void *context_;
};
uint64_t WebCaEpoch();
// Immutable versioned web roots, independent of updater roots and settings.
// UTC/context must outlive connections; policy is deliberately mandatory.
ClientOptions WebClientOptions(uint64_t (*utc)(void *), void *context,
                               CertificateTimePolicy policy);
} } }
#endif
