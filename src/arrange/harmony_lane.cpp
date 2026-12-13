// MG-439 harmony lane (see include/midigenesis/arrange/harmony_lane.h). Qt-free.
#include "midigenesis/arrange/harmony_lane.h"

#include <algorithm>
#include <numeric>

#include "midigenesis/theory/theory.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {

const char* kPitchNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

bool intersects(Tick a0, Tick a1, Tick b0, Tick b1) { return a0 < b1 && b0 < a1; }

int barOfTick(const TimeMap& tm, Tick t) { return tm.tickToBar(t).bar; }

edit::Region spanBars(const TimeMap& tm, Tick start, Tick duration) {
    const int a = barOfTick(tm, start);
    const auto endPos = tm.tickToBar(start + std::max<Tick>(duration, 0));
    const int b = endPos.bar + (endPos.tickInBar > 0 ? 1 : 0);
    return {a, std::max(a + 1, b)};
}

edit::Region unite(edit::Region x, edit::Region y) { return {std::min(x.startBar, y.startBar), std::max(x.endBar, y.endBar)}; }

std::string chordText(const ChordEvent& c) { return "'" + c.symbol + "'"; }

std::string positionText(const MusicalPosition& p) { return "bar " + std::to_string(p.bar + 1) + " beat " + std::to_string(p.beat + 1); }

Status validateRef(const Composition& song, const ChordRef& r) {
    if (r.fingerprint != tl::songFingerprint(song) || r.index >= song.chords.size() || song.chords[r.index].start != r.start ||
        song.chords[r.index].duration != r.duration || song.chords[r.index].symbol != r.symbol)
        return Status::fail("harmony.stale_reference", "the selected chord changed or the song changed since it was selected; select it again");
    return okStatus();
}

// Start tick and length of a whole-beat span; harmony.bad_position / harmony.bad_length.
Result<std::pair<Tick, Tick>> beatSpan(const TimeMap& tm, int bar, int beat, int lengthBeats) {
    using R = Result<std::pair<Tick, Tick>>;
    if (bar < 0 || beat < 0) return R::fail("harmony.bad_position", "the position must be at or after bar 1 beat 1");
    auto t = tm.tickAt(MusicalPosition{bar, beat, 0});
    if (!t) return R::fail("harmony.bad_position", "bar " + std::to_string(bar + 1) + " has no beat " + std::to_string(beat + 1));
    if (lengthBeats < 1) return R::fail("harmony.bad_length", "a chord lasts at least one beat");
    return std::make_pair(t.value(), static_cast<Tick>(lengthBeats) * tm.ticksPerBeat(bar));
}

// The edited chord at `index` must not overlap a chord it did not overlap before (before = nullptr for added chords).
Status checkNoNewOverlap(const std::vector<ChordEvent>& after, std::size_t index, const std::vector<ChordEvent>* before, std::size_t beforeIndex) {
    const ChordEvent& e = after[index];
    for (std::size_t j = 0; j < after.size(); ++j) {
        if (j == index) continue;
        const ChordEvent& o = after[j];
        if (!intersects(e.start, e.start + e.duration, o.start, o.start + o.duration)) continue;
        bool was = false;
        if (before) {
            const ChordEvent& b = (*before)[beforeIndex];
            was = intersects(b.start, b.start + b.duration, o.start, o.start + o.duration);
        }
        if (!was) return Status::fail("harmony.overlap", "the chord would overlap " + chordText(o) + "; shorten or move one of them first");
    }
    return okStatus();
}

Status validateKey(const KeySignature& k) {
    if (k.tonic < 0 || k.tonic > 11) return Status::fail("harmony.bad_key", "the key's tonic must be a pitch class 0..11");
    if (!theory::findScale(k.scale)) return Status::fail("harmony.bad_key", "unknown scale '" + k.scale + "'");
    return okStatus();
}

}  // namespace

std::string keyName(const KeySignature& k) {
    const std::string tonic = k.tonic >= 0 && k.tonic < 12 ? kPitchNames[k.tonic] : "?";
    return tonic + " " + k.scale;
}

KeySignature keyAtBar(const Composition& song, int bar) {
    KeySignature k = song.key;
    int best = -1;
    for (const auto& kc : song.keyChanges)
        if (kc.bar <= bar && kc.bar >= best) {
            best = kc.bar;
            k = kc.key;
        }
    return k;
}

