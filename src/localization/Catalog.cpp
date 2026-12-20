#include "localization/Catalog.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>
#include <utility>

namespace cw::localization {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

/// SAX handler that validates the flat key -> string shape while parsing, so
/// duplicate keys and non-string values are rejected instead of silently
/// overwritten by the DOM parser.
class CatalogSax final : public nlohmann::json_sax<nlohmann::json> {
public:
    std::map<std::string, std::string> entries;
    std::string error;
    std::string pendingKey;

    bool fail(const std::string& message) {
        if (error.empty()) {
            error = message;
        }
        return false;
    }

    bool null() override { return fail("catalog values must be strings (found null)"); }
    bool boolean(bool) override { return fail("catalog values must be strings (found boolean)"); }
    bool number_integer(number_integer_t) override {
        return fail("catalog values must be strings (found integer)");
    }
    bool number_unsigned(number_unsigned_t) override {
        return fail("catalog values must be strings (found unsigned)");
    }
    bool number_float(number_float_t, const string_t&) override {
        return fail("catalog values must be strings (found number)");
    }
    bool binary(binary_t&) override { return fail("catalog values must be strings (found binary)"); }

    bool string(string_t& value) override {
        if (depth_ != 1 || pendingKey.empty()) {
            return fail("catalog must be a flat object of key -> string pairs");
        }
        if (value.empty()) {
            return fail("catalog value for key '" + pendingKey + "' must not be empty");
        }
        entries.emplace(pendingKey, value);
        pendingKey.clear();
        return true;
    }

    bool start_object(std::size_t) override {
        ++depth_;
        if (depth_ > 1) {
            return fail("catalog must be a flat object; nested objects are not allowed");
        }
        return true;
    }
    bool end_object() override {
        --depth_;
        return true;
    }
    bool start_array(std::size_t) override {
        return fail("catalog values must be strings; arrays are not allowed");
    }
    bool end_array() override { return true; }

    bool key(string_t& value) override {
        if (depth_ != 1) {
            return fail("catalog must be a flat object; nested keys are not allowed");
        }
        if (!isValidKey(value)) {
            return fail("invalid catalog key '" + value +
                        "' (expected [A-Z][A-Z0-9_]*)");
        }
        if (entries.find(value) != entries.end()) {
            return fail("duplicate catalog key '" + value + "'");
        }
        pendingKey = value;
        return true;
    }

    bool parse_error(std::size_t position, const std::string& token,
                     const nlohmann::detail::exception& exception) override {
        error = "JSON parse error at byte " + std::to_string(position) + " near '" + token +
                "': " + exception.what();
        return false;
    }

private:
    int depth_ = 0;
};

}  // namespace

bool isValidKey(std::string_view key) noexcept {
    if (key.empty()) {
        return false;
    }
    const auto first = static_cast<unsigned char>(key.front());
    if (first < 'A' || first > 'Z') {
        return false;
    }
    for (std::size_t i = 1; i < key.size(); ++i) {
        const auto c = static_cast<unsigned char>(key[i]);
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> extractPlaceholders(std::string_view text) {
    std::vector<std::string> names;
    std::size_t i = 0;
    while (i < text.size()) {
        if (text[i] != '{') {
            ++i;
            continue;
        }
        const std::size_t close = text.find('}', i + 1);
        if (close == std::string_view::npos) {
            break;
        }
        const std::string_view name = text.substr(i + 1, close - i - 1);
        if (!name.empty() && name.size() <= 32) {
            bool valid = true;
            for (const char ch : name) {
                const auto c = static_cast<unsigned char>(ch);
                if (!(std::isalnum(c) != 0 || c == '_')) {
                    valid = false;
                    break;
                }
            }
            if (valid) {
                names.emplace_back(name);
            }
        }
        i = close + 1;
    }
    return names;
}

bool TranslationCatalog::loadFromJson(std::string_view json, TranslationCatalog* out,
                                      std::string* errorOut) {
    if (out == nullptr) {
        setError(errorOut, "null output catalog");
        return false;
    }
    CatalogSax handler;
    const bool parsed = nlohmann::json::sax_parse(json.begin(), json.end(), &handler);
    if (!parsed) {
        setError(errorOut, handler.error.empty() ? "catalog parse failed" : handler.error);
        return false;
    }
    if (!handler.pendingKey.empty()) {
        setError(errorOut, "catalog key '" + handler.pendingKey + "' has no string value");
        return false;
    }
    if (handler.entries.empty()) {
        setError(errorOut, "catalog is empty");
        return false;
    }
    out->entries_ = std::move(handler.entries);
    return true;
}

bool TranslationCatalog::loadFromFile(const std::filesystem::path& path, TranslationCatalog* out,
                                      std::string* errorOut) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        setError(errorOut, "cannot open catalog file: " + path.string());
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string error;
    if (!loadFromJson(buffer.str(), out, &error)) {
        setError(errorOut, path.string() + ": " + error);
        return false;
    }
    return true;
}

bool TranslationCatalog::contains(std::string_view key) const noexcept {
    return find(key) != nullptr;
}

const std::string* TranslationCatalog::find(std::string_view key) const noexcept {
    // std::map::find on string_view requires a transparent comparator; keys are
    // short so a temporary string is acceptable here.
    const auto it = entries_.find(std::string(key));
    if (it == entries_.end()) {
        return nullptr;
    }
    return &it->second;
}

std::vector<std::string> TranslationCatalog::keys() const {
    std::vector<std::string> result;
    result.reserve(entries_.size());
    for (const auto& [key, value] : entries_) {
        (void)value;
        result.push_back(key);
    }
    return result;
}

std::vector<std::string> compareCatalogs(const TranslationCatalog& catalog,
                                         const TranslationCatalog& fallback,
                                         std::string_view catalogName,
                                         std::string_view fallbackName) {
    std::vector<std::string> issues;
    const std::string catalogLabel(catalogName);
    const std::string fallbackLabel(fallbackName);

    for (const auto& [key, text] : catalog.entries()) {
        const std::string* fallbackText = fallback.find(key);
        if (fallbackText == nullptr) {
            issues.push_back("key '" + key + "' in '" + catalogLabel + "' is missing in '" +
                             fallbackLabel + "'");
            continue;
        }
        std::vector<std::string> expected = extractPlaceholders(*fallbackText);
        std::vector<std::string> actual = extractPlaceholders(text);
        std::sort(expected.begin(), expected.end());
        std::sort(actual.begin(), actual.end());
        if (expected != actual) {
            issues.push_back("key '" + key + "' has different placeholders in '" + catalogLabel +
                             "' and '" + fallbackLabel + "'");
        }
    }

    for (const auto& [key, text] : fallback.entries()) {
        (void)text;
        if (!catalog.contains(key)) {
            issues.push_back("key '" + key + "' in '" + fallbackLabel + "' is missing in '" +
                             catalogLabel + "'");
        }
    }
    return issues;
}

}  // namespace cw::localization
