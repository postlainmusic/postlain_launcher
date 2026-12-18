#include "product/application/content_library.hpp"
#include <algorithm>
#include <cctype>
#include <new>
#include <limits>

namespace postlain::product {
namespace {
constexpr std::string_view kHeader = "PLIB2";
constexpr std::string_view kLegacyHeader = "PLIB1";

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// File extensions are hints for choosing a handler, never proof of playability.
std::string_view game_platform(std::string_view name) {
    const auto dot=name.find_last_of('.');
    if(dot==std::string_view::npos)return {};
    const auto ext=lower(name.substr(dot+1));
    static constexpr std::pair<std::string_view,std::string_view> systems[]={
        {"nes","NES"},{"fds","Famicom"},{"sfc","SNES"},{"smc","SNES"},
        {"gb","Game Boy"},{"gbc","Game Boy Color"},{"gba","Game Boy Advance"},
        {"nds","Nintendo DS"},{"3ds","Nintendo 3DS"},
        {"n64","Nintendo 64"},{"z64","Nintendo 64"},{"v64","Nintendo 64"},
        {"gcm","GameCube"},{"wbfs","Wii"},{"rvz","GameCube / Wii"},
        {"wua","Wii U"},{"xci","Switch"},{"nsp","Switch"},
        {"cso","Compressed disc"},{"pbp","PSP / PlayStation"},{"chd","CHD"},
        {"iso","Disc image"},{"gdi","Dreamcast"},
        {"sms","Master System"},{"gg","Game Gear"},{"gen","Mega Drive"},
        {"32x","Sega 32X"},{"pce","PC Engine"},{"a78","Atari 7800"},
        {"wad","WAD"},{"ws","WonderSwan"},{"wsc","WonderSwan Color"}
    };
    for(const auto& pair:systems)if(ext==pair.first)return pair.second;
    return {};
}

bool printable(std::string_view s) {
    for (const unsigned char c : s)
        if (c < 0x20 || c == 0x7F) return false;
    return true;
}

void escape(std::string& out, std::string_view s) {
    for (const char c : s) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '\t': out += "\\t"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        default: out += c;
        }
    }
}

bool unescape(std::string_view in, std::string& out) {
    out.clear();
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] != '\\') { out += in[i]; continue; }
        if (++i == in.size()) return false;
        switch (in[i]) {
        case '\\': out += '\\'; break;
        case 't': out += '\t'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        default: return false;
        }
    }
    return true;
}

bool parse_u64(std::string_view s, uint64_t& out) {
    if (s.empty() || s.size() > 19) return false;
    uint64_t v = 0;
    for (const char c : s) {
        if (c < '0' || c > '9') return false;
        const auto digit = static_cast<uint64_t>(c - '0');
        if (v > (std::numeric_limits<uint64_t>::max() - digit) / 10) return false;
        v = v * 10 + digit;
    }
    out = v;
    return true;
}

// Only content:// URIs granted through the Android document picker are admitted.
bool valid_uri(std::string_view uri) {
    return uri.size() > 10 && uri.size() <= ContentLibrary::kMaxUri &&
           uri.substr(0, 10) == "content://" && printable(uri);
}
} // namespace

ContentKind ContentLibrary::classify(std::string_view mime) noexcept {
    if (mime.substr(0, 6) == "video/") return ContentKind::Video;
    if (mime.substr(0, 6) == "audio/") return ContentKind::Audio;
    if (mime.substr(0, 6) == "image/") return ContentKind::Image;
    if (mime == "application/vnd.android.package-archive") return ContentKind::Game;
    if (mime.substr(0, 5) == "text/" || mime == "application/pdf") return ContentKind::Document;
    return ContentKind::Other;
}

plf_status ContentLibrary::add(std::string_view uri, std::string_view title,
                               std::string_view mime) noexcept {
    if (!valid_uri(uri) || title.empty() || title.size() > kMaxTitle || !printable(title) ||
        mime.size() > kMaxMime || !printable(mime))
        return PLF_INVALID_ARGUMENT;
    for (const auto& e : entries_)
        if (e.uri == uri) return PLF_ALREADY_EXISTS;
    if (entries_.size() >= kMaxEntries) return PLF_QUEUE_FULL;
    try {
        LibraryEntry entry;
        entry.uri.assign(uri);
        entry.title.assign(title);
        entry.mime.assign(mime);
        entry.kind = classify(mime);
        if(entry.kind==ContentKind::Other){
            entry.platform=game_platform(title);
            if(!entry.platform.empty())entry.kind=ContentKind::Game;
        }
        entries_.push_back(std::move(entry));
    } catch (const std::bad_alloc&) {
        return PLF_OUT_OF_MEMORY;
    }
    return PLF_OK;
}

plf_status ContentLibrary::remove(std::string_view uri) noexcept {
    const auto it = std::find_if(entries_.begin(), entries_.end(),
                                 [&](const LibraryEntry& e) { return e.uri == uri; });
    if (it == entries_.end()) return PLF_NOT_FOUND;
    entries_.erase(it);
    return PLF_OK;
}

plf_status ContentLibrary::mark_opened(std::string_view uri) noexcept {
    for (auto& e : entries_) {
        if (e.uri != uri) continue;
        e.opened_seq = ++sequence_;
        return PLF_OK;
    }
    return PLF_NOT_FOUND;
}

