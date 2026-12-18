// MG-3704: Lakh corpus selection and counts-only summary (see lakh.h and specs/3704-mg-3704-lakh-metric-scoring).
#include "lakh.h"

#include "files.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <array>
#include <set>

namespace mgevidence::lakh {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

const char* const kAttribution =
    "S1261 Lakh MIDI Dataset (Raffel 2016), CC-BY 4.0; S1262 Million Song Dataset (Bertin-Mahieux et al. 2011); "
    "S1263 tagtraum genre annotations CD2/CD2C (Schreiber 2015), research-only, non-commercial; S1264 Last.fm dataset "
    "(licence unverified, research statistics only). Statistics only: no dataset file, path, md5, track id, artist or "
    "per-file value is kept.";

namespace {

constexpr double kMinSeconds = 60.0;
constexpr double kMaxSeconds = 600.0;
constexpr int kMinPitched = 3;
constexpr double kMinShare44 = 0.9;
constexpr int kDrumChannel = 9;

// A merged map of (tick -> value): events from every chunk in chunk order, then event order; a later one wins at an
// equal tick (FR-004b).
template <typename V>
std::vector<std::pair<std::int64_t, V>> mergeByTick(std::vector<std::pair<std::int64_t, V>> events) {
    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::pair<std::int64_t, V>> out;
    for (auto& e : events) {
        if (!out.empty() && out.back().first == e.first) out.back().second = e.second;
        else out.push_back(e);
    }
    return out;
}

void appendUtf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

// One UTF-8 code point at s[i]; advances i. Returns false on an invalid sequence (i then advances by one byte).
bool nextCodePoint(std::string_view s, std::size_t& i, std::uint32_t& cp) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    int len = b0 < 0x80 ? 1 : (b0 >> 5) == 6 ? 2 : (b0 >> 4) == 14 ? 3 : (b0 >> 3) == 30 ? 4 : 0;
    if (len == 0 || i + len > s.size()) {
        ++i;
        return false;
    }
    cp = len == 1 ? b0 : len == 2 ? (b0 & 0x1F) : len == 3 ? (b0 & 0x0F) : (b0 & 0x07);
    for (int k = 1; k < len; ++k) {
        const auto b = static_cast<unsigned char>(s[i + k]);
        if ((b & 0xC0) != 0x80) {
            ++i;
            return false;
        }
        cp = (cp << 6) | (b & 0x3F);
    }
    i += len;
    return true;
}

// Simple one-to-one folding of the blocks research-lakh.md's names mostly use; `limited` marks a cased character this
// rule leaves alone (or one that full casefolding would expand, such as U+00DF and U+0130).
std::uint32_t foldCodePoint(std::uint32_t c, bool& limited) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c < 0x80) return c;
    if (c == 0xB5) return 0x3BC;                                   // micro sign -> Greek mu
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;        // Latin-1 capitals
    if (c == 0xDF) { limited = true; return c; }                   // sharp s (full folding gives "ss")
    if (c < 0x100) return c;
    if (c <= 0x17F) {                                              // Latin Extended-A
        if (c == 0x130) { limited = true; return c; }
        if (c == 0x178) return 0xFF;
        if (c == 0x17F) return 's';
        if ((c <= 0x12F || (c >= 0x132 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) && c % 2 == 0) return c + 1;
        if (((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) && c % 2 == 1) return c + 1;
        return c;
    }
    if (c <= 0x24F) { limited = true; return c; }                  // Latin Extended-B
    if (c >= 0x370 && c <= 0x3FF) {                                // Greek
        if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) return c + 32;
        if (c == 0x386) return 0x3AC;
        if (c >= 0x388 && c <= 0x38A) return c + 37;
        if (c == 0x38C) return 0x3CC;
        if (c == 0x38E || c == 0x38F) return c + 63;
        if (c == 0x3C2) return 0x3C3;                              // final sigma
        if (c >= 0x3CF) limited = true;
        return c;
    }
    if (c >= 0x400 && c <= 0x52F) {                                // Cyrillic
        if (c >= 0x410 && c <= 0x42F) return c + 32;
        if (c >= 0x400 && c <= 0x40F) return c + 80;
        if (c >= 0x460) limited = true;
        return c;
    }
    if ((c >= 0x10A0 && c <= 0x10FF) || (c >= 0x1E00 && c <= 0x1FFF) || (c >= 0x2C00 && c <= 0x2D2F) ||
        (c >= 0xA640 && c <= 0xA69F) || (c >= 0xA720 && c <= 0xA7FF) || (c >= 0xFF21 && c <= 0xFF3A) ||
        (c >= 0x10400 && c <= 0x1044F))
        limited = true;
    return c;
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

std::string trimLine(std::string_view s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.remove_suffix(1);
    return std::string(s);
}

std::vector<std::string> splitTabs(std::string_view line) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t t = line.find('\t', start);
        out.emplace_back(line.substr(start, t == std::string_view::npos ? std::string_view::npos : t - start));
        if (t == std::string_view::npos) break;
        start = t + 1;
    }
    return out;
}

}  // namespace

