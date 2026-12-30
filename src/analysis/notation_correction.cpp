// MG-2277: see include/midigenesis/analysis/notation_correction.h.
#include "midigenesis/analysis/notation_correction.h"

#include <stdexcept>
#include <utility>

#include "midigenesis/core/time.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {
namespace {

CorrectionOutcome refuse(std::string code, std::string reason) {
    CorrectionOutcome o;
    o.code = std::move(code);
    o.reason = std::move(reason);
    return o;
}

std::string meterText(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

// The bar that starts at `tick` in `map`, or -1 when `tick` is inside a bar.
int barStartingAt(const TimeMap& map, Tick tick) {
    const BarPosition p = map.tickToBar(tick);
    return p.tickInBar == 0 ? p.bar : -1;
}

}  // namespace

CorrectionOutcome correctNotation(Composition& song, const NotationCorrection& correction) {
    Composition next = song;
    std::vector<std::string> changes;

    if (correction.key) {
        const KeySignature& k = *correction.key;
        if (k.tonic < 0 || k.tonic > 11)
            return refuse("notation.bad_key", "The key's tonic must be one of the twelve pitch classes; nothing was changed.");
        if (!theory::findScale(k.scale).ok())
            return refuse("notation.bad_key", "The scale \"" + k.scale + "\" is not known; nothing was changed.");
        if (!(next.key == k) || !next.keyDeclared) {
            next.key = k;
            next.keyDeclared = true;
            changes.push_back("opening key set to " + theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale);  // MG-5358: by name
        }
    }

    if (correction.meter) {
        const NotationMeter m = *correction.meter;
        const TimeMap& old = song.timeMap;
        const MeterChange opening = old.meterAtBar(0);
        if (opening.numerator != m.numerator || opening.denominator != m.denominator) {
            TimeMap map(old.ppq());
            try {
                map.setTempos(old.tempos());
                map.setMeter(0, m.numerator, m.denominator);
            } catch (const std::invalid_argument&) {
                return refuse("notation.bad_meter", "The meter " + meterText(m.numerator, m.denominator) +
                                                        " cannot be used in this song; nothing was changed.");
            }
            // Later meter changes in order: each keeps its tick and moves to the bar that starts there.
            for (const MeterChange& later : old.meters()) {
                if (later.bar == 0) continue;
                const Tick tick = old.barToTick(later.bar);
                const int bar = barStartingAt(map, tick);
                if (bar < 0)
                    return refuse("notation.would_move", "The corrected meter would move the meter change at bar " +
                                                             std::to_string(later.bar + 1) + "; nothing was changed.");
                map.setMeter(bar, later.numerator, later.denominator);
                if (bar != later.bar)
                    changes.push_back("meter change at bar " + std::to_string(later.bar + 1) + " is now at bar " + std::to_string(bar + 1));
            }
            for (KeyChange& kc : next.keyChanges) {
                const int bar = barStartingAt(map, old.barToTick(kc.bar));
                if (bar < 0)
                    return refuse("notation.would_move", "The corrected meter would move the key change at bar " +
                                                             std::to_string(kc.bar + 1) + "; nothing was changed.");
                if (bar != kc.bar) changes.push_back("key change at bar " + std::to_string(kc.bar + 1) + " is now at bar " + std::to_string(bar + 1));
                kc.bar = bar;
            }
            for (Section& s : next.sections) {
                const int start = barStartingAt(map, old.barToTick(s.startBar));
                const int end = barStartingAt(map, old.barToTick(s.startBar + s.bars));
                if (start < 0 || end < 0)
                    return refuse("notation.would_move", "The corrected meter would move the section \"" + s.label + "\" at bar " +
                                                             std::to_string(s.startBar + 1) + "; nothing was changed.");
                if (start != s.startBar || end - start != s.bars)
                    changes.push_back("section \"" + s.label + "\" is now bars " + std::to_string(start + 1) + "-" + std::to_string(end));
                s.startBar = start;
                s.bars = end - start;
            }
            next.timeMap = std::move(map);
            changes.insert(changes.begin() + (correction.key && !changes.empty() && changes.front().rfind("opening key", 0) == 0 ? 1 : 0),
                           "opening meter set to " + meterText(m.numerator, m.denominator));
        }
    }

    CorrectionOutcome o;
    o.applied = true;
    if (changes.empty()) {
        o.reason = "The song already has this notation; nothing was changed.";
        return o;
    }
    o.changed = true;
    if (!next.chords.empty()) changes.push_back("chord labels are kept as imported");
    o.changes = std::move(changes);
    song = std::move(next);
    return o;
}

}  // namespace mg::analysis
