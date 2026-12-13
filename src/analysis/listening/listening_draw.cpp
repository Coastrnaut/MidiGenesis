// MG-1140: b5 Revision 3 listening-packet draw (see listening_draw.h). Mirrors research's draw_codes.py call for call;
// that script stays on research's side as the independent oracle and is never run by the product.
#include "midigenesis/analysis/listening_draw.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::analysis::listen {

namespace {

bool isHex64(std::string_view s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

bool endsWithMidCaseless(std::string_view s) {
    if (s.size() < 4) return false;
    std::string t(s.substr(s.size() - 4));
    for (auto& c : t) c = static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    return t == ".mid";
}

bool containsHoldout(std::string_view s) {
    std::string t(s);
    for (auto& c : t) c = static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    return t.find("holdout") != std::string::npos;
}

// Decodes one UTF-8 code point at s[i]; returns false on invalid input.
bool decodeUtf8(std::string_view s, std::size_t& i, std::uint32_t& cp) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    int len = 0;
    if (b0 < 0x80) { cp = b0; len = 1; }
    else if ((b0 & 0xE0) == 0xC0) { cp = b0 & 0x1F; len = 2; }
    else if ((b0 & 0xF0) == 0xE0) { cp = b0 & 0x0F; len = 3; }
    else if ((b0 & 0xF8) == 0xF0) { cp = b0 & 0x07; len = 4; }
    else return false;
    if (i + static_cast<std::size_t>(len) > s.size()) return false;
    for (int k = 1; k < len; ++k) {
        const auto b = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
        if ((b & 0xC0) != 0x80) return false;
        cp = (cp << 6) | (b & 0x3F);
    }
    static const std::uint32_t minFor[5] = {0, 0, 0x80, 0x800, 0x10000};
    if (cp < minFor[len] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
    i += static_cast<std::size_t>(len);
    return true;
}

bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    std::uint32_t cp = 0;
    while (i < s.size())
        if (!decodeUtf8(s, i, cp)) return false;
    return true;
}

std::string stripPy(std::string_view s) {
    const char* ws = " \t\n\r\v\f\x1c\x1d\x1e\x1f";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string_view::npos) return {};
    const auto e = s.find_last_not_of(ws);
    return std::string(s.substr(b, e - b + 1));
}

Error validation(std::string msg) { return Error{"listen.validation", std::move(msg)}; }

}  // namespace

std::string drawCode(const std::function<std::uint64_t(std::uint64_t)>& below, std::set<std::string>& used) {
    while (true) {
        std::string c;
        for (int k = 0; k < 6; ++k) c += kCodeAlphabet[static_cast<std::size_t>(below(kCodeAlphabet.size()))];
        if (used.insert(c).second) return c;
    }
}

std::string pyJsonAsciiString(std::string_view s) {
    std::string out = "\"";
    std::size_t i = 0;
    char buf[16];
    while (i < s.size()) {
        std::uint32_t cp = 0;
        if (!decodeUtf8(s, i, cp)) {  // never reached for validated input; keep the byte as U+FFFD like a decode error
            cp = 0xFFFD;
            ++i;
        }
        switch (cp) {
            case '"': out += "\\\""; continue;
            case '\\': out += "\\\\"; continue;
            case '\n': out += "\\n"; continue;
            case '\r': out += "\\r"; continue;
            case '\t': out += "\\t"; continue;
            case '\b': out += "\\b"; continue;
            case '\f': out += "\\f"; continue;
            default: break;
        }
        if (cp < 0x20 || (cp > 0x7E && cp != 0x7F)) {
            if (cp >= 0x10000) {
                const std::uint32_t v = cp - 0x10000;
                std::snprintf(buf, sizeof buf, "\\u%04x\\u%04x", 0xD800 + (v >> 10), 0xDC00 + (v & 0x3FF));
            } else {
                std::snprintf(buf, sizeof buf, "\\u%04x", cp);
            }
            out += buf;
        } else {
            out += static_cast<char>(cp);
        }
    }
    out += '"';
    return out;
}

std::string selectionSha256(std::vector<std::string> pairIds, std::vector<std::string> shas) {
    std::sort(pairIds.begin(), pairIds.end());
    std::sort(shas.begin(), shas.end());
    auto list = [](const std::vector<std::string>& v) {
        std::string s = "[";
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i) s += ", ";
            s += pyJsonAsciiString(v[i]);
        }
        return s + "]";
    };
    return sha256Hex("{\"part_a\": " + list(pairIds) + ", \"part_b\": " + list(shas) + "}");
}