plf_status ContentLibrary::set_metadata(std::string_view uri, std::string_view platform,
                                        std::string_view collection, std::string_view artwork_uri,
                                        std::string_view launch_target) noexcept {
    if (platform.size() > 64 || collection.size() > 64 || launch_target.size() > 256 ||
        !printable(platform) || !printable(collection) || !printable(launch_target))
        return PLF_INVALID_ARGUMENT;
    if (!artwork_uri.empty() && !valid_uri(artwork_uri)) return PLF_INVALID_ARGUMENT;
    for (auto& e : entries_) {
        if (e.uri != uri) continue;
        try {
            e.platform.assign(platform);
            e.collection.assign(collection);
            e.artwork_uri.assign(artwork_uri);
            e.launch_target.assign(launch_target);
        } catch (const std::bad_alloc&) {
            return PLF_OUT_OF_MEMORY;
        }
        return PLF_OK;
    }
    return PLF_NOT_FOUND;
}
plf_status ContentLibrary::set_resume_position(std::string_view uri, uint64_t position_ms) noexcept {
    for (auto& e : entries_) {
        if (e.uri != uri) continue;
        e.resume_position_ms = position_ms;
        return PLF_OK;
    }
    return PLF_NOT_FOUND;
}

std::vector<size_t> ContentLibrary::search(std::string_view query) const noexcept {
    std::vector<size_t> result;
    try {
        const std::string needle = lower(query);
        for (size_t i = entries_.size(); i-- > 0;)
            if (needle.empty() || lower(entries_[i].title).find(needle) != std::string::npos)
                result.push_back(i);
    } catch (const std::bad_alloc&) {
        result.clear();
    }
    return result;
}
std::vector<size_t> ContentLibrary::filter(ContentKind kind,std::string_view platform,std::string_view collection) const noexcept {
    std::vector<size_t> out;try{out.reserve(entries_.size());for(size_t i=entries_.size();i-->0;){const auto&e=entries_[i];if(e.kind!=kind)continue;if(!platform.empty()&&e.platform!=platform)continue;if(!collection.empty()&&e.collection!=collection)continue;out.push_back(i);}}catch(const std::bad_alloc&){out.clear();}return out;
}

const LibraryEntry* ContentLibrary::continue_entry() const noexcept {
    const LibraryEntry* best = nullptr;
    for (const auto& e : entries_)
        if (e.opened_seq && (!best || e.opened_seq > best->opened_seq)) best = &e;
    return best;
}

std::string ContentLibrary::serialize() const noexcept {
    try {
        std::string out(kHeader);
        out += '\n';
        for (const auto& e : entries_) {
            escape(out, e.uri); out += '\t';
            escape(out, e.title); out += '\t';
            escape(out, e.mime); out += '\t';
            out += std::to_string(e.opened_seq); out += '\t';
            escape(out, e.platform); out += '\t';
            escape(out, e.collection); out += '\t';
            escape(out, e.artwork_uri); out += '\t';
            escape(out, e.launch_target); out += '\t';
            out += std::to_string(e.resume_position_ms);
            out += '\n';
        }
        return out;
    } catch (const std::bad_alloc&) {
        return {};
    }
}

plf_status ContentLibrary::deserialize(std::string_view data) noexcept {
    try {
        constexpr size_t kRecordBound = kMaxUri + kMaxTitle + kMaxMime + 64 + 64 + kMaxUri + 256 + 96;
        if (data.size() > kRecordBound * kMaxEntries + 6) return PLF_INVALID_ARGUMENT;
        ContentLibrary next;
        size_t pos=data.find('\n');
        if(pos==std::string_view::npos)return PLF_INVALID_ARGUMENT;
        const auto header=data.substr(0,pos);
        const bool legacy=header==kLegacyHeader;
        if(!legacy&&header!=kHeader)return PLF_INVALID_ARGUMENT;
        ++pos;
        while(pos<data.size()){
            const size_t end=data.find('\n',pos);if(end==std::string_view::npos)return PLF_INVALID_ARGUMENT;
            std::string_view line=data.substr(pos,end-pos);pos=end+1;
            const size_t field_count=legacy?4u:9u;
            std::string_view fields[9]{};
            for(size_t i=0;i+1<field_count;++i){const size_t tab=line.find('\t');if(tab==std::string_view::npos)return PLF_INVALID_ARGUMENT;fields[i]=line.substr(0,tab);line.remove_prefix(tab+1);}
            fields[field_count-1]=line;
            std::string uri,title,mime,platform,collection,artwork,target;uint64_t seq=0,resume=0;
            if(!unescape(fields[0],uri)||!unescape(fields[1],title)||!unescape(fields[2],mime)||!parse_u64(fields[3],seq))return PLF_INVALID_ARGUMENT;
            if(!legacy&&(!unescape(fields[4],platform)||!unescape(fields[5],collection)||!unescape(fields[6],artwork)||!unescape(fields[7],target)||!parse_u64(fields[8],resume)))return PLF_INVALID_ARGUMENT;
            const auto status=next.add(uri,title,mime);if(status!=PLF_OK)return PLF_INVALID_ARGUMENT;
            auto& e=next.entries_.back();e.opened_seq=seq;next.sequence_=std::max(next.sequence_,seq);
            if(!legacy){if(platform.empty())platform=e.platform;const auto metadata=next.set_metadata(uri,platform,collection,artwork,target);if(metadata!=PLF_OK)return PLF_INVALID_ARGUMENT;e.resume_position_ms=resume;}
        }
        *this=std::move(next);return PLF_OK;
    } catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
}
} // namespace postlain::product
