#include "product/application/presentation_manifest.hpp"
#include "product/application/host_capabilities.hpp"
#include <cmath>
#include <cstdlib>
#include <limits>
#include <new>
#include <utility>

namespace postlain::product {
namespace {
struct Json {
    enum class Type { Null, Boolean, Number, String, Array, Object } type = Type::Null;
    double number = 0;
    bool boolean = false;
    std::string string;
    std::vector<Json> array;
    std::vector<std::pair<std::string, Json>> object;
};

class JsonParser final {
    std::string_view input_;
    size_t pos_ = 0;
    size_t nodes_ = 0;

    void whitespace() noexcept {
        while (pos_ < input_.size() &&
               (input_[pos_] == ' ' || input_[pos_] == '\t' ||
                input_[pos_] == '\r' || input_[pos_] == '\n')) ++pos_;
    }

    static void append_utf8(std::string& out, uint32_t cp) {
        if (cp <= 0x7f) out.push_back(static_cast<char>(cp));
        else if (cp <= 0x7ff) {
            out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp <= 0xffff) {
            out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else {
            out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        }
    }

    bool hex4(uint32_t& value) noexcept {
        if (input_.size() - pos_ < 4) return false;
        value = 0;
        for (size_t i = 0; i < 4; ++i) {
            const char c = input_[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= uint32_t(c - '0');
            else if (c >= 'a' && c <= 'f') value |= uint32_t(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= uint32_t(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool parse_string(std::string& out) {
        if (pos_ >= input_.size() || input_[pos_++] != '"') return false;
        out.clear();
        while (pos_ < input_.size()) {
            const unsigned char c = static_cast<unsigned char>(input_[pos_++]);
            if (c == '"') return out.size() <= 8192;
            if (c < 0x20) return false;
            if (c != '\\') {
                out.push_back(static_cast<char>(c));
            } else {
                if (pos_ >= input_.size()) return false;
                const char escape = input_[pos_++];
                switch (escape) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        uint32_t cp = 0;
                        if (!hex4(cp)) return false;
                        if (cp >= 0xd800 && cp <= 0xdbff) {
                            if (input_.size() - pos_ < 6 ||
                                input_[pos_] != '\\' || input_[pos_ + 1] != 'u') return false;
                            pos_ += 2;
                            uint32_t low = 0;
                            if (!hex4(low) || low < 0xdc00 || low > 0xdfff) return false;
                            cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                        } else if (cp >= 0xdc00 && cp <= 0xdfff) {
                            return false;
                        }
                        append_utf8(out, cp);
                        break;
                    }
                    default: return false;
                }
            }
            if (out.size() > 8192) return false;
        }
        return false;
    }

    bool parse_number(double& value) {
        const size_t start = pos_;
        if (pos_ < input_.size() && input_[pos_] == '-') ++pos_;
        if (pos_ >= input_.size()) return false;
        if (input_[pos_] == '0') ++pos_;
        else {
            if (input_[pos_] < '1' || input_[pos_] > '9') return false;
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
        }
        if (pos_ < input_.size() && input_[pos_] == '.') {
            ++pos_;
            const size_t fraction = pos_;
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
            if (fraction == pos_) return false;
        }
        if (pos_ < input_.size() && (input_[pos_] == 'e' || input_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < input_.size() && (input_[pos_] == '+' || input_[pos_] == '-')) ++pos_;
            const size_t exponent = pos_;
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
            if (exponent == pos_) return false;
        }
        const std::string token(input_.substr(start, pos_ - start));
        char* end = nullptr;
        value = std::strtod(token.c_str(), &end);
        return end == token.c_str() + token.size() && std::isfinite(value);
    }

    bool parse_value(Json& out, size_t depth) {
        whitespace();
        if (depth > 16 || ++nodes_ > 8192 || pos_ >= input_.size()) return false;
        const char c = input_[pos_];
        if (c == '"') {
            out.type = Json::Type::String;
            return parse_string(out.string);
        }
        if (c == '{') {
            out.type = Json::Type::Object;
            ++pos_;
            whitespace();
            if (pos_ < input_.size() && input_[pos_] == '}') { ++pos_; return true; }
            for (;;) {
                whitespace();
                std::string key;
                if (!parse_string(key)) return false;
                for (const auto& member : out.object) if (member.first == key) return false;
                whitespace();
                if (pos_ >= input_.size() || input_[pos_++] != ':') return false;
                Json value;
                if (!parse_value(value, depth + 1)) return false;
                out.object.emplace_back(std::move(key), std::move(value));
                if (out.object.size() > 128) return false;
                whitespace();
                if (pos_ >= input_.size()) return false;
                const char delimiter = input_[pos_++];
                if (delimiter == '}') return true;
                if (delimiter != ',') return false;
            }
        }
        if (c == '[') {
            out.type = Json::Type::Array;
            ++pos_;
            whitespace();
            if (pos_ < input_.size() && input_[pos_] == ']') { ++pos_; return true; }
            for (;;) {
                Json value;
                if (!parse_value(value, depth + 1)) return false;
                out.array.push_back(std::move(value));
                if (out.array.size() > 256) return false;
                whitespace();
                if (pos_ >= input_.size()) return false;
                const char delimiter = input_[pos_++];
                if (delimiter == ']') return true;
                if (delimiter != ',') return false;
            }
        }
        if (input_.substr(pos_, 4) == "true") {
            pos_ += 4; out.type = Json::Type::Boolean; out.boolean = true; return true;
        }
        if (input_.substr(pos_, 5) == "false") {
            pos_ += 5; out.type = Json::Type::Boolean; out.boolean = false; return true;
        }
        if (input_.substr(pos_, 4) == "null") { pos_ += 4; return true; }
        out.type = Json::Type::Number;
        return parse_number(out.number);
    }

public:
    explicit JsonParser(std::string_view input) : input_(input) {}
    bool parse(Json& out) {
        if (input_.empty() || input_.size() > 65536 || !parse_value(out, 0)) return false;
        whitespace();
        return pos_ == input_.size();
    }
};

const Json* member(const Json& value, std::string_view key) noexcept {
    if (value.type != Json::Type::Object) return nullptr;
    for (const auto& item : value.object) if (item.first == key) return &item.second;
    return nullptr;
}

bool string_field(const Json& object, std::string_view key, std::string& out,
                 std::string_view fallback = {}) {
    const Json* value = member(object, key);
    if (!value) { out.assign(fallback); return true; }
    if (value->type != Json::Type::String || value->string.size() > 512) return false;
    out = value->string;
    return true;
}

bool number_field(const Json& object, std::string_view key, double fallback,
                 double& out) noexcept {
    const Json* value = member(object, key);
    if (!value) { out = fallback; return true; }
    if (value->type != Json::Type::Number) return false;
    out = value->number;
    return true;
}

bool bool_field(const Json& object, std::string_view key, bool fallback, bool& out) noexcept {
    const Json* value = member(object, key);
    if (!value) { out = fallback; return true; }
    if (value->type != Json::Type::Boolean) return false;
    out = value->boolean;
    return true;
}

bool bounded(double value, double minimum, double maximum) noexcept {
    return std::isfinite(value) && value >= minimum && value <= maximum;
}

bool parse_color(const Json& value, uint32_t& color) noexcept {
    if (value.type != Json::Type::String || value.string.size() != 7 ||
        value.string[0] != '#') return false;
    uint32_t rgb = 0;
    for (size_t i = 1; i < value.string.size(); ++i) {
        const char c = value.string[i];
        rgb <<= 4;
        if (c >= '0' && c <= '9') rgb |= uint32_t(c - '0');
        else if (c >= 'a' && c <= 'f') rgb |= uint32_t(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') rgb |= uint32_t(c - 'A' + 10);
        else return false;
    }
    color = (rgb << 8) | 0xffu;
    return true;
}

bool parse_element(const Json& value, PresentationElement& out) {
    if (value.type != Json::Type::Object) return false;
    double number = 0;
    if (!number_field(value, "key", 0, number) || !bounded(number, 1, 9007199254740991.0) ||
        std::floor(number) != number) return false;
    out.key = static_cast<uint64_t>(number);
    if (!number_field(value, "parent_key", 1, number) ||
        !bounded(number, 0, 9007199254740991.0) || std::floor(number) != number) return false;
    out.parent_key = static_cast<uint64_t>(number);
    std::string text;
    if (!string_field(value, "type", text)) return false;
    if (text == "button") out.kind = PresentationElementKind::Button;
    else if (text == "image") out.kind = PresentationElementKind::Image;
    else if (text == "container") out.kind = PresentationElementKind::Container;
    else if (text == "list") out.kind = PresentationElementKind::List;
    else if (text == "overlay") out.kind = PresentationElementKind::Overlay;
    else if (text == "surface") out.kind = PresentationElementKind::Surface;
    else if (text == "text") out.kind = PresentationElementKind::Text;
    else return false;
    if (!string_field(value, "material", text, "text")) return false;
    if (text == "primary") out.material = PresentationMaterial::Primary;
    else if (text == "quiet") out.material = PresentationMaterial::Quiet;
    else if (text == "image") out.material = PresentationMaterial::Image;
    else if (text == "custom") out.material = PresentationMaterial::Custom;
    else if (text == "text") out.material = PresentationMaterial::Text;
    else return false;
    if (!string_field(value, "layout", text, "absolute")) return false;
    if (text == "column") out.layout = PresentationLayout::Column;
    else if (text == "row") out.layout = PresentationLayout::Row;
    else if (text == "grid") out.layout = PresentationLayout::Grid;
    else if (text == "absolute") out.layout = PresentationLayout::Absolute;
    else return false;
    if (!string_field(value, "text", out.text) ||
        !string_field(value, "text_controller", out.text_controller) ||
        !string_field(value, "text_touch", out.text_touch) ||
        !string_field(value, "action", out.action) ||
        !string_field(value, "payload", out.payload) ||
        !string_field(value, "resource", out.resource) ||
        !string_field(value, "accessibility_label", out.accessibility_label) ||
        !string_field(value, "style_token", out.style_token) ||
        !string_field(value, "font_token", out.font_token) ||
        !string_field(value, "enter_motion", out.enter_motion) ||
        !string_field(value, "exit_motion", out.exit_motion) ||
        !string_field(value, "align", text)) return false;
    out.centered = text == "center";
    if (!text.empty() && text != "center" && text != "start" && text != "end") return false;
    const auto set_float = [&](std::string_view key, double fallback, double min, double max,
                               float& destination) {
        double v = 0;
        if (!number_field(value, key, fallback, v) || !bounded(v, min, max)) return false;
        destination = static_cast<float>(v);
        return true;
    };
    if (!set_float("x", .5, 0, 8192, out.x) ||
        !set_float("y", .5, 0, 8192, out.y) ||
        !set_float("w", 1, 0.01, 8192, out.w) ||
        !set_float("h", 48, 0.01, 8192, out.h) ||
        !set_float("opacity", 1, 0, 1, out.opacity) ||
        !set_float("scale", 1, 0.01, 8, out.scale) ||
        !set_float("rotation", 0, -360, 360, out.rotation) ||
        !set_float("gap", 0, 0, 1024, out.gap) ||
        !set_float("corner_radius", 0, 0, 1024, out.corner_radius)) return false;
    if (!number_field(value, "columns", 1, number) || !bounded(number, 1, 16) ||
        std::floor(number) != number) return false;
    out.columns = static_cast<uint32_t>(number);
    if (!bool_field(value, "wrap", false, out.wrap) ||
        !bool_field(value, "clip", false, out.clip)) return false;
    if (out.layout != PresentationLayout::Absolute || out.parent_key != 1 ||
        out.rotation != 0 || out.gap != 0 || out.columns != 1 || out.clip ||
        !out.font_token.empty() || !out.enter_motion.empty() || !out.exit_motion.empty())
        return false;
    if (!out.style_token.empty() && out.style_token != "text" &&
        out.style_token != "primary" && out.style_token != "quiet" &&
        out.style_token != "image") return false;
    return true;
}
}

plf_status parse_presentation_states(const std::string& json,
                                     std::vector<PresentationState>& out) noexcept {
    try {
        Json root;
        if (!JsonParser(json).parse(root) || root.type != Json::Type::Object)
            return PLF_INVALID_ARGUMENT;
        const Json* sequence = member(root, "sequence");
        if (!sequence || sequence->type != Json::Type::Array ||
            sequence->array.empty() || sequence->array.size() > 32)
            return PLF_INVALID_ARGUMENT;
        std::vector<PresentationState> parsed;
        parsed.reserve(sequence->array.size());
        for (const auto& item : sequence->array) {
            if (item.type != Json::Type::Object) return PLF_INVALID_ARGUMENT;
            PresentationState state;
            if (!string_field(item, "state", state.id) || state.id.empty() ||
                !string_field(item, "transition_in", state.transition_in) ||
                !string_field(item, "transition_out", state.transition_out) ||
                !string_field(item, "background_token", state.background_token) ||
                !string_field(item, "gate", state.gate) ||
                !string_field(item, "condition", state.condition)) return PLF_INVALID_ARGUMENT;
            for (const auto& previous : parsed) if (previous.id == state.id) return PLF_INVALID_ARGUMENT;
            if ((!state.transition_in.empty() && state.transition_in != "fade" &&
                 state.transition_in != "none") ||
                (!state.transition_out.empty() && state.transition_out != "fade" &&
                 state.transition_out != "none")) return PLF_INCOMPATIBLE_SERVICE;
            double number = 0;
            if (!number_field(item, "transition_ms", 360, number) ||
                !bounded(number, 0, 10000) || std::floor(number) != number)
                return PLF_INVALID_ARGUMENT;
            state.transition_ms = static_cast<uint32_t>(number);
            if (!number_field(item, "duration_ms", 0, number) ||
                !bounded(number, 0, 3600000) || std::floor(number) != number)
                return PLF_INVALID_ARGUMENT;
            state.duration_ns = static_cast<uint64_t>(number) * 1000000ull;
            if (!state.gate.empty() && state.gate != "timer" &&
                state.gate != "host.identity.verified" &&
                state.gate != "host.navigation.enter_and_ready") return PLF_INVALID_ARGUMENT;
            if (!state.condition.empty() && state.condition != "first_run")
                return PLF_INVALID_ARGUMENT;
            state.first_run_only = state.condition == "first_run";
            const Json* elements = member(item, "elements");
            if (!elements || elements->type != Json::Type::Array ||
                elements->array.size() > 128) return PLF_INVALID_ARGUMENT;
            state.elements.reserve(elements->array.size());
            for (const auto& entry : elements->array) {
                PresentationElement element;
                if (!parse_element(entry, element)) return PLF_INVALID_ARGUMENT;
                for (const auto& previous : state.elements)
                    if (previous.key == element.key) return PLF_INVALID_ARGUMENT;
                state.elements.push_back(std::move(element));
            }
            parsed.push_back(std::move(state));
        }
        out.swap(parsed);
        return PLF_OK;
    } catch (const std::bad_alloc&) {
        return PLF_OUT_OF_MEMORY;
    } catch (...) {
        return PLF_INVALID_ARGUMENT;
    }
}

plf_status parse_presentation_manifest(const std::string& json,
                                       PresentationManifest& out) noexcept {
    try {
        Json root;
        if (!JsonParser(json).parse(root) || root.type != Json::Type::Object)
            return PLF_INVALID_ARGUMENT;
        PresentationManifest parsed;
        std::string schema;
        double number = 0;
        if (!string_field(root, "schema", schema) || schema != "postlain.startup.v1" ||
            !string_field(root, "id", parsed.id) || parsed.id != "postlain.startup" ||
            !number_field(root, "contract_version", 0, number) ||
            !bounded(number, 1, 1) || std::floor(number) != number)
            return PLF_INVALID_ARGUMENT;
        parsed.contract_version = static_cast<uint32_t>(number);
        const Json* host = member(root, "host_abi");
        if (!host || host->type != Json::Type::Object ||
            !number_field(*host, "major", 0, number) ||
            !bounded(number, 1, 1) || std::floor(number) != number)
            return PLF_INCOMPATIBLE_SERVICE;
        parsed.host_abi_major = static_cast<uint32_t>(number);
        if (!number_field(*host, "minimum_minor", 0, number) ||
            !bounded(number, 0, 0) || std::floor(number) != number)
            return PLF_INCOMPATIBLE_SERVICE;
        parsed.minimum_host_abi_minor = static_cast<uint32_t>(number);
        if (!number_field(root, "minimum_foundation_release", 141, number) ||
            !bounded(number, 141, std::numeric_limits<uint32_t>::max()) ||
            std::floor(number) != number) return PLF_INVALID_ARGUMENT;
        parsed.minimum_foundation_release = static_cast<uint32_t>(number);
        if (parsed.minimum_foundation_release > HostCapabilityManifest::kFoundationRelease)
            return PLF_INCOMPATIBLE_SERVICE;
        const Json* capabilities = member(root, "capabilities");
        if (!capabilities || capabilities->type != Json::Type::Array ||
            capabilities->array.size() > 64) return PLF_INVALID_ARGUMENT;
        constexpr std::string_view supported[] = {
            "identity.google", "navigation", "resource.system_app_icon", "ui.image_texture",
            "motion", "semantic_input", "accessibility"
        };
        for (const auto& capability : capabilities->array) {
            if (capability.type != Json::Type::String) return PLF_INVALID_ARGUMENT;
            bool known = false;
            for (const auto item : supported) if (capability.string == item) known = true;
            if (!known) return PLF_INCOMPATIBLE_SERVICE;
            for (const auto& existing : parsed.capabilities)
                if (existing == capability.string) return PLF_INVALID_ARGUMENT;
            parsed.capabilities.push_back(capability.string);
        }
        const Json* actions = member(root, "actions");
        if (!actions || actions->type != Json::Type::Object) return PLF_INVALID_ARGUMENT;
        constexpr std::pair<std::string_view, std::string_view> required_actions[] = {
            {"google_sign_in", "host.identity.google_sign_in"},
            {"enter", "host.navigation.enter"},
            {"home", "host.navigation.home"}
        };
        for (const auto& [key, expected] : required_actions) {
            std::string action;
            if (!string_field(*actions, key, action) || action != expected)
                return PLF_INVALID_ARGUMENT;
        }
        const Json* resources = member(root, "resources");
        std::string app_icon;
        if (!resources || resources->type != Json::Type::Object ||
            !string_field(*resources, "app_icon", app_icon) ||
            app_icon != "system://app-icon") return PLF_INVALID_ARGUMENT;
        std::string activation;
        if (!string_field(root, "activation", activation) || activation != "next_launch")
            return PLF_INVALID_ARGUMENT;
        const Json* background = member(root, "background");
        if (background) {
            std::string depth;
            double intensity = 0,speed=0,cycles_x=0,cycles_y=0;
            const Json* palette = member(*background, "palette");
            if (background->type != Json::Type::Object ||
                !string_field(*background, "motion", parsed.background.motion) ||
                !string_field(*background, "continuity", parsed.background.continuity) ||
                !string_field(*background, "depth", depth) ||
                !number_field(*background, "motion_intensity", 0, intensity) ||
                !number_field(*background, "motion_speed_hz", 0.035, speed) ||
                !number_field(*background, "wave_cycles_x", 1.35, cycles_x) ||
                !number_field(*background, "wave_cycles_y", 0.65, cycles_y) ||
                !bounded(intensity, 0, 1) || !bounded(speed, 0, 0.25) ||
                !bounded(cycles_x, 0.1, 5) || !bounded(cycles_y, 0.1, 5) ||
                !palette || palette->type != Json::Type::Array ||
                palette->array.size() < 2 || palette->array.size() > 8)
                return PLF_INVALID_ARGUMENT;
            if (parsed.background.motion != "continuous_surreal_flow" ||
                parsed.background.continuity != "persistent_across_sequence" ||
                depth != "layered_ambient") return PLF_INCOMPATIBLE_SERVICE;
            parsed.background.motion_intensity = static_cast<float>(intensity);
            parsed.background.motion_speed_hz = static_cast<float>(speed);
            parsed.background.wave_cycles_x = static_cast<float>(cycles_x);
            parsed.background.wave_cycles_y = static_cast<float>(cycles_y);
            for (const auto& entry : palette->array) {
                uint32_t color = 0;
                if (!parse_color(entry, color)) return PLF_INVALID_ARGUMENT;
                parsed.background.palette.push_back(color);
            }
        }
        const auto status = parse_presentation_states(json, parsed.states);
        if (status != PLF_OK) return status;
        for (const auto& state : parsed.states) {
            for (const auto& element : state.elements) {
                if (element.action.empty()) continue;
                if (element.action == "host.identity.google_sign_in" ||
                    element.action == "host.navigation.enter" ||
                    element.action == "host.navigation.home") continue;
                if (element.action == "host.open_url" &&
                    (element.payload == "https://postlain.com/terms" ||
                     element.payload == "https://postlain.com/privacy")) continue;
                return PLF_INCOMPATIBLE_SERVICE;
            }
        }
        out = std::move(parsed);
        return PLF_OK;
    } catch (const std::bad_alloc&) {
        return PLF_OUT_OF_MEMORY;
    } catch (...) {
        return PLF_INVALID_ARGUMENT;
    }
}

const PresentationState* find_presentation_state(const std::vector<PresentationState>& states,
                                                 std::string_view id) noexcept {
    for (const auto& state : states) if (state.id == id) return &state;
    return nullptr;
}
}
