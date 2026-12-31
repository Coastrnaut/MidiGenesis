#include "brief_options.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <sstream>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/generators/song.h"
#include "param_parse.h"

namespace mg::cli {
namespace {

std::string trimmed(const std::string& s) {
    const auto first = s.find_first_not_of(" \t"), last = s.find_last_not_of(" \t");
    return first == std::string::npos ? std::string() : s.substr(first, last - first + 1);
}

// The items between `separator`; empty ones are left out.
std::vector<std::string> itemsOf(const std::string& text, char separator) {
    std::vector<std::string> out;
    std::stringstream ss(text);
    for (std::string item; std::getline(ss, item, separator);)
        if (item = trimmed(item); !item.empty()) out.push_back(item);
    return out;
}

// "90", "92.5" or "1:30" in seconds.
std::optional<double> secondsFrom(const std::string& text) {
    const auto colon = text.find(':');
    if (colon == std::string::npos) return parseNumber(text);
    const std::string minutes = text.substr(0, colon), seconds = text.substr(colon + 1);
    const auto digits = [](const std::string& s) {
        return !s.empty() && s.size() <= 4 && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    };
    if (!digits(minutes) || !digits(seconds) || seconds.size() != 2 || seconds >= "60") return std::nullopt;
    return std::stod(minutes) * 60 + std::stod(seconds);
}

}  // namespace

BriefOptions readBriefOptions(const std::map<std::string, std::string>& options) {
    BriefOptions out;
    const auto value = [&](const char* name) {
        const auto it = options.find(name);
        return it == options.end() ? std::optional<std::string>() : std::optional<std::string>(it->second);
    };
    const auto refuse = [&](int code, const std::string& message) {
        out.exitCode = code;
        out.message = message;
        return out;
    };
    for (const char* name : {"duration", "mood", "instruments", "constraints", "layers", "tuning", "lyrics"}) out.given = out.given || value(name);
    if (!out.given) return out;

    // Every field of a brief by name: a field added to SongBrief does not compile here until it has an option. The text
    // of the brief is --prompt, which has its own reader.
    auto& [prompt, genre, mood, tempo, meter, duration, instruments, constraints, layers, tuning, lyrics, reading, progression] = out.brief;
    prompt.clear();
    // MG-4135: a brief knows every style of the program's list; `generate` still checks the preset itself.
    for (const auto& id : gen::genreProfileIds())
        if (value("preset") == id) genre = id;
    mood = value("mood");
    if (const auto v = value("tempo")) tempo = parseNumber(*v);
    if (const auto v = value("meter"))
        if (const auto slash = v->find('/'); slash != std::string::npos) {  // the form N/D was checked before
            const auto n = parseNumber(v->substr(0, slash)), d = parseNumber(v->substr(slash + 1));
            if (n && d) meter = composer::Meter{static_cast<int>(std::clamp(*n, 0.0, 1e6)), static_cast<int>(std::clamp(*d, 0.0, 1e6))};
        }
    if (const auto v = value("duration")) {
        if (value("bars")) return refuse(kExitUsage, "--duration and --bars both set the length; give one of them");
        duration = secondsFrom(*v);
        if (!duration) return refuse(kExitUsage, "--duration needs seconds or minutes:seconds, for example 90 or 1:30, got '" + *v + "'");
    }
    if (const auto v = value("instruments")) {
        instruments = itemsOf(*v, ',');
        if (instruments.empty()) return refuse(kExitUsage, "--instruments needs at least one instrument, for example piano,flute");
    }
    if (const auto v = value("constraints")) {
        constraints = itemsOf(*v, ';');
        if (constraints.empty()) return refuse(kExitUsage, "--constraints needs at least one rule, for example \"no drums in the intro\"");
    }
    if (const auto v = value("layers")) {
        const auto n = parseNumber(*v);
        if (!n || *n != std::floor(*n) || std::abs(*n) > 1e6) return refuse(kExitUsage, "--layers needs a whole number, got '" + *v + "'");
        layers = static_cast<int>(*n);
    }
    tuning = value("tuning");
    lyrics = value("lyrics");  // MG-1613: changes the lead notes (applyBriefOptions)
    reading.reset();  // MG-3948: the options carry no text to read (the text is --prompt, a new request)
    progression.clear();  // MG-2269: only a brief file states chords (`mgl validate --brief`); they shape no song

    if (const auto st = composer::validateBrief(out.brief); !st.ok()) return refuse(kExitValidation, st.error().message);
    if (const auto name = composer::briefArtistReference(out.brief))
        return refuse(kExitValidation, "the options ask to imitate an artist or a work ('" + name->substr(0, 80) + "')");
    for (const std::string& item : instruments) {
        std::string lower = item;
        for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        bool known = false;
        for (const auto& [word, part] : ai::instrumentWords()) {
            if (lower != word && lower != word + "s") continue;
            known = true;
            if (std::find(out.parts.begin(), out.parts.end(), part) == out.parts.end()) out.parts.push_back(part);
        }
        if (known) continue;
        std::string words;
        for (const auto& [word, part] : ai::instrumentWords()) words += (words.empty() ? "" : ", ") + word;
        return refuse(kExitValidation, "the offline engines do not know the instrument '" + item + "'; they know: " + words);
    }
    for (const char* name : {"mood", "constraints", "layers", "tuning"})
        if (value(name)) out.unused.push_back(std::string("--") + name);
    return out;
}

// MG-1396: the genre a brief asks for, as a preset id when it names one (by id or name, any letter case). The file is a
// composer brief or a brief file with hints. nullopt: the brief states no genre.
Result<std::optional<std::string>> briefGenre(const std::string& path) {
    using R = Result<std::optional<std::string>>;
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    const std::string text(bytes.value().begin(), bytes.value().end());
    auto json = Json::parse(text);
    if (!json || !json.value().isObject()) return R::fail("cli.brief", "the brief file is not a JSON object");
    std::string genre;
    if (json.value()["hints"].isObject()) {
        genre = json.value()["hints"]["genre"].isString() ? json.value()["hints"]["genre"].asString() : std::string();
    } else {
        auto brief = composer::parseBrief(text);
        if (!brief) return brief.error();
        genre = brief.value().genre.value_or("");
    }
    if (genre.empty()) return std::optional<std::string>();
    const auto lower = [](std::string s) {
        for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return s;
    };
    for (const auto& g : gen::genreProfiles())
        if (g.preset.id == lower(genre) || lower(g.preset.name) == lower(genre)) return std::optional<std::string>(g.preset.id);
    return std::optional<std::string>(genre);
}

// MG-1966: see brief_options.h.
Result<mgl::BriefValues> briefValues(const std::string& path) {
    using R = Result<mgl::BriefValues>;
    auto genre = briefGenre(path);
    if (!genre) return genre.error();
    mgl::BriefValues out;
    out.genre = genre.value();
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    const std::string text(bytes.value().begin(), bytes.value().end());
    auto json = Json::parse(text);
    if (!json || !json.value().isObject()) return R::fail("cli.brief", "the brief file is not a JSON object");
    if (json.value()["hints"].isObject()) {
        const Json& h = json.value()["hints"];
        if (h["key"].isString()) out.key = mgl::keySpecFromText(h["key"].asString());
        return out;
    }
    auto brief = composer::parseBrief(text);
    if (!brief) return brief.error();
    if (brief.value().tempo) out.tempo = *brief.value().tempo;
    if (brief.value().meter) out.metre = std::pair<int, int>{brief.value().meter->numerator, brief.value().meter->denominator};
    const auto keys = ai::statedKeysInPrompt(brief.value().prompt);
    if (!keys.empty()) out.key = mgl::keySpecFromText(ai::describeKey(keys.front().key));
    return out;
}

Result<std::optional<double>> briefDurationSeconds(const std::string& path) {
    using R = Result<std::optional<double>>;
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    const std::string text(bytes.value().begin(), bytes.value().end());
    auto json = Json::parse(text);
    if (!json || !json.value().isObject()) return R::fail("cli.brief", "the brief file is not a JSON object");
    if (json.value()["hints"].isObject()) return std::optional<double>{};
    auto brief = composer::parseBrief(text);
    if (!brief) return brief.error();
    return brief.value().durationSeconds;
}

Result<std::vector<std::string>> briefProgression(const std::string& path) {
    using R = Result<std::vector<std::string>>;
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    const std::string text(bytes.value().begin(), bytes.value().end());
    auto json = Json::parse(text);
    if (!json || !json.value().isObject()) return R::fail("cli.brief", "the brief file is not a JSON object");
    if (json.value()["hints"].isObject()) return std::vector<std::string>{};
    auto brief = composer::parseBrief(text);
    if (!brief) return brief.error();
    return brief.value().progression;
}

}  // namespace mg::cli
