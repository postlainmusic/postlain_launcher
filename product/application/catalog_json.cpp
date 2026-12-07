#include "product/application/catalog_json.hpp"
#include <cctype>
#include <charconv>
#include <utility>

namespace postlain::product {
namespace {
struct Cursor {
    std::string_view source;
    size_t pos = 0;
    void whitespace() noexcept {
        while (pos < source.size() && std::isspace(static_cast<unsigned char>(source[pos]))) ++pos;
    }
    bool consume(char expected) noexcept {
        whitespace();
        if (pos >= source.size() || source[pos] != expected) return false;
        ++pos;
        return true;
    }
};

bool read_string(Cursor& cursor, std::string& out) {
    cursor.whitespace();
    if (cursor.pos >= cursor.source.size() || cursor.source[cursor.pos++] != '"') return false;
    out.clear();
    while (cursor.pos < cursor.source.size()) {
        const char value = cursor.source[cursor.pos++];
        if (value == '"') return true;
        if (value == '\\' || static_cast<unsigned char>(value) < 0x20 || out.size() >= 4096) return false;
        out.push_back(value);
    }
    return false;
}

bool read_number(Cursor& cursor, uint64_t& out) noexcept {
    cursor.whitespace();
    const size_t begin = cursor.pos;
    while (cursor.pos < cursor.source.size() &&
           std::isdigit(static_cast<unsigned char>(cursor.source[cursor.pos]))) ++cursor.pos;
    if (begin == cursor.pos) return false;
    const auto value = cursor.source.substr(begin, cursor.pos - begin);
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), out);
    return parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size();
}

enum Field : uint32_t {
    Id=1u<<0, Issuer=1u<<1, ObjectKey=1u<<2, TargetDirectory=1u<<3,
    Version=1u<<4, ByteSize=1u<<5, Digest=1u<<6, Sha256=1u<<7, MinimumAbi=1u<<8,
    Kind=1u<<9, Channel=1u<<10, Capabilities=1u<<11, ProtectedBrand=1u<<12,
    Signature=1u<<13
};
constexpr uint32_t kAllFields=(1u<<14)-1u;

bool claim(uint32_t& seen, Field field) noexcept {
    const auto bit=static_cast<uint32_t>(field);
    if ((seen & bit) != 0) return false;
    seen |= bit;
    return true;
}
} // namespace

plf_status decode_catalog_json(std::string_view input, CatalogManifest& out) noexcept {
    try {
        if (input.empty() || input.size() > 262144) return PLF_INVALID_ARGUMENT;
        Cursor cursor{input};
        if (!cursor.consume('[')) return PLF_INVALID_ARGUMENT;

        CatalogManifest next;
        size_t count = 0;
        cursor.whitespace();
        if (cursor.consume(']')) {
            cursor.whitespace();
            if (cursor.pos != cursor.source.size()) return PLF_INVALID_ARGUMENT;
            out = std::move(next);
            return PLF_OK;
        }

        for (;;) {
            if (++count > PFED_MAX_PACKAGES || !cursor.consume('{')) return PLF_INVALID_ARGUMENT;
            CatalogEntry entry;
            uint64_t kind = 0;
            uint64_t channel = 0;
            uint32_t seen = 0;

            for (;;) {
                std::string name;
                if (!read_string(cursor, name) || !cursor.consume(':')) return PLF_INVALID_ARGUMENT;

                bool ok = false;
                if (name == "id" && claim(seen, Id)) ok = read_string(cursor, entry.artifact.id);
                else if (name == "issuer" && claim(seen, Issuer)) ok = read_string(cursor, entry.issuer);
                else if (name == "object_key" && claim(seen, ObjectKey)) ok = read_string(cursor, entry.artifact.object_key);
                else if (name == "target_directory" && claim(seen, TargetDirectory)) ok = read_string(cursor, entry.artifact.target_directory);
                else if (name == "version" && claim(seen, Version)) ok = read_number(cursor, entry.artifact.version);
                else if (name == "byte_size" && claim(seen, ByteSize)) ok = read_number(cursor, entry.artifact.byte_size);
                else if (name == "digest" && claim(seen, Digest)) ok = read_number(cursor, entry.artifact.digest);
                else if (name == "sha256" && claim(seen, Sha256)) ok = read_string(cursor, entry.artifact.sha256);
                else if (name == "minimum_abi" && claim(seen, MinimumAbi)) ok = read_number(cursor, entry.artifact.minimum_abi);
                else if (name == "kind" && claim(seen, Kind)) ok = read_number(cursor, kind);
                else if (name == "channel" && claim(seen, Channel)) ok = read_number(cursor, channel);
                else if (name == "capabilities" && claim(seen, Capabilities)) ok = read_number(cursor, entry.capabilities);
                else if (name == "protected_brand_id" && claim(seen, ProtectedBrand)) ok = read_number(cursor, entry.protected_brand_id);
                else if (name == "signature" && claim(seen, Signature)) {
                    std::string signature;
                    ok = read_string(cursor, signature);
                    if (ok) entry.signature.assign(signature.begin(), signature.end());
                }
                if (!ok) return PLF_INVALID_ARGUMENT;

                cursor.whitespace();
                if (cursor.consume('}')) break;
                if (!cursor.consume(',')) return PLF_INVALID_ARGUMENT;
            }

            if (seen != kAllFields || kind > 2 ||
                channel < PFED_CHANNEL_STABLE || channel > PFED_CHANNEL_EXPERIMENTAL)
                return PLF_INVALID_ARGUMENT;

            entry.artifact.kind = static_cast<ArtifactKind>(kind);
            entry.channel = static_cast<uint32_t>(channel);
            const auto status = next.add(std::move(entry));
            if (status != PLF_OK) return status;

            cursor.whitespace();
            if (cursor.consume(']')) break;
            if (!cursor.consume(',')) return PLF_INVALID_ARGUMENT;
        }

        cursor.whitespace();
        if (cursor.pos != cursor.source.size()) return PLF_INVALID_ARGUMENT;
        out = std::move(next);
        return PLF_OK;
    } catch (...) {
        return PLF_OUT_OF_MEMORY;
    }
}
} // namespace postlain::product