HarmonyLane buildHarmonyLane(const Composition& song) {
    HarmonyLane lane;
    lane.fingerprint = tl::songFingerprint(song);
    std::vector<std::size_t> order(song.chords.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.chords[a].start < song.chords[b].start; });
    for (std::size_t i : order) {
        const ChordEvent& c = song.chords[i];
        ChordItem it;
        it.index = i;
        it.start = c.start;
        it.end = c.start + c.duration;
        it.pos = c.start >= 0 ? song.timeMap.positionAt(c.start) : MusicalPosition{};
        const Tick tpb = song.timeMap.ticksPerBeat(it.pos.bar);
        it.lengthBeats = c.duration > 0 && tpb > 0 && c.duration % tpb == 0 ? static_cast<int>(c.duration / tpb) : -1;
        it.symbol = c.symbol;
        it.roman = c.roman;
        it.key = keyAtBar(song, it.pos.bar);
        it.keyName = keyName(it.key);
        it.locked = c.locked;
        it.zeroLength = c.duration <= 0;
        for (std::size_t j = 0; j < song.chords.size(); ++j)
            if (j != i && intersects(c.start, it.end, song.chords[j].start, song.chords[j].start + song.chords[j].duration)) it.overlaps = true;
        it.description = positionText(it.pos) + ", " + c.symbol + (c.roman.empty() ? std::string(" (numeral unknown)") : " (" + c.roman + ")") + ", " +
                         (it.lengthBeats > 0 ? std::to_string(it.lengthBeats) + " beats" : std::to_string(c.duration) + " ticks") + ", key " + it.keyName;
        if (c.bass >= 0 && c.bass < 12 && c.bass != c.root) it.description += std::string(", bass ") + kPitchNames[c.bass];
        if (c.estimated) it.description += ", estimated";
        if (it.locked) it.description += ", locked";
        if (it.overlaps) it.description += ", overlaps another chord";
        if (it.zeroLength) it.description += ", no length";
        lane.chords.push_back(std::move(it));
    }
    lane.keys.push_back(KeyItem{0, song.key, keyName(song.key), true});
    std::vector<KeyChange> kcs = song.keyChanges;
    std::stable_sort(kcs.begin(), kcs.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    for (const auto& kc : kcs) lane.keys.push_back(KeyItem{kc.bar, kc.key, keyName(kc.key), false});
    return lane;
}

std::string HarmonyLane::text() const {
    std::string t;
    for (const auto& k : keys) t += (k.initial ? "Song key " : "Key change at bar " + std::to_string(k.bar + 1) + ": ") + k.name + "\n";
    if (chords.empty()) t += "No chords\n";
    for (const auto& c : chords) t += c.description + "\n";
    return t;
}

Result<ChordRef> chordRef(const Composition& song, std::size_t index) {
    if (index >= song.chords.size()) return Result<ChordRef>::fail("harmony.no_chord", "chord " + std::to_string(index + 1) + " does not exist");
    const ChordEvent& c = song.chords[index];
    return ChordRef{index, c.start, c.duration, c.symbol, tl::songFingerprint(song)};
}