FileFacts fileFacts(const std::vector<std::uint8_t>& bytes) {
    FileFacts f;
    auto r = mg::midi::readSmf(bytes);
    if (!r) return f;
    const auto& smf = r.value();
    if (smf.division <= 0) return f;
    f.parsed = true;
    std::vector<std::pair<std::int64_t, std::int64_t>> tempos;  // tick, usec per quarter
    std::vector<std::pair<std::int64_t, bool>> metres;          // tick, is 4/4
    std::int64_t end = 0;
    std::set<std::pair<std::size_t, int>> pitchedParts;  // (chunk, channel) with a note off channel index 9
    for (std::size_t ti = 0; ti < smf.tracks.size(); ++ti) {
        const auto& t = smf.tracks[ti];
        for (const auto& e : t.events) {
            const std::int64_t tick = static_cast<std::int64_t>(e.tick);
            if (e.isMeta()) {
                if (e.metaType == 0x51 && e.data.size() == 3)
                    tempos.push_back({tick, (std::int64_t(e.data[0]) << 16) | (std::int64_t(e.data[1]) << 8) | e.data[2]});
                else if (e.metaType == 0x58 && e.data.size() >= 2)
                    metres.push_back({tick, e.data[0] == 4 && e.data[1] == 2});
                else if (e.metaType == 0x2F)
                    end = std::max(end, tick);
                continue;
            }
            if (e.isSysEx()) continue;
            const bool on = e.kind() == 0x90 && e.data.size() == 2 && e.data[1] > 0;
            const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && !on);
            if (off) end = std::max(end, tick);
            if (on) {
                if (e.channel() == kDrumChannel) f.drumTrack = true;
                else pitchedParts.insert({ti, e.channel()});
            }
        }
    }
    f.pitchedTracks = static_cast<int>(pitchedParts.size());
    // Seconds: integrate the merged tempo map over [0, end).
    const auto tmap = mergeByTick(std::move(tempos));
    double usec = 0.0;
    std::int64_t at = 0;
    std::int64_t cur = 500000;
    for (const auto& [tick, value] : tmap) {
        if (tick >= end) break;
        usec += static_cast<double>(tick - at) * static_cast<double>(cur);
        at = tick;
        cur = value;
    }
    usec += static_cast<double>(end - at) * static_cast<double>(cur);
    f.seconds = usec / 1e6 / static_cast<double>(smf.division);
    // 4/4 share over [0, end).
    if (end <= 0) {
        f.share44 = 1.0;
        return f;
    }
    const auto mmap = mergeByTick(std::move(metres));
    std::int64_t ticks44 = 0;
    at = 0;
    bool is44 = true;
    for (const auto& [tick, value] : mmap) {
        if (tick >= end) break;
        if (is44) ticks44 += tick - at;
        at = tick;
        is44 = value;
    }
    if (is44) ticks44 += end - at;
    f.share44 = static_cast<double>(ticks44) / static_cast<double>(end);
    return f;
}

std::string validityReason(const FileFacts& f) {
    if (!f.parsed) return "parse";
    if (f.seconds < kMinSeconds) return "length_below_60s";
    if (f.seconds > kMaxSeconds) return "length_above_600s";
    if (f.pitchedTracks < kMinPitched) return "pitched_tracks_below_3";
    if (!f.drumTrack) return "no_drum_track";
    if (f.share44 < kMinShare44) return "metre_4_4_below_90pct";
    return "";
}

std::string artistKey(std::string_view name, bool& limited) {
    limited = false;
    while (!name.empty() && isSpace(name.front())) name.remove_prefix(1);
    while (!name.empty() && isSpace(name.back())) name.remove_suffix(1);
    std::string out;
    std::size_t i = 0;
    while (i < name.size()) {
        const std::size_t start = i;
        std::uint32_t cp = 0;
        if (!nextCodePoint(name, i, cp)) {
            limited = true;
            out += name[start];
            continue;
        }
        appendUtf8(out, foldCodePoint(cp, limited));
    }
    return out;
}

