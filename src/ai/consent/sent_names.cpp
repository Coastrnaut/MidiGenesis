// MG-3551: see include/midigenesis/ai/sent_names.h.
#include "midigenesis/ai/sent_names.h"

#include <algorithm>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/text.h"

namespace mg::ai {

namespace {
// The text as it is when only blanks at its ends differ from the cleaned form, else the cleaned form.
std::string unlessPlain(const std::string& text, std::string cleaned) {
    const auto first = text.find_first_not_of(' ');
    const std::string inner = first == std::string::npos ? std::string() : text.substr(first, text.find_last_not_of(' ') - first + 1);
    return inner == cleaned ? text : cleaned;
}

std::string plainName(const std::string& name, std::size_t maxBytes) {
    std::string cleaned = text::cutBetweenLetters(nameForProvider(name, PrivacyPolicy{}), maxBytes);
    return name.size() > maxBytes ? cleaned : unlessPlain(name, std::move(cleaned));
}

std::string plainNote(const std::string& note) { return unlessPlain(note, text::oneLine(note)); }

std::string numbered(const Track& t, int again) {
    const std::string number = " #" + std::to_string(t.id) + (again > 1 ? " #" + std::to_string(again) : std::string());
    const std::string cleaned = nameForProvider(t.name, PrivacyPolicy{});
    return text::cutBetweenLetters(cleaned.empty() ? std::string("track") : cleaned, kMaxSentTrackNameBytes - number.size()) + number;
}
}  // namespace

std::string plainValue(std::string_view value) { return text::cutBetweenLetters(text::oneLine(value), kMaxPlainValueBytes); }

SentTrackNames::SentTrackNames(const Composition& song) {
    std::vector<std::size_t> open;  // tracks whose name is not plain
    for (const auto& t : song.tracks) {
        song_.push_back(t.name);
        sent_.push_back(plainName(t.name, kMaxSentTrackNameBytes));
        if (t.name.find_first_not_of(' ') == std::string::npos || sent_.back() != t.name) {
            open.push_back(sent_.size() - 1);
            sent_.back().clear();
        }
    }
    for (const std::size_t i : open) {
        int again = 1;
        std::string name = numbered(song.tracks[i], again);
        while (std::find(sent_.begin(), sent_.end(), name) != sent_.end()) name = numbered(song.tracks[i], ++again);
        sent_[i] = std::move(name);
    }
}

std::vector<std::size_t> SentTrackNames::tracksNamed(std::string_view name) const {
    std::vector<std::size_t> out;
    if (name.empty()) return out;
    for (const auto* names : {&song_, &sent_}) {
        for (std::size_t i = 0; i < names->size(); ++i)
            if ((*names)[i] == name) out.push_back(i);
        if (!out.empty()) break;
    }
    return out;
}

std::vector<std::string> SentTrackNames::sentFor(std::string_view songName) const {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < song_.size(); ++i)
        if (song_[i] == songName && std::find(out.begin(), out.end(), sent_[i]) == out.end()) out.push_back(sent_[i]);
    return out;
}

std::string SentTrackNames::songName(std::string_view name) const {
    const auto found = tracksNamed(name);
    if (found.size() != 1) return std::string(name);
    const std::string& own = song_[found.front()];
    return !own.empty() && std::count(song_.begin(), song_.end(), own) == 1 ? own : std::string(name);
}

Composition songForProvider(const Composition& song) {
    Composition c = song;
    const SentTrackNames names(song);
    c.title = plainName(c.title, kMaxNameBytes);
    c.key.scale = plainValue(c.key.scale);
    for (auto& k : c.keyChanges) k.key.scale = plainValue(k.key.scale);
    for (auto& s : c.sections) {
        s.label = plainName(s.label, kMaxNameBytes);
        s.type = plainName(s.type, kMaxNameBytes);
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        c.tracks[i].name = names.at(i);
        c.tracks[i].engine = plainName(c.tracks[i].engine, kMaxNameBytes);
        c.tracks[i].group = plainName(c.tracks[i].group, kMaxNameBytes);
    }
    for (auto& ch : c.chords) {
        ch.symbol = plainValue(ch.symbol);
        ch.roman = plainValue(ch.roman);
    }
    for (auto& m : c.motifs) {
        m.id = plainName(m.id, kMaxNameBytes);
        m.provenance = plainNote(m.provenance);
    }
    return c;
}

bool hasPlainNames(const Composition& song) {
    const auto name = [](const std::string& s) { return plainName(s, kMaxNameBytes) == s; };
    const auto value = [](const std::string& s) { return plainValue(s) == s; };
    const SentTrackNames names(song);
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (names.at(i) != song.tracks[i].name || !name(song.tracks[i].engine) || !name(song.tracks[i].group)) return false;
    return name(song.title) && value(song.key.scale) &&
           std::all_of(song.keyChanges.begin(), song.keyChanges.end(), [&](const KeyChange& k) { return value(k.key.scale); }) &&
           std::all_of(song.sections.begin(), song.sections.end(), [&](const Section& s) { return name(s.label) && name(s.type); }) &&
           std::all_of(song.chords.begin(), song.chords.end(), [&](const ChordEvent& c) { return value(c.symbol) && value(c.roman); }) &&
           std::all_of(song.motifs.begin(), song.motifs.end(), [&](const MotifDef& m) { return name(m.id) && plainNote(m.provenance) == m.provenance; });
}

}  // namespace mg::ai
