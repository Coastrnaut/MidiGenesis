// MG-2303 played-harmony report (see harmony_report.h). Qt-free.
#include "midigenesis/analysis/harmony_report.h"

#include <cmath>

#include "midigenesis/analysis/harmony_overlay.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) cur = &c;
    return cur;
}

bool hasInterval(const ChordEvent& c, int iv) {
    for (int pc : c.pitchClasses)
        if (theory::pc(pc - c.root) == iv) return true;
    return false;
}

double round4(double v) { return std::round(v * 1e4) / 1e4; }

}  // namespace

std::string triadName(const ChordEvent& c) {
    const int r = theory::pc(c.root);
    std::string name = theory::spellPitchClass(r, r == 3 || r == 8 || r == 10);
    const bool M3 = hasInterval(c, 4), m3 = hasInterval(c, 3), P5 = hasInterval(c, 7), d5 = hasInterval(c, 6), a5 = hasInterval(c, 8);
    if (M3 && P5) return name;
    if (m3 && P5) return name + "m";
    if (m3 && d5) return name + "dim";
    if (M3 && a5) return name + "aug";
    if (M3) return name;
    if (m3) return name + "m";
    return name;
}

HarmonyReport harmonyReport(const Composition& song) {
    HarmonyReport out;
    const HarmonyOverlay o = harmonyOverlay(song);
    std::optional<std::string> lastDeclared, lastPlayed;
    for (const auto& row : o.bars) {
        HarmonyReportBar b;
        b.bar = row.bar;
        if (const ChordEvent* d = chordAt(song.chords, song.timeMap.barToTick(row.bar - 1))) b.declared = triadName(*d);
        switch (row.state) {
            case BarHarmonyState::Analysed: b.state = "analysed"; break;
            case BarHarmonyState::NoChordData: b.state = "no_chord_data"; break;
            default: b.state = "unanalysed"; break;
        }
        if (row.analysed) b.played = triadName(*row.analysed);
        if (b.declared) {
            if (lastDeclared && *lastDeclared != *b.declared) {
                b.declaredChange = true;
                out.declaredChanges.push_back(b.bar);
            }
            lastDeclared = b.declared;
        }
        if (b.played) {
            if (lastPlayed && *lastPlayed != *b.played) {
                b.playedChange = true;
                out.playedChanges.push_back(b.bar);
                bool found = false;
                for (auto& t : out.transitions)
                    if (t.from == *lastPlayed && t.to == *b.played) {
                        ++t.count;
                        found = true;
                    }
                if (!found) out.transitions.push_back({*lastPlayed, *b.played, 1, b.bar});
            }
            lastPlayed = b.played;
        }
        out.bars.push_back(std::move(b));
    }
    if (!song.chords.empty()) {
        HarmonyAgreement a;
        for (const auto& b : out.bars) {
            if (!b.declared || !b.played) continue;
            ++a.comparable;
            if (*b.declared == *b.played) ++a.agreeing;
            else a.disagreements.push_back({b.bar, *b.declared, *b.played});
        }
        if (a.comparable > 0) a.share = double(a.agreeing) / double(a.comparable);
        out.agreement = std::move(a);
    }
    return out;
}

Json harmonyReportJson(const HarmonyReport& r) {
    Json j = Json::object();
    j["schema"] = kHarmonyReportSchema;
    Json bars = Json::array();
    for (const auto& b : r.bars) {
        Json o = Json::object();
        o["bar"] = b.bar;
        o["declared"] = b.declared ? Json(*b.declared) : Json();
        o["played"] = b.played ? Json(*b.played) : Json();
        o["state"] = b.state;
        o["declared_change"] = b.declaredChange;
        o["played_change"] = b.playedChange;
        bars.push(o);
    }
    j["bars"] = bars;
    auto ints = [](const std::vector<int>& v) {
        Json a = Json::array();
        for (int x : v) a.push(Json(x));
        return a;
    };
    j["declared_changes"] = ints(r.declaredChanges);
    j["played_changes"] = ints(r.playedChanges);
    Json ts = Json::array();
    for (const auto& t : r.transitions) {
        Json o = Json::object();
        o["from"] = t.from;
        o["to"] = t.to;
        o["count"] = t.count;
        o["first_bar"] = t.firstBar;
        ts.push(o);
    }
    j["transitions"] = ts;
    if (r.agreement) {
        Json a = Json::object();
        a["comparable"] = r.agreement->comparable;
        a["agreeing"] = r.agreement->agreeing;
        a["share"] = r.agreement->share ? Json(round4(*r.agreement->share)) : Json();
        Json ds = Json::array();
        for (const auto& d : r.agreement->disagreements) {
            Json o = Json::object();
            o["bar"] = d.bar;
            o["declared"] = d.declared;
            o["played"] = d.played;
            ds.push(o);
        }
        a["disagreements"] = ds;
        j["agreement"] = a;
        j["agreement_reason"] = Json();
    } else {
        j["agreement"] = Json();
        j["agreement_reason"] = "no declared chords";
    }
    j["note"] = kHarmonyReportNote;
    return j;
}

}  // namespace mg::analysis
