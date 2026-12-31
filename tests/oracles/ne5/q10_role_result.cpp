// NE5''s own reader of role-result answers (MG-5365; specs/5365-.../data-model.md). MG-1134 keeps the model's answer as
// one JSON document (`mg.role.result/1` or `/2`), also in a fence or with text around it. Only `patch.add` can be rebuilt:
// `remove` and `modify` name notes that the records don't hold. What can't be rebuilt gives no note and is counted.
#include <cmath>

#include "../metric_family/json.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

using oracle::JValue;

// The end of the JSON object that starts at `from` (one past its brace), or npos when it is cut off or too deep.
std::size_t objectEnd(const std::string& text, std::size_t from) {
    int depth = 0;
    bool inString = false;
    for (std::size_t i = from; i < text.size(); ++i) {
        const char c = text[i];
        if (inString) {
            if (c == '\\') ++i;
            else if (c == '"') inString = false;
        } else if (c == '"') {
            inString = true;
        } else if (c == '{' || c == '[') {
            if (++depth > kMaxDepth) return std::string::npos;
        } else if (c == '}' || c == ']') {
            if (--depth == 0) return i + 1;
        }
    }
    return std::string::npos;
}

// The first JSON object of the text, when it has a patch (research.md R1).
bool findDocument(const std::string& text, JValue& doc) {
    int tries = 0;
    for (std::size_t at = text.find('{'); at != std::string::npos && tries < 64; at = text.find('{', at + 1), ++tries) {
        const std::size_t end = objectEnd(text, at);
        if (end == std::string::npos) continue;
        try {
            doc = oracle::parseJson(text.substr(at, end - at));
        } catch (const std::exception&) {
            continue;
        }
        return doc.has("patch") && doc["patch"].kind == JValue::Kind::Object;
    }
    return false;
}

bool wholeNumber(const JValue& o, const std::string& key, std::int64_t low, std::int64_t high, std::int64_t& v) {
    if (!o.has(key) || o[key].kind != JValue::Kind::Number) return false;
    const double d = o[key].num;
    if (!(d >= static_cast<double>(low) && d <= static_cast<double>(high)) || d != std::floor(d)) return false;
    v = static_cast<std::int64_t>(d);
    return true;
}

int entries(const JValue& patch, const std::string& key) {
    return patch.has(key) && patch[key].kind == JValue::Kind::Array ? static_cast<int>(patch[key].size()) : 0;
}

// The role of a note: the song's track of that name, else the window's own track (a request may hold a stand-in name).
std::string roleOf(const Song& song, const Window* window, const JValue& entry) {
    if (entry.has("track") && entry["track"].kind == JValue::Kind::String)
        for (const auto& [role, out] : song.roles)
            if (out.track == entry["track"].s()) return role;
    return window ? window->role : "";
}

// The latest delivered result of the accepted attempt of this window that offers the identical note (MG-1134 FR-012).
const Receipt* offeredBy(const Note& n, int window, const Song& song, const std::vector<Receipt>& receipts) {
    if (song.arm == "P+") return nullptr;  // P+ has no tools
    for (auto r = receipts.rbegin(); r != receipts.rend(); ++r) {
        if (r->window != window || r->songId != song.id || r->arm != song.arm || r->draftState != "current" || !r->deliveredBefore)
            continue;
        for (const Note& o : r->notes)
            if (o.role == n.role && o.on == n.on && o.off == n.off && o.pitch == n.pitch && o.vel == n.vel) return &*r;
    }
    return nullptr;
}

}  // namespace

bool readRoleResult(const std::string& text, const Answer& answer, const Song& song, const std::vector<Receipt>& receipts,
                    ReadResult& out) {
    JValue doc;
    if (!findDocument(text, doc)) return false;
    out = ReadResult{};
    if (doc.has("schema") && (doc["schema"].kind != JValue::Kind::String ||
                              (doc["schema"].s() != "mg.role.result/1" && doc["schema"].s() != "mg.role.result/2"))) {
        ++out.undeclared;
        return true;
    }
    const JValue& patch = doc["patch"];
    out.undeclared = entries(patch, "remove") + entries(patch, "modify");
    if (entries(patch, "add") == 0) return true;
    const JValue& add = patch["add"];
    if (add.size() > kMaxNotes) throw Q10Refusal("ne5.bounds", "more than 100000 notes in " + song.id);
    const Window* window = nullptr;
    for (const Window& w : song.windows)
        if (w.index == answer.window) window = &w;
    constexpr std::int64_t kMaxTick = std::int64_t{1} << 40;
    for (std::size_t i = 0; i < add.size(); ++i) {
        const JValue& e = add[i];
        std::int64_t pitch = 0, start = 0, duration = 0, velocity = 0;
        const std::string role = roleOf(song, window, e);
        if (role.empty() || !wholeNumber(e, "pitch", 0, 127, pitch) || !wholeNumber(e, "start", 0, kMaxTick, start) ||
            !wholeNumber(e, "duration", 1, kMaxTick, duration) || !wholeNumber(e, "velocity", 1, 127, velocity)) {
            ++out.undeclared;
            continue;
        }
        Item it;
        it.note = Note{role, start, start + duration, static_cast<int>(pitch), static_cast<int>(velocity)};
        const Receipt* tool = offeredBy(it.note, answer.window, song, receipts);
        it.origin = tool ? "model_selected_tool" : "model_direct";
        it.causeRef = tool ? tool->resultId : answer.requestId;
        it.noteId = answer.requestId + ":" + std::to_string(i);
        out.items.push_back(std::move(it));
    }
    return true;
}

}  // namespace ne5::q10
