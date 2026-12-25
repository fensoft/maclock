#pragma once
#include <NetworkClientSecure.h>

class VerifiedNetworkClient final
    : public NetworkClientSecure
{
public:
    void useSystemCertificateBundle()
    {
        attach_ssl_certificate_bundle(sslclient.get(), true);
        _use_ca_bundle = true;
    }
};