int artistFold(std::string_view key) {
    const std::string hex = sha256("lakh:" + std::string(key));
    int r = 0;
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        const int byte = std::stoi(hex.substr(i, 2), nullptr, 16);
        r = (r * 256 + byte) % 5;
    }
    return r;
}

std::string escapeCell(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\t') out += "\\t";
        else if (c == '\r') out += "\\r";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

bool bestTracks(const Json& scores, std::map<std::string, BestMatch>& out, std::string& error) {
    if (!scores.isObject()) {
        error = "match_scores.json is not an object";
        return false;
    }
    for (const auto& [track, files] : scores.asObject()) {
        if (!files.isObject()) {
            error = "match_scores.json: a track's value is not an object";
            return false;
        }
        for (const auto& [md5, value] : files.asObject()) {
            if (value.type() != Json::Type::Double && value.type() != Json::Type::Int) {
                error = "match_scores.json: a score is not a number";
                return false;
            }
            const double s = value.type() == Json::Type::Int ? static_cast<double>(value.asInt()) : value.asDouble();
            auto it = out.find(md5);
            if (it == out.end() || s > it->second.score || (s == it->second.score && track < it->second.track))
                out[md5] = BestMatch{s, track};
        }
    }
    return true;
}

std::set<std::string> mismatchTracks(std::string_view text, std::size_t& unparsed) {
    std::set<std::string> out;
    unparsed = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        const std::string line = trimLine(text.substr(pos, nl - pos));
        pos = nl + 1;
        if (line.empty()) continue;
        const std::string prefix = "ERROR: <";
        const std::size_t close = line.find('>');
        if (line.compare(0, prefix.size(), prefix) != 0 || close == std::string::npos) {
            ++unparsed;
            continue;
        }
        const std::string inner = line.substr(prefix.size(), close - prefix.size());
        const std::size_t sp = inner.find(' ');
        if (sp == std::string::npos || sp == 0 || sp + 1 >= inner.size() || inner.find(' ', sp + 1) != std::string::npos) {
            ++unparsed;
            continue;
        }
        out.insert(inner.substr(sp + 1));
    }
    return out;
}

std::map<std::string, std::string> sha256List(std::string_view text) {
    std::map<std::string, std::string> out;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        const std::string line = trimLine(text.substr(pos, nl - pos));
        pos = nl + 1;
        const std::size_t sep = line.find(" *");
        if (sep != 64) continue;
        std::string path = line.substr(sep + 2);
        std::replace(path.begin(), path.end(), '\\', '/');
        out[path] = line.substr(0, 64);
    }
    return out;
}

std::map<std::string, Kept> selectByMatch(const std::map<std::string, BestMatch>& best, const std::set<std::string>& mismatch,
                                          JsonObject& summary) {
    JsonArray steps;
    JsonObject& removed = summary["removed"].isObject() ? summary["removed"].mutObject() : (summary["removed"] = Json::object()).mutObject();
    auto step = [&](const char* name, std::size_t kept, std::size_t gone) {
        JsonObject s;
        s["step"] = name;
        s["kept"] = static_cast<std::int64_t>(kept);
        s["removed"] = static_cast<std::int64_t>(gone);
        steps.emplace_back(std::move(s));
    };
    step("matched_md5", best.size(), 0);
    std::array<std::int64_t, 20> bins{};
    std::map<std::string, BestMatch> scored;
    for (const auto& [md5, b] : best) {
        int k = static_cast<int>(b.score * 20.0);  // bin k holds [0.05k, 0.05(k+1)); 1.0 goes to the last
        k = std::clamp(k, 0, 19);
        ++bins[static_cast<std::size_t>(k)];
        if (b.score >= 0.5) scored.emplace(md5, b);
    }
    step("score_cut", scored.size(), best.size() - scored.size());
    removed["score_below_0_5"] = static_cast<std::int64_t>(best.size() - scored.size());
    std::map<std::string, BestMatch> clean;
    for (const auto& [md5, b] : scored)
        if (!mismatch.count(b.track)) clean.emplace(md5, b);
    step("msd_mismatch", clean.size(), scored.size() - clean.size());
    removed["msd_mismatch"] = static_cast<std::int64_t>(scored.size() - clean.size());
    std::map<std::string, std::pair<double, std::string>> perTrack;  // track -> (score, md5)
    for (const auto& [md5, b] : clean) {
        auto it = perTrack.find(b.track);
        if (it == perTrack.end() || b.score > it->second.first || (b.score == it->second.first && md5 < it->second.second))
            perTrack[b.track] = {b.score, md5};
    }
    std::map<std::string, Kept> kept;
    for (const auto& [track, sm] : perTrack) kept[sm.second] = Kept{track, sm.first};
    step("one_per_track", kept.size(), clean.size() - kept.size());
    removed["duplicate_per_track"] = static_cast<std::int64_t>(clean.size() - kept.size());
    JsonArray binList;
    for (auto n : bins) binList.emplace_back(n);
    summary["score_bins"] = Json(std::move(binList));
    summary["steps"] = Json(std::move(steps));
    return kept;
}

