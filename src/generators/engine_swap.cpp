// MG-4274: see include/midigenesis/generators/engine_swap.h.
#include "midigenesis/generators/engine_swap.h"

#include <algorithm>
#include <utility>

#include "midigenesis/generators/song.h"

namespace mg::gen {

std::string engineSwapText(const EngineSwap& s) {
    std::string text = s.track + " in section " + s.section;
    if (s.fromBar > 0)
        text += s.fromBar == s.toBar ? " (bar " + std::to_string(s.fromBar) + ")" : " (bars " + std::to_string(s.fromBar) + "-" + std::to_string(s.toBar) + ")";
    text += ": " + s.asked + " could not write it ([" + s.code + "] " + s.reason + "), so ";
    return text + (s.played.empty() ? "it is silent" : s.played + " played");
}

std::string engineSwapLines(const std::vector<EngineSwap>& swaps, const std::string& before) {
    std::string out;
    for (const EngineSwap& s : swaps) out += before + engineSwapText(s) + "\n";
    return out;
}

std::string engineSwapNotice(const std::vector<EngineSwap>& swaps, std::size_t most) {
    const std::size_t given = most > 0 ? std::min(most, swaps.size()) : swaps.size();
    std::string text;
    for (std::size_t i = 0; i < given; ++i) text += (i > 0 ? " " : "") + engineSwapText(swaps[i]) + ".";
    if (given < swaps.size()) text += " And " + std::to_string(swaps.size() - given) + " more.";
    return text;
}

std::string enginesPlayed(const ComposeReport& report, const std::string& track) {
    bool swapped = false, silent = false;
    for (const auto& f : report.fallbacks)
        if (f.track == track) {
            swapped = true;
            silent = silent || f.detail.used.empty();
        }
    if (!swapped) return {};
    std::string text;
    if (const auto it = report.engines.find(track); it != report.engines.end())
        for (const char ch : it->second)
            if (ch != ' ') text += ch;  // "a, b" is one word in the line of a track: "a,b"
    if (silent) text += text.empty() ? "silent" : ",silent";
    return text;
}

void addEngineSwaps(Json& answer, const std::vector<EngineSwap>& swaps, std::size_t most) {
    answer["engine_swap_count"] = static_cast<std::int64_t>(swaps.size());
    addEngineSwapList(answer, swaps, most);
}

void addEngineSwapList(Json& record, const std::vector<EngineSwap>& swaps, std::size_t most) {
    if (swaps.empty()) return;
    const std::size_t given = most > 0 ? std::min(most, swaps.size()) : swaps.size();
    Json list = Json::array();
    for (std::size_t i = 0; i < given; ++i) {
        const EngineSwap& s = swaps[i];
        Json e = Json::object();
        e["track"] = s.track;
        e["section"] = s.section;
        if (s.fromBar > 0) {
            e["from_bar"] = s.fromBar;
            e["to_bar"] = s.toBar;
        }
        e["asked"] = s.asked;
        if (!s.played.empty()) e["played"] = s.played;
        e["silent"] = s.played.empty();
        e["code"] = s.code;
        e["reason"] = s.reason;
        e["message"] = engineSwapText(s);
        list.push(e);
    }
    record["engine_swaps"] = list;
}

void addEngineSwapNames(Json& answer, const std::vector<EngineSwap>& swaps) {
    addEngineSwaps(answer, swaps);
    if (swaps.empty()) return;
    Json names = Json::array();
    for (const Json& e : answer["engine_swaps"].asArray()) {
        Json name = Json::object();
        for (const auto& [key, value] : e.asObject())
            if (key != "code" && key != "reason" && key != "message") name[key] = value;
        names.push(name);
    }
    answer["engine_swaps"] = names;
}

std::vector<EngineSwap> engineSwapsFromJson(const Json& list) {
    std::vector<EngineSwap> out;
    if (!list.isArray()) return out;
    for (const Json& e : list.asArray())
        out.push_back({e["track"].asString(), e["section"].asString(), static_cast<int>(e["from_bar"].asInt(0)), static_cast<int>(e["to_bar"].asInt(0)),
                       e["asked"].asString(), e["played"].asString(), e["code"].asString(), e["reason"].asString()});
    return out;
}

std::vector<EngineSwap> engineSwaps(const ComposeReport& report) {
    std::vector<EngineSwap> out;
    for (const auto& f : report.fallbacks)
        out.push_back({f.track, f.section, f.bars > 0 ? f.startBar + 1 : 0, f.bars > 0 ? f.startBar + f.bars : 0, f.detail.requested, f.detail.used,
                       f.detail.code, f.detail.message});
    return out;
}

void writeOverEngineSwaps(std::vector<EngineSwap>& list, const std::string& track, int from, int to, const std::vector<EngineSwap>& fresh) {
    std::vector<EngineSwap> out, now;  // now: `fresh`, cut at from and to
    auto cut = [](std::vector<EngineSwap>& into, EngineSwap s, int first, int last) {
        if (first > last) return;
        s.fromBar = first;
        s.toBar = last;
        into.push_back(std::move(s));
    };
    for (const EngineSwap& s : fresh)
        if (track.empty() || s.track == track) {
            if (s.fromBar == 0) now.push_back(s);  // bars not known: kept whole
            else cut(now, s, std::max(s.fromBar, from), std::min(s.toBar, to));
        }
    for (const EngineSwap& s : list) {
        if ((!track.empty() && s.track != track) || s.toBar < from || s.fromBar > to) {
            out.push_back(s);
            continue;
        }
        // The same engine played there again for the same reason: one entry, as before.
        EngineSwap again = s;
        again.fromBar = std::max(s.fromBar, from);
        again.toBar = std::min(s.toBar, to);
        if (const auto it = std::find(now.begin(), now.end(), again); it != now.end()) {
            now.erase(it);
            out.push_back(s);
            continue;
        }
        cut(out, s, s.fromBar, from - 1);
        cut(out, s, to + 1, s.toBar);
    }
    out.insert(out.end(), now.begin(), now.end());
    list = std::move(out);
}

}  // namespace mg::gen
