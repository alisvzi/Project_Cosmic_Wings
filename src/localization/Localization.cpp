#include "localization/Localization.h"

#include "core/Log.h"

#include <algorithm>
#include <utility>

namespace cw::localization {
namespace {

constexpr const char* kLogCategory = "localization";

void replaceAll(std::string& text, std::string_view token, std::string_view value) {
    if (token.empty()) {
        return;
    }
    std::size_t pos = 0;
    while ((pos = text.find(token, pos)) != std::string::npos) {
        text.replace(pos, token.size(), value);
        pos += value.size();
    }
}

}  // namespace

bool Localization::loadFromDirectory(const std::filesystem::path& directory,
                                     LocalizationDiagnostics* diagnostics) {
    if (diagnostics != nullptr) {
        diagnostics->errors.clear();
        diagnostics->warnings.clear();
    }
    const auto reportError = [diagnostics](const std::string& message) {
        if (diagnostics != nullptr) {
            diagnostics->errors.push_back(message);
        }
    };
    const auto reportWarning = [diagnostics](const std::string& message) {
        if (diagnostics != nullptr) {
            diagnostics->warnings.push_back(message);
        }
    };

    std::array<bool, kLocaleCount> loaded{false, false};
    for (std::size_t i = 0; i < kLocaleCount; ++i) {
        const Locale loc = localeAt(i);
        const std::filesystem::path file =
            directory / std::string(localization::localeCode(loc)) / "strings.json";
        if (!std::filesystem::exists(file)) {
            reportWarning("catalog missing for locale '" + std::string(localization::localeCode(loc)) +
                          "': " + file.string());
            continue;
        }
        std::string error;
        TranslationCatalog catalog;
        if (!catalog.loadFromFile(file, &catalog, &error)) {
            reportError(error);
            continue;
        }
        catalogs_[i] = std::move(catalog);
        loaded[i] = true;
    }

    std::size_t loadedCount = 0;
    for (const bool flag : loaded) {
        loadedCount += flag ? 1u : 0u;
    }
    if (loadedCount == 0) {
        reportError("no localization catalogs loaded from " + directory.string());
        return false;
    }

    loaded_ = loaded;
    available_.clear();
    for (std::size_t i = 0; i < kLocaleCount; ++i) {
        if (loaded_[i]) {
            available_.push_back(localeAt(i));
        }
    }
    if (!loaded_[indexOf(locale_)]) {
        locale_ = available_.front();
    }
    if (!loaded_[indexOf(fallback_)]) {
        fallback_ = available_.front();
    }
    return true;
}

bool Localization::loadCatalog(Locale locale, TranslationCatalog catalog) {
    const std::size_t index = indexOf(locale);
    if (catalog.empty()) {
        return false;
    }
    catalogs_[index] = std::move(catalog);
    loaded_[index] = true;
    available_.clear();
    for (std::size_t i = 0; i < kLocaleCount; ++i) {
        if (loaded_[i]) {
            available_.push_back(localeAt(i));
        }
    }
    if (!loaded_[indexOf(locale_)]) {
        locale_ = locale;
    }
    if (!loaded_[indexOf(fallback_)]) {
        fallback_ = locale;
    }
    return true;
}

bool Localization::loadCatalogFromJson(Locale locale, std::string_view json,
                                       std::string* errorOut) {
    TranslationCatalog catalog;
    if (!catalog.loadFromJson(json, &catalog, errorOut)) {
        return false;
    }
    return loadCatalog(locale, std::move(catalog));
}

bool Localization::loadCatalogFromFile(Locale locale, const std::filesystem::path& path,
                                       std::string* errorOut) {
    TranslationCatalog catalog;
    if (!catalog.loadFromFile(path, &catalog, errorOut)) {
        return false;
    }
    return loadCatalog(locale, std::move(catalog));
}

bool Localization::hasCatalog(Locale locale) const noexcept {
    return loaded_[indexOf(locale)];
}

const TranslationCatalog* Localization::catalog(Locale locale) const noexcept {
    return loaded_[indexOf(locale)] ? &catalogs_[indexOf(locale)] : nullptr;
}

bool Localization::setLocale(Locale locale) {
    if (!loaded_[indexOf(locale)]) {
        core::Log::warn(kLogCategory, "cannot switch to locale '" +
                                          std::string(localization::localeCode(locale)) +
                                          "': no catalog loaded");
        return false;
    }
    if (locale != locale_) {
        locale_ = locale;
        ++generation_;
    }
    return true;
}

bool Localization::setLocaleFromCode(std::string_view code) {
    const auto parsed = localeFromCode(code);
    if (!parsed.has_value()) {
        core::Log::warn(kLogCategory,
                        "unknown locale code '" + std::string(code) + "'");
        return false;
    }
    return setLocale(*parsed);
}

std::string_view Localization::translate(std::string_view key) {
    const std::size_t active = indexOf(locale_);
    if (loaded_[active]) {
        if (const std::string* text = catalogs_[active].find(key); text != nullptr) {
            return *text;
        }
    }
    const std::size_t fallbackIndex = indexOf(fallback_);
    if (fallbackIndex != active && loaded_[fallbackIndex]) {
        if (const std::string* text = catalogs_[fallbackIndex].find(key); text != nullptr) {
            return *text;
        }
    }

    const std::string missing(key);
    if (std::find(missingKeys_.begin(), missingKeys_.end(), missing) == missingKeys_.end()) {
        missingKeys_.push_back(missing);
        core::Log::warn(kLogCategory, "missing translation key '" + missing +
                                          "' for locale '" +
                                          std::string(localization::localeCode(locale_)) + "'");
    }
    return key;
}

std::string Localization::format(
    std::string_view key,
    std::initializer_list<std::pair<std::string_view, std::string_view>> args) {
    std::string result(translate(key));
    for (const auto& [name, value] : args) {
        std::string token;
        token.reserve(name.size() + 2);
        token.push_back('{');
        token.append(name);
        token.push_back('}');
        replaceAll(result, token, value);
    }
    return result;
}

std::string_view Localization::lookup(std::string_view key) const noexcept {
    const std::size_t active = indexOf(locale_);
    if (loaded_[active]) {
        if (const std::string* text = catalogs_[active].find(key); text != nullptr) {
            return *text;
        }
    }
    const std::size_t fallbackIndex = indexOf(fallback_);
    if (fallbackIndex != active && loaded_[fallbackIndex]) {
        if (const std::string* text = catalogs_[fallbackIndex].find(key); text != nullptr) {
            return *text;
        }
    }
    return key;
}

std::vector<std::string> Localization::validate() const {
    std::vector<std::string> issues;
    const std::size_t fallbackIndex = indexOf(fallback_);
    if (!loaded_[fallbackIndex]) {
        issues.push_back("fallback catalog '" + std::string(localization::localeCode(fallback_)) +
                         "' is not loaded");
        return issues;
    }
    for (std::size_t i = 0; i < kLocaleCount; ++i) {
        if (!loaded_[i] || i == fallbackIndex) {
            continue;
        }
        const std::vector<std::string> catalogIssues = compareCatalogs(
            catalogs_[i], catalogs_[fallbackIndex], localization::localeCode(localeAt(i)),
            localization::localeCode(fallback_));
        issues.insert(issues.end(), catalogIssues.begin(), catalogIssues.end());
    }
    return issues;
}

}  // namespace cw::localization