std::string mappingSha256(std::vector<std::string> lines) {
    std::sort(lines.begin(), lines.end());
    std::string text;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) text += '\n';
        text += lines[i];
    }
    text += '\n';
    return sha256Hex(text);
}

std::vector<std::string> mappingLines(const DrawResult& d) {
    std::vector<std::string> lines;
    for (const auto& t : d.part_a) lines.push_back(t.file_a + "\t" + t.side_a.sha256);
    for (const auto& t : d.part_a) lines.push_back(t.file_b + "\t" + t.side_b.sha256);
    for (const auto& b : d.part_b) lines.push_back(b.filename + "\t" + b.sha256);
    return lines;
}

Status validatePairs(const std::vector<PairRow>& pairs) {
    std::set<std::pair<std::string, std::string>> seen;
    std::map<std::string, int> completePerBrief;
    for (const auto& r : pairs) {
        if (r.pair_id.empty() || r.brief_id.empty() || r.seed_label.empty() ||
            !seen.insert({r.brief_id, r.seed_label}).second)
            return validation("pairs: empty or duplicate brief/seed (" + r.brief_id + ", " + r.seed_label + ")");
        if (r.complete != "yes" && r.complete != "no")
            return validation("pairs: complete must be yes or no (" + r.pair_id + ")");
        if (r.complete != "yes") continue;
        const bool fOk = r.f_rc == "0" && isHex64(r.f_sha256) && endsWithMidCaseless(r.f_file);
        const bool oOk = r.o_rc == "0" && isHex64(r.o_sha256) && endsWithMidCaseless(r.o_file);
        if (!fOk || !oOk)
            return validation("pairs: complete row " + r.pair_id + " needs rc 0, a .mid file and a sha256");
        if (r.f_sha256 == r.o_sha256) return validation("pairs: " + r.pair_id + " has the same song on both sides");
        if (++completePerBrief[r.brief_id] > 2)
            return validation("pairs: brief " + r.brief_id + " has more than two complete rows");
    }
    return okStatus();
}

Status validatePool(const std::vector<PoolRow>& pool, const std::vector<std::string>& lanes) {
    std::set<std::string> known(lanes.begin(), lanes.end());
    if (lanes.empty() || known.size() != lanes.size()) return validation("lanes: need distinct lane names");
    std::set<std::string> unknown;
    for (const auto& r : pool)
        if (!known.count(r.lane)) unknown.insert(r.lane);
    if (!unknown.empty()) {
        std::string names;
        for (const auto& u : unknown) names += (names.empty() ? "" : ", ") + u;
        return validation("pool: lanes not in the lane list: " + names);
    }
    for (const auto& r : pool)
        if (endsWithMidCaseless(r.file) && !isHex64(r.sha256))
            return validation("pool: bad sha256 for a " + r.lane + " row");
    return okStatus();
}

