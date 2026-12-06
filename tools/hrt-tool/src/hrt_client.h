#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

/* The post-quantum half of the hybrid device identity. The ML-DSA-65 private
   key is stored only in the encrypted vault; the public key and fingerprint
   travel during pairing. */
struct HrtPqIdentity {
    std::string private_key_pem;
    std::string public_key_base64; /* base64 of the 1952 raw bytes */
    std::string fingerprint;       /* lowercase SHA-256 hex of the raw public key */
};

/* A random, per-install device identity. The private key is stored only in
   the encrypted vault; the self-signed certificate is uploaded during
   pairing so the web app can register its SHA-256 DER fingerprint. */
struct HrtDeviceIdentity {
    std::string private_key_pem;
    std::string certificate_pem;
    std::string fingerprint; /* lowercase SHA-256 hex of the DER certificate */
    HrtPqIdentity pq;
};

HrtDeviceIdentity generate_hrt_device_identity(const std::string &device_name);
/* Generate only the ML-DSA-65 half, for upgrading a P-256-only vault
   identity without changing its certificate fingerprint. */
HrtPqIdentity generate_hrt_pq_identity();
/* True when the linked OpenSSL provides the ML-DSA-65 signature algorithm. */
bool hrt_pq_available();
/* ML-DSA-65 signature, returned as canonical base64. */
std::string hrt_pq_sign(const std::string &private_key_pem,
                        const std::string &message);
/* Exact bytes signed during pairing. The username is trimmed and
   lowercased, and the code hash is lowercased, matching the server. */
std::string hrt_pairing_pq_signing_string(
    const std::string &certificate_fingerprint,
    const std::string &pq_public_key_base64, const std::string &username,
    const std::string &code_hash);
/* Exact bytes signed by the PQ half of an authenticated request. */
std::string hrt_request_pq_signing_string(const std::string &canonical);

/* 64 random bytes printed as 128 lowercase hex characters. */
std::string generate_hrt_code();
std::string sha256_hex(const std::string &data);
std::string base64_encode(const std::string &data);
std::string base64_decode(const std::string &data);

struct HrtServerCertificate {
    std::string spki_sha256;
    std::string subject;
    std::string issuer;
    std::string not_before;
    std::string not_after;
};

struct HrtClientOptions {
    std::string proxy;             /* socks5h://host:port, or empty */
    /* Device certificate/key. The certificate travels in authenticated
       request frames; the key signs them. Neither is used for TLS. */
    std::string client_cert_pem;
    std::string client_key_pem;
    std::string client_pq_key_pem; /* optional ML-DSA-65 private key */
    std::string expected_spki;     /* empty only for the probe */
    long timeout_s = 30;
};

/* Canonical bytes signed by the device key for an authenticated request:
       hrt-request-v1\nMETHOD\nPATH\nsha256_hex(body)\nAUTHORIZATION\nIF_MATCH
   Header names are lowercase; missing headers contribute an empty string.
   Throws on control characters so a header cannot inject a new field. */
std::string hrt_request_signing_string(
    const std::string &method, const std::string &path, const std::string &body,
    const std::map<std::string, std::string> &headers);
/* ECDSA-SHA256 over the canonical bytes, returned as base64 DER. */
std::string hrt_sign_request(const std::string &private_key_pem,
                             const std::string &canonical);

/* A short-lived hrt/1 connection over TLS 1.3. The server certificate is
   authenticated by the stored SPKI pin, not by a public CA. */
class HrtClient {
public:
    HrtClient(std::string url, HrtClientOptions options);
    ~HrtClient();
    HrtClient(const HrtClient &) = delete;
    HrtClient &operator=(const HrtClient &) = delete;

    /* TLS handshake only; useful for the first-contact certificate display.
       The pin is checked when expected_spki is set. */
    HrtServerCertificate connect();
    void close();

    nlohmann::json call(const nlohmann::json &message);
    nlohmann::json request(const std::string &method, const std::string &path,
                           const std::map<std::string, std::string> &headers,
                           const std::string &body);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/* hrt://host[:port][/] — returns the host and an explicit/default port. */
std::string hrt_url_host(const std::string &url);
std::string hrt_url_port(const std::string &url); /* "9443" when omitted */
bool is_hrt_url(const std::string &url);
std::string hrt_https_fallback(const std::string &url);
