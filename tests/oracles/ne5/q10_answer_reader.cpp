// NE5''s own reader of the declared answer subset (MG-1149 T013; contracts/q10-input-records.md "Answer subset as
// implemented"). Line oriented, one statement per line, `#` comments. Not the product MGL grammar: any other statement
// produces nothing and is counted as an undeclared construct (fail closed: its exported notes stay unattributed).
#include <sstream>

#include "q10.h"

namespace ne5::q10 {

namespace {

struct Ctx {
    const Song& song;
    const std::vector<Receipt>& receipts;
    std::string req;
    int seq = 0;
    int undeclared = 0;
    std::size_t emitted = 0;
};

std::vector<std::string> split(const std::string& line) {
    std::string s = line.substr(0, line.find('#'));
    std::istringstream in(s);
    std::vector<std::string> t;
    std::string w;
    while (in >> w) t.push_back(w);
    return t;
}

bool toInt(const std::string& s, std::int64_t& v) {
    if (s.empty()) return false;
    std::size_t i = (s[0] == '-') ? 1 : 0;
    if (i == s.size()) return false;
    for (std::size_t k = i; k < s.size(); ++k)
        if (s[k] < '0' || s[k] > '9') return false;
    try {
        v = std::stoll(s);
    } catch (const std::exception&) {
        return false;
    }
    return true;
}

// Unattributed reason for a tool result the answer selects, or "" when it may be used (q10-rule-v2 §4(1)).
std::string receiptReason(const Ctx& c, const Receipt* r) {
    if (!r) return "missing_record";
    if (c.song.arm == "P+") return "undeclared_construct";  // P+ has no tools
    if (r->songId != c.song.id) return "foreign_song";
    if (r->arm != c.song.arm) return "foreign_arm";
    if (r->draftState == "stale") return "stale_revision";
    if (r->draftState == "rejected") return "rejected_draft";
    if (r->draftState != "current") return "missing_record";
    if (!r->deliveredBefore) return "future_result";
    return "";
}

const Receipt* findReceipt(const Ctx& c, const std::string& id) {
    for (const Receipt& r : c.receipts)
        if (r.resultId == id) return &r;
    return nullptr;
}

void count(Ctx& c, std::size_t n) {
    c.emitted += n;
    if (c.emitted > kMaxNotes) throw Q10Refusal("ne5.bounds", "more than 100000 notes in " + c.song.id);
}

std::vector<Item> block(Ctx& c, const std::vector<std::vector<std::string>>& lines, std::size_t& i, int depth,
                        bool& closed);

// Wraps the items of a block: copies at the given shifts, chain prefixed with the block kind.
std::vector<Item> wrap(Ctx& c, const std::vector<Item>& inner, const std::vector<std::int64_t>& shifts,
                       const std::string& kind) {
    std::vector<Item> out;
    for (std::size_t k = 0; k < shifts.size(); ++k)
        for (const Item& it : inner) {
            Item x = it;
            x.note.on += shifts[k];
            x.note.off += shifts[k];
            x.chain.insert(x.chain.begin(), kind);
            if (shifts.size() > 1) x.noteId = it.noteId + "#" + std::to_string(k);
            out.push_back(std::move(x));
        }
    count(c, out.size());
    return out;
}

std::vector<Item> block(Ctx& c, const std::vector<std::vector<std::string>>& lines, std::size_t& i, int depth,
                        bool& closed) {
    if (depth > kMaxDepth) throw Q10Refusal("ne5.bounds", "transform depth above 32 in " + c.song.id);
    std::vector<Item> out;
    closed = false;
    while (i < lines.size()) {
        const auto& t = lines[i++];
        if (t.empty()) continue;
        const std::string& w = t[0];
        if (w == "}") {
            closed = true;
            return out;
        }
        std::int64_t a = 0, b = 0;
        if (w == "note" && (t.size() == 6 || t.size() == 7)) {
            std::int64_t on = 0, dur = 0, pitch = 0, vel = 0;
            if (!toInt(t[2], on) || !toInt(t[3], dur) || !toInt(t[4], pitch) || !toInt(t[5], vel)) {
                ++c.undeclared;
                continue;
            }
            std::string id = c.req + ":" + std::to_string(c.seq++);
            if (t.size() == 7) {
                if (t[6].rfind("id=", 0) != 0) {
                    ++c.undeclared;
                    continue;
                }
                id = t[6].substr(3);
            }
            Item it;
            it.note = Note{t[1], on, on + dur, static_cast<int>(pitch), static_cast<int>(vel)};
            it.origin = "model_direct";
            it.causeRef = c.req;
            it.noteId = id;
            out.push_back(it);
            count(c, 1);
        } else if ((w == "tool_ref" && t.size() == 2) || (w == "tool_copy" && t.size() == 3)) {
            const Receipt* r = findReceipt(c, t[1]);
            const std::string reason = receiptReason(c, r);
            std::int64_t idx = -1;
            if (w == "tool_copy" && !toInt(t[2], idx)) {
                ++c.undeclared;
                continue;
            }
            if (!r) {
                ++c.undeclared;
                continue;
            }
            for (std::size_t k = 0; k < r->notes.size(); ++k) {
                if (idx >= 0 && static_cast<std::int64_t>(k) != idx) continue;
                Item it;
                it.note = r->notes[k];
                it.origin = "model_selected_tool";
                it.causeRef = r->resultId;
                it.noteId = r->resultId + ":" + std::to_string(k);
                it.rejected = reason;
                out.push_back(it);
            }
            count(c, r->notes.size());
        } else if ((w == "repeat" || w == "loop") && t.size() == 4 && t[3] == "{" && toInt(t[1], a) && toInt(t[2], b) &&
                   b > 0) {
            bool cl = false;
            std::vector<Item> inner = block(c, lines, i, depth + 1, cl);
            if (!cl) {
                ++c.undeclared;
                return out;
            }
            std::vector<std::int64_t> shifts;
            if (w == "repeat") {
                for (std::int64_t k = 0; k < a && k < static_cast<std::int64_t>(kMaxNotes); ++k) shifts.push_back(k * b);
            } else {
                std::int64_t first = inner.empty() ? 0 : inner.front().note.on;
                for (const Item& it : inner) first = std::min(first, it.note.on);
                for (std::int64_t k = 0; first + k * b < a && k < static_cast<std::int64_t>(kMaxNotes); ++k)
                    shifts.push_back(k * b);
            }
            auto x = wrap(c, inner, shifts, w);
            out.insert(out.end(), x.begin(), x.end());
        } else if ((w == "pattern" && t.size() >= 4 && t.back() == "{") || (w == "merge" && t.size() == 2 && t[1] == "{")) {
            std::vector<std::int64_t> shifts;
            bool ok = true;
            if (w == "pattern")
                for (std::size_t k = 2; k + 1 < t.size(); ++k) {
                    std::int64_t off = 0;
                    if (!toInt(t[k], off)) ok = false;
                    shifts.push_back(off);
                }
            else
                shifts.push_back(0);
            bool cl = false;
            std::vector<Item> inner = block(c, lines, i, depth + 1, cl);
            if (!cl || !ok) {
                ++c.undeclared;
                if (!cl) return out;
                continue;
            }
            auto x = wrap(c, inner, shifts, w);
            out.insert(out.end(), x.begin(), x.end());
        } else {
            ++c.undeclared;
            // An unknown block opener: skip to its closing brace so its content is never read as notes.
            if (t.back() == "{") {
                bool cl = false;
                block(c, lines, i, depth + 1, cl);
            }
        }
    }
    return out;
}

}  // namespace

ReadResult readAnswer(const std::string& text, const std::string& requestId, const Song& song,
                      const std::vector<Receipt>& receipts) {
    Ctx c{song, receipts, requestId};
    std::vector<std::vector<std::string>> body;
    std::int64_t from = 0, to = 0;
    bool clamp = false;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto t = split(line);
        // Answer-level declarations (whitelisted): tick conversion and clamp at the song end.
        if (!t.empty() && t[0] == "tickconv") {
            if (t.size() == 3 && toInt(t[1], from) && toInt(t[2], to) && from > 0 && to > 0) continue;
            from = to = 0;
            ++c.undeclared;
            continue;
        }
        if (t.size() == 1 && t[0] == "clamp_end") {
            clamp = true;
            continue;
        }
        body.push_back(std::move(t));
    }
    std::size_t i = 0;
    ReadResult r;
    bool closed = false;
    r.items = block(c, body, i, 0, closed);
    if (closed) ++c.undeclared;  // a stray closing brace
    for (Item& it : r.items) {
        if (from > 0) {
            // Exact scale; a remainder is left to the export tick rounding.
            it.note.on = it.note.on * to / from;
            it.note.off = it.note.off * to / from;
            it.chain.push_back("tickconv");
        }
        it.clamp = clamp;
        if (!it.chain.empty() && it.origin != "deterministic_expansion") it.origin = "deterministic_expansion";
    }
    r.undeclared = c.undeclared;
    return r;
}

}  // namespace ne5::q10