Result<DrawResult> drawPacket(const std::vector<PairRow>& pairs, const std::vector<PoolRow>& pool,
                              const std::vector<std::string>& lanes, std::uint64_t drawSeed, std::uint64_t orderSeed,
                              std::size_t aMax, std::size_t bSize) {
    if (auto s = validatePairs(pairs); !s) return s.error();
    if (auto s = validatePool(pool, lanes); !s) return s.error();
    DrawResult res;
    RandomStream d(drawSeed), o(orderSeed);

    // Part A steps 1-3 (draw stream): complete rows by brief (byte order), seeds by byte order, below(2) per pair brief.
    std::map<std::string, std::vector<const PairRow*>> groups;  // std::string order = byte order
    for (const auto& r : pairs)
        if (r.complete == "yes") groups[r.brief_id].push_back(&r);
    std::vector<const PairRow*> chosen;
    for (auto& [brief, g] : groups) {
        std::stable_sort(g.begin(), g.end(), [](const PairRow* a, const PairRow* b) { return a->seed_label < b->seed_label; });
        chosen.push_back(g.size() == 2 ? g[static_cast<std::size_t>(d.below(2))] : g[0]);
    }
    std::set<std::string> allBriefs;
    for (const auto& r : pairs) allBriefs.insert(r.brief_id);
    for (const auto& b : allBriefs)
        if (!groups.count(b)) res.briefs_dropped.push_back(b);
    if (chosen.size() > aMax) {
        chosen = partialDraw(d, chosen, aMax);
        std::stable_sort(chosen.begin(), chosen.end(),
                         [](const PairRow* a, const PairRow* b) { return a->brief_id < b->brief_id; });
    }
    const std::size_t n = chosen.size();

    // Part B steps 1-5 (draw stream).
    std::set<std::string> used;
    for (const auto* r : chosen) {
        used.insert(r->f_sha256);
        used.insert(r->o_sha256);
    }
    std::map<std::string, std::vector<PoolRow>> byLane;
    std::map<std::string, std::string> seenSha;
    for (const auto& lane : lanes) {
        std::vector<const PoolRow*> rows;
        for (const auto& r : pool)
            if (r.lane == lane) rows.push_back(&r);
        std::stable_sort(rows.begin(), rows.end(), [](const PoolRow* a, const PoolRow* b) { return a->file < b->file; });
        auto& bucket = byLane[lane];
        for (const auto* r : rows) {
            if (!endsWithMidCaseless(r->file)) {
                ++res.non_mid_rows_skipped;
                continue;
            }
            if (used.count(r->sha256)) continue;
            if (auto it = seenSha.find(r->sha256); it != seenSha.end()) {
                res.duplicates_dropped.push_back({lane, r->file, r->sha256, it->second});
                continue;
            }
            seenSha[r->sha256] = lane;
            bucket.push_back(*r);
        }
        res.pool_size += bucket.size();
    }
    std::vector<std::string> present;
    for (const auto& lane : lanes)
        if (!byLane[lane].empty()) present.push_back(lane);
    if (present.size() > bSize) {
        const auto keepV = partialDraw(d, present, bSize);
        std::set<std::string> keep(keepV.begin(), keepV.end());
        std::vector<std::string> kept;
        for (const auto& l : present)
            if (keep.count(l)) kept.push_back(l);
        present = kept;
    }
    std::vector<PoolRow> picks;
    for (const auto& lane : present) {
        const auto& b = byLane[lane];
        picks.push_back(b[static_cast<std::size_t>(d.below(b.size()))]);
    }
    std::set<std::string> pickedSha;  // sha256 values are unique across the pool after the duplicate drop
    for (const auto& p : picks) pickedSha.insert(p.sha256);
    std::vector<PoolRow> rest;
    for (const auto& lane : lanes)
        for (const auto& r : byLane[lane])
            if (!pickedSha.count(r.sha256)) rest.push_back(r);
    const std::size_t fill = bSize > picks.size() ? bSize - picks.size() : 0;
    for (auto& r : partialDraw(d, rest, fill)) picks.push_back(std::move(r));
    res.lanes_present = present;

    // Order stream: sides, part A order, part B order, then codes.
    std::vector<char> sides(n / 2, 'A');
    sides.insert(sides.end(), n - n / 2, 'B');
    o.shuffle(sides);
    std::vector<std::pair<const PairRow*, char>> trials;
    for (std::size_t i = 0; i < n; ++i) trials.emplace_back(chosen[i], sides[i]);
    o.shuffle(trials);
    o.shuffle(picks);
    std::set<std::string> codes;
    const std::function<std::uint64_t(std::uint64_t)> orderBelow = [&o](std::uint64_t n) { return o.below(n); };
    auto newCode = [&]() { return drawCode(orderBelow, codes); };
    char num[24];  // a letter, up to 20 digits and the end mark: no number is ever cut
    for (std::size_t i = 0; i < trials.size(); ++i) {
        const auto* r = trials[i].first;
        std::snprintf(num, sizeof num, "A%02zu", i + 1);
        PartATrial t;
        t.trial = num;
        t.code = newCode();
        t.pair_id = r->pair_id;
        t.brief_id = r->brief_id;
        t.seed_label = r->seed_label;
        t.o_side = trials[i].second;
        DrawSide f{"F", r->f_file, r->f_sha256}, ob{"O", r->o_file, r->o_sha256};
        t.side_a = t.o_side == 'A' ? ob : f;
        t.side_b = t.o_side == 'A' ? f : ob;
        t.file_a = t.trial + "_" + t.code + "_A.wav";
        t.file_b = t.trial + "_" + t.code + "_B.wav";
        res.part_a.push_back(std::move(t));
    }
    for (std::size_t i = 0; i < picks.size(); ++i) {
        std::snprintf(num, sizeof num, "B%02zu", i + 1);
        PartBItem b;
        b.item = num;
        b.code = newCode();
        b.lane = picks[i].lane;
        b.file = picks[i].file;
        b.sha256 = picks[i].sha256;
        b.filename = b.item + "_" + b.code + ".wav";
        res.part_b.push_back(std::move(b));
    }
    res.o_on_side_a = static_cast<int>(std::count(sides.begin(), sides.end(), 'A'));
    std::vector<std::string> ids, shas;
    for (const auto* r : chosen) ids.push_back(r->pair_id);
    for (const auto& p : picks) shas.push_back(p.sha256);
    res.selection_sha256 = selectionSha256(ids, shas);
    res.mapping_sha256 = mappingSha256(mappingLines(res));
    return res;
}