Result<HarmonyPreview> previewHarmonyEdit(const Composition& song, const HarmonyEdit& e) {
    using R = Result<HarmonyPreview>;
    HarmonyPreview pv;
    pv.baseFingerprint = tl::songFingerprint(song);
    pv.result = song;
    Composition& c = pv.result;
    const bool chordEdit = e.kind == HarmonyEditKind::SetSymbol || e.kind == HarmonyEditKind::SetSpan ||
                           e.kind == HarmonyEditKind::DeleteChord || e.kind == HarmonyEditKind::SetLock;
    if (chordEdit) {
        auto ok = validateRef(song, e.ref);
        if (!ok) return ok.error();
    }
    const std::size_t i = e.ref.index;
    switch (e.kind) {
        case HarmonyEditKind::SetSymbol: {
            const ChordEvent& old = song.chords[i];
            if (old.locked) return R::fail("harmony.locked", "chord " + chordText(old) + " is locked; unlock it first");
            if (e.symbol == old.symbol && !old.estimated) return R::fail("harmony.no_change", "the chord already has that symbol");
            if (!theory::parseChordSymbol(e.symbol)) {
                auto p = theory::parseChordSymbol(e.symbol);
                return R::fail("harmony.bad_symbol", "'" + e.symbol + "' is not a chord symbol: " + p.error().message);
            }
            auto region = edit::setChordSymbol(c, i, e.symbol);
            if (!region) return R::fail("harmony.bad_symbol", region.error().message);
            pv.region = region.value();
            pv.label = e.symbol == old.symbol ? "Confirm chord " + chordText(old) : "Change chord " + chordText(old) + " to '" + e.symbol + "'";
            break;
        }
        case HarmonyEditKind::SetSpan: {
            const ChordEvent& old = song.chords[i];
            if (old.locked) return R::fail("harmony.locked", "chord " + chordText(old) + " is locked; unlock it first");
            auto span = beatSpan(song.timeMap, e.bar, e.beat, e.lengthBeats);
            if (!span) return span.error();
            if (span->first == old.start && span->second == old.duration) return R::fail("harmony.no_change", "the chord already has that position and length");
            c.chords[i].start = span->first;
            c.chords[i].duration = span->second;
            auto ov = checkNoNewOverlap(c.chords, i, &song.chords, i);
            if (!ov) return ov.error();
            pv.region = unite(spanBars(song.timeMap, old.start, old.duration), spanBars(song.timeMap, span->first, span->second));
            pv.label = "Move chord " + chordText(old) + " to " + positionText(MusicalPosition{e.bar, e.beat, 0});
            break;
        }
        case HarmonyEditKind::AddChord: {
            auto parsed = theory::parseChordSymbol(e.symbol);
            if (!parsed) return R::fail("harmony.bad_symbol", "'" + e.symbol + "' is not a chord symbol: " + parsed.error().message);
            auto span = beatSpan(song.timeMap, e.bar, e.beat, e.lengthBeats);
            if (!span) return span.error();
            ChordEvent ch;
            ch.start = span->first;
            ch.duration = span->second;
            ch.symbol = e.symbol;
            ch.root = parsed.value().root;
            ch.bass = parsed.value().bass;
            ch.pitchClasses = parsed.value().pitchClasses();
            c.chords.push_back(ch);
            auto ov = checkNoNewOverlap(c.chords, c.chords.size() - 1, nullptr, 0);
            if (!ov) return ov.error();
            std::stable_sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
            pv.region = spanBars(song.timeMap, ch.start, ch.duration);
            pv.label = "Add chord '" + e.symbol + "' at " + positionText(MusicalPosition{e.bar, e.beat, 0});
            break;
        }
        case HarmonyEditKind::DeleteChord: {
            const ChordEvent& old = song.chords[i];
            if (old.locked) return R::fail("harmony.locked", "chord " + chordText(old) + " is locked; unlock it first");
            pv.region = spanBars(song.timeMap, old.start, old.duration);
            pv.label = "Delete chord " + chordText(old);
            c.chords.erase(c.chords.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
        case HarmonyEditKind::SetLock: {
            const ChordEvent& old = song.chords[i];
            if (old.locked == e.locked) return R::fail("harmony.no_change", e.locked ? "the chord is already locked" : "the chord is already unlocked");
            c.chords[i].locked = e.locked;
            pv.region = {0, 0};
            pv.label = (e.locked ? "Lock chord " : "Unlock chord ") + chordText(old);
            break;
        }
        case HarmonyEditKind::SetKeyChange: {
            auto ok = validateKey(e.key);
            if (!ok) return ok.error();
            if (e.bar < 0) return R::fail("harmony.bad_position", "a key change needs a bar at or after bar 1");
            if (e.bar == 0) {
                if (c.key == e.key) return R::fail("harmony.no_change", "the song is already in " + keyName(e.key));
                c.key = e.key;
                pv.label = "Set song key to " + keyName(e.key);
            } else {
                auto it = std::find_if(c.keyChanges.begin(), c.keyChanges.end(), [&](const KeyChange& k) { return k.bar == e.bar; });
                if (it != c.keyChanges.end()) {
                    if (it->key == e.key) return R::fail("harmony.no_change", "bar " + std::to_string(e.bar + 1) + " already changes to " + keyName(e.key));
                    it->key = e.key;
                } else {
                    c.keyChanges.push_back(KeyChange{e.bar, e.key});
                    std::stable_sort(c.keyChanges.begin(), c.keyChanges.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
                }
                pv.label = "Key change to " + keyName(e.key) + " at bar " + std::to_string(e.bar + 1);
            }
            pv.region = {0, 0};
            break;
        }
        case HarmonyEditKind::RemoveKeyChange: {
            auto it = std::find_if(c.keyChanges.begin(), c.keyChanges.end(), [&](const KeyChange& k) { return k.bar == e.bar; });
            if (it == c.keyChanges.end()) return R::fail("harmony.no_key_change", "there is no key change at bar " + std::to_string(e.bar + 1));
            pv.label = "Remove key change at bar " + std::to_string(e.bar + 1);
            c.keyChanges.erase(it);
            pv.region = {0, 0};
            break;
        }
    }
    pv.summary = pv.label + ".";
    if (pv.region.endBar > pv.region.startBar)
        pv.summary += " A later regeneration may change bars " + std::to_string(pv.region.startBar + 1) + "-" + std::to_string(pv.region.endBar) + " only.";
    pv.summary += " Notes, tracks, sections and tempo are not changed.";
    return pv;
}

Status commitHarmonyEdit(Composition& song, const HarmonyEdit& e, const std::string& expectedFingerprint) {
    if (tl::songFingerprint(song) != expectedFingerprint)
        return Status::fail("harmony.stale_preview", "the song changed after the preview; preview the edit again");
    auto pv = previewHarmonyEdit(song, e);
    if (!pv) return pv.error();
    song = std::move(pv).take().result;
    return okStatus();
}

}  // namespace mg::arrange
