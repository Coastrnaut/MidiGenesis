// MG-3709: GigaMIDI selection rules (see giga.h and specs/3709-mg-3709-gigamidi-selection).
#include "giga.h"

#include "lakh.h"

#include <cctype>
#include <cmath>
#include <cstdlib>

namespace mgevidence::giga {

const char* const kCsvSha256 = "68d92dde8c739005b863022fd64962fd083b177171033a95d932320ebf477dc8";
const char* const kMapSha256 = "ed04c8e2bc705b26c680eddfcf40a7da4ee6df25917fef4413e4b2402f1e4822";
const char* const kRulesSha256 = "0a62badaaf2dab882ff1200229f16a31105242018d3e9c6ea54bd2deb26f28be";
const char* const kAttribution =
    "GigaMIDI (Lee et al., TISMIR 2025), CC BY-NC 4.0, with its Spotify match and tagtraum audio-text fields; S1261 Lakh "
    "MIDI Dataset (Raffel 2016), CC-BY 4.0, and S1263 tagtraum CD2/CD2C (Schreiber 2015), research-only. Known released "
    "songs: no source rates quality. Statistics only: no dataset file, path, md5, artist, title or per-file value is kept.";

const std::vector<const char*> kReasons = {
    "no_spotify_match", "match_score_below_0_5", "no_artist_or_title", "released_no_genre", "dup_md5_lakh",
    "missing_file",     "parse",                 "dup_content_lakh",   "dup_content_giga",  "length_below_60s",
    "length_above_600s", "pitched_tracks_below_3", "no_drum_track",    "metre_4_4_below_90pct"};

namespace {

std::string lowerAscii(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return out;
}

std::string_view trim(std::string_view s, std::string_view chars = " \t\r\n") {
    while (!s.empty() && chars.find(s.front()) != std::string_view::npos) s.remove_prefix(1);
    while (!s.empty() && chars.find(s.back()) != std::string_view::npos) s.remove_suffix(1);
    return s;
}

// Comma-separated items with brackets, quotes and spaces around each item removed; empty items skipped.
std::vector<std::string_view> items(std::string_view field) {
    std::vector<std::string_view> out;
    field = trim(field, " \t\r\n[]");
    std::size_t start = 0;
    for (;;) {
        const std::size_t c = field.find(',', start);
        const auto item = trim(field.substr(start, c == std::string_view::npos ? std::string_view::npos : c - start), " \t\r\n[]'\"");
        if (!item.empty()) out.push_back(item);
        if (c == std::string_view::npos) break;
        start = c + 1;
    }
    return out;
}

bool isLabel(const std::string& g) { return !g.empty() && g.front() != '('; }

}  // namespace

CsvReader::CsvReader(std::istream& in) : in_(in), buf_(1 << 20) {}

bool CsvReader::fill() {
    if (eof_) return false;
    in_.read(buf_.data(), static_cast<std::streamsize>(buf_.size()));
    len_ = static_cast<std::size_t>(in_.gcount());
    pos_ = 0;
    if (len_ == 0) eof_ = true;
    return len_ > 0;
}

bool CsvReader::next(std::vector<std::string>& fields) {
    fields.clear();
    if (pos_ >= len_ && !fill()) return false;
    std::string field;
    bool quoted = false, afterQuote = false, any = false;
    for (;;) {
        if (pos_ >= len_ && !fill()) {
            if (quoted) malformed_ = true;
            if (any || !fields.empty() || !field.empty()) fields.push_back(std::move(field));
            return !fields.empty();
        }
        const char c = buf_[pos_++];
        any = true;
        if (quoted) {
            if (c == '"') {
                quoted = false;
                afterQuote = true;
            } else {
                field += c;
            }
            continue;
        }
        if (c == '"') {
            if (afterQuote) field += '"';  // "" inside a quoted field
            quoted = true;
            afterQuote = false;
            continue;
        }
        afterQuote = false;
        if (c == ',') {
            fields.push_back(std::move(field));
            field.clear();
        } else if (c == '\n') {
            fields.push_back(std::move(field));
            return true;
        } else if (c != '\r') {
            field += c;
        }
    }
}

bool parseGenreMap(std::string_view text, GenreMap& out, std::string& error) {
    std::size_t pos = 0;
    bool header = true;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        std::string_view line = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty()) continue;
        const std::size_t t1 = line.find('\t');
        const std::size_t t2 = t1 == std::string_view::npos ? t1 : line.find('\t', t1 + 1);
        if (t2 == std::string_view::npos) {
            error = "genre map line without three tab-separated fields";
            return false;
        }
        const auto field = line.substr(0, t1), value = line.substr(t1 + 1, t2 - t1 - 1), genre = line.substr(t2 + 1);
        if (header) {
            if (field != "field" || value != "value" || genre != "genre") {
                error = "genre map header is not 'field value genre'";
                return false;
            }
            header = false;
            continue;
        }
        std::map<std::string, std::string>* m = field == "music_styles_curated"              ? &out.curated
                                                : field == "music_style_audio_text_Tagtraum" ? &out.tagtraum
                                                                                             : nullptr;
        if (!m) {
            error = "genre map field '" + std::string(field) + "' is neither curated nor tagtraum";
            return false;
        }
        if (!m->emplace(lowerAscii(value), std::string(genre)).second) {
            error = "genre map repeats value '" + std::string(value) + "'";
            return false;
        }
    }
    if (header) {
        error = "genre map is empty";
        return false;
    }
    return true;
}