Result<CsvTable> parseCsv(std::string_view bytes, const std::vector<std::string>& required) {
    if (bytes.substr(0, 3) == "\xEF\xBB\xBF") bytes.remove_prefix(3);
    if (!validUtf8(bytes)) return validation("csv: not valid UTF-8");
    // Records as Python's csv.reader (excel dialect): quotes only at a field start, "" inside quotes, CR/LF/CRLF ends.
    std::vector<std::vector<std::string>> records;
    std::vector<std::string> rec;
    std::string field;
    bool inQuotes = false, fieldStarted = false, any = false;
    auto endField = [&]() {
        rec.push_back(field);
        field.clear();
        fieldStarted = false;
    };
    auto endRecord = [&]() {
        if (any) {
            endField();
            records.push_back(rec);
        } else {
            records.emplace_back();  // blank line: skipped like DictReader
        }
        rec.clear();
        any = false;
    };
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const char c = bytes[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < bytes.size() && bytes[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
            continue;
        }
        if (c == '"' && !fieldStarted) {
            inQuotes = true;
            fieldStarted = true;
            any = true;
        } else if (c == ',') {
            endField();
            any = true;
        } else if (c == '\r' || c == '\n') {
            if (c == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n') ++i;
            endRecord();
        } else {
            field += c;
            fieldStarted = true;
            any = true;
        }
    }
    if (inQuotes) return validation("csv: unexpected end of data inside quotes");
    if (any) endRecord();
    records.erase(std::remove_if(records.begin(), records.end(), [](const auto& r) { return r.empty(); }), records.end());

    CsvTable t;
    if (records.size() <= 1) {  // no data rows: the file must carry exactly the required header (draw_codes.py)
        std::vector<std::string> head;
        if (!records.empty())
            for (const auto& h : records[0]) head.push_back(stripPy(h));
        if (head != required) {
            std::string want;
            for (const auto& r : required) want += (want.empty() ? "" : ",") + r;
            return validation("csv: header must be " + want);
        }
        t.header = records[0];
        return t;
    }
    t.header = records[0];
    std::vector<std::size_t> idx;
    for (const auto& r : required) {
        auto it = std::find(t.header.begin(), t.header.end(), r);
        if (it == t.header.end()) return validation("csv: missing column " + r);
        idx.push_back(static_cast<std::size_t>(it - t.header.begin()));
    }
    for (std::size_t k = 1; k < records.size(); ++k) {
        const auto& r = records[k];
        if (r.size() != t.header.size()) return validation("csv: ragged row " + std::to_string(k + 1));
        std::vector<std::string> vals;
        for (auto i : idx) {
            std::string v = stripPy(r[i]);
            if (containsHoldout(v)) return Error{"listen.forbidden_path", "csv: a row names a forbidden path"};
            vals.push_back(std::move(v));
        }
        t.rows.push_back(std::move(vals));
    }
    return t;
}

Result<std::vector<PairRow>> parsePairsCsv(std::string_view bytes) {
    auto t = parseCsv(bytes, {"pair_id", "brief_id", "seed_label", "f_file", "f_sha256", "f_rc", "o_file", "o_sha256",
                              "o_rc", "complete"});
    if (!t) return t.error();
    std::vector<PairRow> out;
    for (const auto& v : t->rows) out.push_back({v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9]});
    return out;
}

Result<std::vector<PoolRow>> parsePoolCsv(std::string_view bytes) {
    auto t = parseCsv(bytes, {"lane", "file", "sha256"});
    if (!t) return t.error();
    std::vector<PoolRow> out;
    for (const auto& v : t->rows) out.push_back({v[0], v[1], v[2]});
    return out;
}

}  // namespace mg::analysis::listen