bool stageSummary(std::string_view table, JsonObject& out, std::string& error) {
    std::size_t pos = table.find('\n');
    if (pos == std::string_view::npos) {
        error = "the table has no header line";
        return false;
    }
    const auto header = splitTabs(trimLine(table.substr(0, pos)));
    static const std::vector<std::string> fixed = {"file", "sha256", "scorer_sha256", "lead_track", "row_status"};
    const bool fixedOk = header.size() >= fixed.size() && std::equal(fixed.begin(), fixed.end(), header.begin());
    const std::size_t rest = fixedOk ? header.size() - fixed.size() : 1;
    if (!fixedOk || rest % 2 != 0 || rest == 0) {
        error = "the table header is not the MG-3703 form (file, sha256, scorer_sha256, lead_track, row_status, metrics, status:metrics)";
        return false;
    }
    const std::size_t n = rest / 2;
    for (std::size_t i = 0; i < n; ++i)
        if (header[fixed.size() + n + i] != "status:" + header[fixed.size() + i]) {
            error = "the table header is not the MG-3703 form (status columns do not follow the metric columns)";
            return false;
        }
    std::vector<std::int64_t> known(n, 0), unknown(n, 0);
    std::int64_t rows = 0, scored = 0, leadMapped = 0;
    std::map<std::string, std::int64_t> failedBy;
    std::string scorer;
    ++pos;
    while (pos < table.size()) {
        std::size_t nl = table.find('\n', pos);
        if (nl == std::string_view::npos) nl = table.size();
        const std::string line = trimLine(table.substr(pos, nl - pos));
        pos = nl + 1;
        if (line.empty()) continue;
        const auto cells = splitTabs(line);
        if (cells.size() != header.size()) {
            error = "a table row has " + std::to_string(cells.size()) + " cells, the header " + std::to_string(header.size());
            return false;
        }
        if (scorer.empty()) scorer = cells[2];
        else if (cells[2] != scorer) {
            error = "the table's scorer_sha256 differs between rows";
            return false;
        }
        ++rows;
        if (!cells[3].empty()) ++leadMapped;
        const std::string& status = cells[4];
        if (status == "ok") {
            ++scored;
            for (std::size_t i = 0; i < n; ++i) {
                if (cells[fixed.size() + n + i] == "known") ++known[i];
                else ++unknown[i];
            }
        } else {
            std::string reason = "other";
            for (const char* r : {"io", "parse", "melody-track"})
                if (status.rfind(std::string("error: ") + r, 0) == 0) reason = r;
            ++failedBy[reason];
        }
    }
    JsonObject metrics;
    for (std::size_t i = 0; i < n; ++i) {
        JsonObject m;
        m["known"] = known[i];
        m["unknown"] = unknown[i];
        metrics[header[fixed.size() + i]] = Json(std::move(m));
    }
    JsonObject fb;
    for (const char* r : {"io", "parse", "melody-track", "other"}) fb[r] = failedBy.count(r) ? failedBy[r] : std::int64_t(0);
    out["scorer_sha256"] = scorer;
    out["rows"] = rows;
    out["scored"] = scored;
    out["failed"] = rows - scored;
    out["failed_by_reason"] = Json(std::move(fb));
    out["metric_count"] = static_cast<std::int64_t>(n);
    out["lead_mapped_rows"] = leadMapped;
    out["metrics"] = Json(std::move(metrics));
    return true;
}

}  // namespace mgevidence::lakh