std::string fieldLabel(std::string_view field, const std::map<std::string, std::string>& map) {
    std::string label;
    for (const auto item : items(field)) {
        const auto it = map.find(lowerAscii(item));
        if (it == map.end() || !isLabel(it->second)) return {};
        if (!label.empty() && label != it->second) return {};
        label = it->second;
    }
    return label;
}

bool matchScore(std::string_view field, double& score) {
    bool any = false;
    for (const auto item : items(field)) {
        const std::string s(item);
        char* end = nullptr;
        const double v = std::strtod(s.c_str(), &end);
        if (end == s.c_str() || *end != '\0' || std::isnan(v)) return false;
        if (!any || v > score) score = v;
        any = true;
    }
    return any;
}

std::map<std::string, std::string> artistMajorities(const std::map<std::string, std::map<std::string, int>>& counts) {
    std::map<std::string, std::string> out;
    for (const auto& [key, labels] : counts) {
        int total = 0, top = 0;
        std::string topLabel;
        for (const auto& [label, n] : labels) {
            total += n;
            if (n > top) {
                top = n;
                topLabel = label;
            }
        }
        if (total >= 3 && top * 10 >= total * 7) out[key] = topLabel;
    }
    return out;
}

std::string artistKeyOf(std::string_view artist) {
    bool limited = false;
    return lakh::artistKey(trim(artist), limited);
}

Eligibility eligibility(const Row& row, const GenreMap& map, const std::map<std::string, std::string>& majorities) {
    Eligibility e;
    e.artistKey = artistKeyOf(row.artist);
    if (auto g = fieldLabel(row.curated, map.curated); !g.empty()) {
        e.genre = g;
        e.tier = "G1";
    } else if (auto g2 = fieldLabel(row.tagtraum, map.tagtraum); !g2.empty()) {
        e.genre = g2;
        e.tier = "G2";
    } else if (!e.artistKey.empty()) {
        if (const auto it = majorities.find(lakh::artistGroup(e.artistKey)); it != majorities.end()) {
            e.genre = it->second;
            e.tier = "G3";
        }
    }
    // Release evidence (amendment 9): a Spotify match with a score of at least 0.5.
    if (trim(row.sid).empty()) e.reason = "no_spotify_match";
    else if (!matchScore(row.score, e.score) || e.score < 0.5) e.reason = "match_score_below_0_5";
    // Identity (amendment 8 rule 3).
    else if (e.artistKey.empty() || trim(row.title).empty()) e.reason = "no_artist_or_title";
    // Genre (amendment 8 rule 4).
    else if (e.genre.empty()) e.reason = "released_no_genre";
    return e;
}

bool industrialTag(const Row& row) {
    for (const auto field : {row.discogs, row.lastfm, row.tagtraum})
        if (lowerAscii(field).find("industrial") != std::string::npos) return true;
    return false;
}

std::string relativeMidiPath(std::string_view filePath) {
    constexpr std::string_view prefix = "./Final_GigaMIDI_V1.1_Final/";
    if (filePath.substr(0, prefix.size()) != prefix || filePath.size() == prefix.size()) return {};
    const auto rest = filePath.substr(prefix.size());
    if (rest.find("..") != std::string_view::npos) return {};
    return std::string(rest);
}

}  // namespace mgevidence::giga
