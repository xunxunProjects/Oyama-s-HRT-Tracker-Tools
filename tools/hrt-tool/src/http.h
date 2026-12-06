#pragma once

#include <map>
#include <ostream>
#include <string>
#include <vector>

struct Url {
    std::string scheme;
    std::string host;
    std::string port;
    std::string path;
};

Url parse_url(const std::string &url);
void validate_server_url(const Url &url);
void validate_proxy_url(const std::string &proxy);

/* Onion v3 and I2P host-name policy, independent of the scheme. */
void validate_hidden_service_host(const Url &url);

/* Accepts hrt://, https://, and policy-limited http:// server targets. */
void validate_server_target(const std::string &server);

/* Returns the normalised proxy. socks5:// becomes socks5h:// so the proxy
   resolves every destination name. Writes a one-line note to *note when the
   scheme changed. Throws PROXY_URL for anything except socks5/socks5h. */
std::string normalize_proxy_url(const std::string &proxy, std::ostream *note);

struct HttpResponse {
    long status = 0;
    std::string body;
    std::multimap<std::string, std::string> headers;
    std::string spki_sha256;
    std::string cert_subject;
    std::string cert_issuer;
    std::string cert_not_before;
    std::string cert_not_after;
};

bool is_onion_host(const std::string &host);
bool is_i2p_host(const std::string &host);
bool is_b32_i2p_host(const std::string &host);
bool valid_onion_v3(const std::string &host);
bool valid_i2p_host(const std::string &host);
/* The conventional local proxy for this hidden-service suffix, or empty. */
std::string suggested_proxy_for_host(const std::string &host);

struct HttpOptions {
    std::string proxy;
    /* Hex SPKI SHA-256. When set, libcurl refuses the TLS handshake unless the
       server key matches, before any request body is sent. */
    std::string pinned_spki_sha256;
    /* Device identity for the hrt:// raw transport. Empty for HTTPS. */
    std::string hrt_device_cert_pem;
    std::string hrt_device_key_pem;
    std::string hrt_device_pq_key_pem;
    bool debug = false;
    bool trace = false;
    long timeout_s = 30;
    bool insecure_tls = false;
    std::ostream *trace_out = nullptr;
};

std::string redact_header_line(const std::string &header_line);
std::string redact_json_secrets(const std::string &json);

class HttpClient {
public:
    HttpResponse request(const std::string &method, const std::string &url,
                         const std::vector<std::string> &headers, const std::string &body,
                         const HttpOptions &options);
};
