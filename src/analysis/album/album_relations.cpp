// MG-759 (R6-100): song-to-song relations and album seams. See include/midigenesis/analysis/album_relations.h.
#include "midigenesis/analysis/album_relations.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/seam_metrics.h"

namespace mg::analysis {

namespace {

constexpr std::array<const char*, 12> kPcNames = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

bool isMinor(const KeySignature& k) { return k.scale == "minor" || k.scale == "aeolian"; }
bool isMajor(const KeySignature& k) { return k.scale == "major" || k.scale == "ionian"; }
int pc(int v) { return ((v % 12) + 12) % 12; }

std::string keyName(const KeySignature& k) { return std::string(kPcNames[static_cast<std::size_t>(pc(k.tonic))]) + " " + k.scale; }

int relativeMajorTonic(const KeySignature& k) { return isMinor(k) ? pc(k.tonic + 3) : pc(k.tonic); }

int fifthsDistance(const KeySignature& a, const KeySignature& b) {
    const int pa = pc(relativeMajorTonic(a) * 7), pb = pc(relativeMajorTonic(b) * 7);
    const int d = std::abs(pa - pb);
    return std::min(d, 12 - d);
}

double profileDistance(const KeySignature& a, const KeySignature& b) {
    const auto& va = keyProfileValues(KeyProfile::Kk, isMinor(a));
    const auto& vb = keyProfileValues(KeyProfile::Kk, isMinor(b));
    std::array<double, 12> x{}, y{};
    for (int p = 0; p < 12; ++p) {
        x[static_cast<std::size_t>(p)] = va[static_cast<std::size_t>(pc(p - a.tonic))];
        y[static_cast<std::size_t>(p)] = vb[static_cast<std::size_t>(pc(p - b.tonic))];
    }
    double mx = 0, my = 0;
    for (int i = 0; i < 12; ++i) mx += x[static_cast<std::size_t>(i)], my += y[static_cast<std::size_t>(i)];
    mx /= 12.0;
    my /= 12.0;
    double sxy = 0, sxx = 0, syy = 0;
    for (std::size_t i = 0; i < 12; ++i) {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
        syy += (y[i] - my) * (y[i] - my);
    }
    return 1.0 - sxy / std::sqrt(sxx * syy);
}

std::optional<KeySignature> notesKey(const Composition& c) {
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    auto r = estimateKeyWith(c, o);
    if (!r.ok() || !r->defined || !r->key) return std::nullopt;
    return r->key;
}

// Bars of a song: the bar holding its last tick (sections and notes), at least 1 when it has any content.
int songBars(const Composition& c) {
    const Tick end = c.endTick();
    if (end <= 0) return 0;
    const auto pos = c.timeMap.tickToBar(end);
    return std::max(c.totalBars(), pos.bar + (pos.tickInBar > 0 ? 1 : 0));
}

bool hasNotes(const Composition& c) {
    for (const auto& t : c.tracks)
        if (!t.notes.empty()) return true;
    return false;
}

double rounded(double v) { return std::round(v * 1e6) / 1e6; }
Json num(const std::optional<double>& v) { return v ? Json(rounded(*v)) : Json(); }

FieldResult notMeasured(std::string reason) { return FieldResult{"not_measured", std::move(reason)}; }

FieldResult bandOutcome(const std::optional<double>& value, const std::optional<std::pair<double, double>>& band,
                        const std::string& missingReason) {
    if (!value) return notMeasured(missingReason.empty() ? "undefined" : missingReason);
    if (!band) return FieldResult{"measured", ""};
    return FieldResult{*value >= band->first && *value <= band->second ? "pass" : "fail", ""};
}

Tick scaleTick(Tick t, int fromPpq, int toPpq) {
    if (fromPpq == toPpq) return t;
    return static_cast<Tick>((static_cast<std::int64_t>(t) * toPpq) / fromPpq);
}

KeySignature keyAtBar(const Composition& c, int bar) {
    KeySignature k = c.key;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar) k = kc.key;
    return k;
}

Json fieldJson(Json j, const FieldResult& f) {
    j["outcome"] = f.outcome;
    if (f.outcome == "not_measured") j["reason"] = f.reason;
    return j;
}

}  // namespace

bool keyRelationHolds(const std::string& relation, const KeySignature& before, const KeySignature& after) {
    const int d = pc(after.tonic - before.tonic);
    if (relation == "free") return true;
    if (relation == "same") return d == 0 && before.scale == after.scale;
    if (relation == "relative") {
        if (isMajor(before) && isMinor(after)) return pc(before.tonic + 9) == pc(after.tonic);
        if (isMinor(before) && isMajor(after)) return pc(after.tonic + 9) == pc(before.tonic);
        return false;
    }
    if (relation == "dominant") return d == 7;
    if (relation == "subdominant") return d == 5;
    if (relation == "step") return d == 1 || d == 2 || d == 10 || d == 11;
    return false;
}

KeyMeasure measureKeys(const Composition& before, const Composition& after) {
    KeyMeasure m;
    m.before = notesKey(before);
    m.after = notesKey(after);
    if (m.before && m.after) {
        m.fifths = fifthsDistance(*m.before, *m.after);
        m.profileDistance = profileDistance(*m.before, *m.after);
    } else {
        m.reason = "no_key_from_notes";
    }
    return m;
}

PairResult measurePair(const album::PairRelation& declared, const Composition& before, const Composition& after) {
    PairResult r;
    r.keyDeclared = declared.key;
    r.tempoDeclared = declared.tempo;
    r.key = measureKeys(before, after);
    if (!r.key.before || !r.key.after) r.keyOutcome = notMeasured(r.key.reason);
    else if (declared.key == "free") r.keyOutcome = FieldResult{"measured", ""};
    else r.keyOutcome = FieldResult{keyRelationHolds(declared.key, *r.key.before, *r.key.after) ? "pass" : "fail", ""};

    const Tick last = std::max<Tick>(0, before.endTick() - 1);
    r.bpmEnd = before.timeMap.bpmAt(last);
    r.bpmStart = after.timeMap.bpmAt(0);
    r.ratio = *r.bpmStart / *r.bpmEnd;
    const double q = *r.ratio;
    if (declared.tempo.relation == "free") r.tempoOutcome = FieldResult{"measured", ""};
    else if (declared.tempo.relation == "band")
        r.tempoOutcome = FieldResult{q >= declared.tempo.min && q <= declared.tempo.max ? "pass" : "fail", ""};
    else {
        const double t = album::kHalfDoubleTolerance;
        const bool ok = std::abs(q - 0.5) <= 0.5 * t || std::abs(q - 2.0) <= 2.0 * t;
        r.tempoOutcome = FieldResult{ok ? "pass" : "fail", ""};
    }
    return r;
}

Composition seamWindowComposition(const Composition& before, const Composition& after, int* barsBefore, int* barsAfter) {
    const int bBars = songBars(before), aBars = songBars(after);
    const int startBar = std::max(0, bBars - kAlbumSeamWindowBars);
    const int nA = bBars - startBar;
    const int nB = std::min(aBars, kAlbumSeamWindowBars);
    if (barsBefore) *barsBefore = nA;
    if (barsAfter) *barsAfter = nB;
    const TimeMap& ta = before.timeMap;
    const TimeMap& tb = after.timeMap;
    const int ppq = ta.ppq();
    const Tick aStart = ta.barToTick(startBar), aEnd = ta.barToTick(bBars);
    const Tick lenA = aEnd - aStart;
    const Tick bEndSrc = tb.barToTick(nB);

    Composition c;
    c.title = "album seam";
    c.timeMap = TimeMap(ppq);
    // meters (bar anchored): before window from bar 0, after window from bar nA
    c.timeMap.setMeter(0, ta.meterAtBar(startBar).numerator, ta.meterAtBar(startBar).denominator);
    for (const auto& m : ta.meters())
        if (m.bar > startBar && m.bar < bBars) c.timeMap.setMeter(m.bar - startBar, m.numerator, m.denominator);
    c.timeMap.setMeter(nA, tb.meterAtBar(0).numerator, tb.meterAtBar(0).denominator);
    for (const auto& m : tb.meters())
        if (m.bar > 0 && m.bar < nB) c.timeMap.setMeter(nA + m.bar, m.numerator, m.denominator);
    const Tick join = c.timeMap.barToTick(nA);  // == lenA for equal PPQ
    (void)lenA;
    // tempi: before from its window start, after from the join
    c.timeMap.setTempoMicros(0, ta.microsAt(aStart));
    for (const auto& t : ta.tempos())
        if (t.tick > aStart && t.tick < aEnd) c.timeMap.setTempoMicros(t.tick - aStart, t.microsPerQuarter);
    c.timeMap.setTempoMicros(join, tb.microsAt(0));
    for (const auto& t : tb.tempos())
        if (t.tick > 0 && t.tick < bEndSrc) c.timeMap.setTempoMicros(join + scaleTick(t.tick, tb.ppq(), ppq), t.microsPerQuarter);
    // keys: each window keeps its own key (the seam cadence reads its own notes_only key)
    c.key = keyAtBar(before, startBar);
    c.keyDeclared = true;
    c.keyChanges.push_back(KeyChange{nA, keyAtBar(after, 0)});
    // chords per window
    for (const auto& ch : before.chords) {
        const Tick s = std::max(ch.start, aStart), e = std::min(ch.start + ch.duration, aEnd);
        if (e <= s) continue;
        ChordEvent x = ch;
        x.start = s - aStart;
        x.duration = e - s;
        c.chords.push_back(x);
    }
    for (const auto& ch : after.chords) {
        const Tick e = std::min(ch.start + ch.duration, bEndSrc);
        if (e <= ch.start) continue;
        ChordEvent x = ch;
        x.start = join + scaleTick(ch.start, tb.ppq(), ppq);
        x.duration = scaleTick(e, tb.ppq(), ppq) - scaleTick(ch.start, tb.ppq(), ppq);
        c.chords.push_back(x);
    }
    // tracks: the before window's tracks, then each after track merged into the first unmerged before track of the
    // same role (so a part that continues across the seam is one line), else appended
    std::vector<bool> merged;
    for (const auto& t : before.tracks) {
        Track x = t;
        x.id = c.allocateId();
        x.notes.clear();
        x.controls.clear();
        for (const auto& n : t.notes) {
            if (n.start < aStart) continue;
            Note y = n;
            y.id = c.allocateId();
            y.start = n.start - aStart;
            x.notes.push_back(y);
        }
        c.tracks.push_back(std::move(x));
        merged.push_back(false);
    }
    for (const auto& t : after.tracks) {
        Track* into = nullptr;
        for (std::size_t i = 0; i < merged.size(); ++i)
            if (!merged[i] && c.tracks[i].role == t.role) {
                merged[i] = true;
                into = &c.tracks[i];
                break;
            }
        if (!into) {
            Track x = t;
            x.id = c.allocateId();
            x.notes.clear();
            x.controls.clear();
            c.tracks.push_back(std::move(x));
            into = &c.tracks.back();
        }
        for (const auto& n : t.notes) {
            if (n.start >= bEndSrc) continue;
            Note y = n;
            y.id = c.allocateId();
            const Tick e = std::min(n.end(), bEndSrc);
            y.start = join + scaleTick(n.start, tb.ppq(), ppq);
            y.duration = std::max<Tick>(1, scaleTick(e, tb.ppq(), ppq) - scaleTick(n.start, tb.ppq(), ppq));
            into->notes.push_back(y);
        }
        into->sortEvents();
    }
    Section sa;
    sa.label = "before";
    sa.type = "custom";
    sa.startBar = 0;
    sa.bars = nA;
    Section sb;
    sb.label = "after";
    sb.type = "custom";
    sb.startBar = nA;
    sb.bars = nB;
    c.sections = {sa, sb};
    return c;
}

SeamResult measureSeam(const album::PairRelation& declared, const Composition& before, const Composition& after) {
    SeamResult r;
    const Composition c = seamWindowComposition(before, after, &r.barsBefore, &r.barsAfter);
    r.windowShort = r.barsBefore < kAlbumSeamWindowBars || r.barsAfter < kAlbumSeamWindowBars;
    const auto band = [&](const std::string& id) -> std::optional<std::pair<double, double>> {
        auto it = declared.seams.find(id);
        if (it == declared.seams.end()) return std::nullopt;
        return it->second;
    };
    // the six frozen seam values of the one boundary
    std::map<std::string, std::optional<double>> values;
    std::map<std::string, std::string> reasons;
    const bool empty = !hasNotes(before) || !hasNotes(after) || r.barsBefore == 0 || r.barsAfter == 0;
    SeamReport rep;
    if (!empty) rep = seamReport(c);
    for (const auto& full : seamMetricIds()) {
        const std::string id = full.substr(std::string("seam.").size());
        if (empty) {
            reasons[id] = "empty_window";
        } else if (rep.boundaries.size() != 1) {
            reasons[id] = "no_boundary";
        } else {
            const auto& b = rep.boundaries.front();
            if (auto it = b.values.find(full); it != b.values.end()) values[id] = it->second;
            else if (auto u = b.unknown.find(full); u != b.unknown.end()) reasons[id] = u->second;
            else reasons[id] = "undefined";
        }
    }
    if (!empty && rep.boundaries.size() == 1) r.cadenceSubtype = rep.boundaries.front().cadenceSubtype;
    const KeyMeasure k = measureKeys(before, after);
    if (k.fifths) values["key_distance_fifths"] = static_cast<double>(*k.fifths);
    else reasons["key_distance_fifths"] = k.reason;
    if (k.profileDistance) values["key_profile_distance"] = *k.profileDistance;
    else reasons["key_profile_distance"] = k.reason;
    const Tick last = std::max<Tick>(0, before.endTick() - 1);
    values["tempo_ratio"] = after.timeMap.bpmAt(0) / before.timeMap.bpmAt(last);
    for (const auto& id : album::albumSeamFieldIds()) {
        SeamMetricResult m;
        if (auto it = values.find(id); it != values.end()) m.value = it->second;
        m.band = band(id);
        m.outcome = bandOutcome(m.value, m.band, reasons[id]);
        r.metrics[id] = m;
    }
    return r;
}

Result<RelationsReport> relationsReport(const album::RelationPlan& plan, const std::string& planSource,
                                        const std::vector<SongInput>& songs) {
    if (auto s = album::validateRelationPlan(plan, songs.size()); !s.ok()) return s.error();
    RelationsReport out;
    out.planSource = planSource;
    std::size_t produced = 0;
    for (const auto& s : songs)
        if (s.score) ++produced;
    if (produced < 2) {
        out.outcome = "not_applicable";
        out.reason = "fewer than two produced tracks (" + std::to_string(produced) + ")";
        return out;
    }
    for (std::size_t k = 0; k + 1 < songs.size(); ++k) {
        const SongInput& a = songs[k];
        const SongInput& b = songs[k + 1];
        const album::PairRelation& d = plan.pairs[k];
        PairResult p;
        SeamResult s;
        if (a.score && b.score) {
            p = measurePair(d, *a.score, *b.score);
            s = measureSeam(d, *a.score, *b.score);
        } else {
            p.keyDeclared = d.key;
            p.tempoDeclared = d.tempo;
            p.keyOutcome = notMeasured("no_music");
            p.tempoOutcome = notMeasured("no_music");
            for (const auto& id : album::albumSeamFieldIds()) {
                SeamMetricResult m;
                if (auto it = d.seams.find(id); it != d.seams.end()) m.band = it->second;
                m.outcome = notMeasured("no_music");
                s.metrics[id] = m;
            }
        }
        s.intended = d.intended;  // MG-1418
        p.position = s.position = static_cast<int>(k + 1);
        p.trackBefore = s.trackBefore = a.trackId;
        p.trackAfter = s.trackAfter = b.trackId;
        out.pairs.push_back(std::move(p));
        out.seams.push_back(std::move(s));
    }
    bool anyFail = false, anyPass = false;
    const auto see = [&](const FieldResult& f) {
        anyFail = anyFail || f.outcome == "fail";
        anyPass = anyPass || f.outcome == "pass";
    };
    for (const auto& p : out.pairs) see(p.keyOutcome), see(p.tempoOutcome);
    for (const auto& s : out.seams)
        for (const auto& [id, m] : s.metrics) see(m.outcome);
    out.outcome = anyFail ? "fail" : anyPass ? "pass" : "measured";
    return out;
}

Json relationsReportToJson(const RelationsReport& r) {
    Json j = Json::object();
    j["schema"] = kRelationsReportSchema;
    j["plan_source"] = r.planSource;
    j["outcome"] = r.outcome;
    if (r.outcome == "not_applicable") j["reason"] = r.reason;
    j["window_bars"] = kAlbumSeamWindowBars;
    j["key_evidence"] = "notes_only";
    j["note"] = "descriptors and guards, not quality judgements";
    Json pairs = Json::array();
    for (const auto& p : r.pairs) {
        Json e = Json::object();
        Json pos = Json::array();
        pos.push(Json(p.position));
        pos.push(Json(p.position + 1));
        e["pair"] = pos;
        Json tr = Json::array();
        tr.push(Json(p.trackBefore));
        tr.push(Json(p.trackAfter));
        e["tracks"] = tr;
        Json key = Json::object();
        key["declared"] = p.keyDeclared;
        Json km = Json::object();
        km["before"] = p.key.before ? Json(keyName(*p.key.before)) : Json();
        km["after"] = p.key.after ? Json(keyName(*p.key.after)) : Json();
        km["fifths"] = p.key.fifths ? Json(*p.key.fifths) : Json();
        km["profile_distance"] = num(p.key.profileDistance);
        key["measured"] = km;
        e["key"] = fieldJson(key, p.keyOutcome);
        Json tempo = Json::object();
        Json td = Json::object();
        td["relation"] = p.tempoDeclared.relation;
        if (p.tempoDeclared.relation == "band") {
            td["min"] = p.tempoDeclared.min;
            td["max"] = p.tempoDeclared.max;
        }
        tempo["declared"] = td;
        Json tm = Json::object();
        tm["bpm_end"] = num(p.bpmEnd);
        tm["bpm_start"] = num(p.bpmStart);
        tm["ratio"] = num(p.ratio);
        tempo["measured"] = tm;
        e["tempo"] = fieldJson(tempo, p.tempoOutcome);
        pairs.push(e);
    }
    j["pairs"] = pairs;
    Json seams = Json::array();
    for (const auto& s : r.seams) {
        Json e = Json::object();
        Json pos = Json::array();
        pos.push(Json(s.position));
        pos.push(Json(s.position + 1));
        e["pair"] = pos;
        Json tr = Json::array();
        tr.push(Json(s.trackBefore));
        tr.push(Json(s.trackAfter));
        e["tracks"] = tr;
        Json w = Json::object();
        w["bars_before"] = s.barsBefore;
        w["bars_after"] = s.barsAfter;
        w["window_short"] = s.windowShort;
        e["windows"] = w;
        e["cadence_subtype"] = s.cadenceSubtype;
        if (s.intended) {  // MG-1418: only when the plan says so, so unmarked plans keep their report bytes
            e["intended"] = true;
            e["intended_note"] = "describes the plan, not the connection quality";
        }
        Json metrics = Json::object();
        for (const auto& [id, m] : s.metrics) {
            Json x = Json::object();
            x["value"] = num(m.value);
            if (m.band) {
                Json b = Json::array();
                b.push(Json(m.band->first));
                b.push(Json(m.band->second));
                x["band"] = b;
            } else {
                x["band"] = Json();
            }
            metrics[id] = fieldJson(x, m.outcome);
        }
        e["metrics"] = metrics;
        seams.push(e);
    }
    j["seams"] = seams;
    return j;
}

const std::vector<MetricSpec>& albumSeamMetricSpecs() {
    static const std::vector<MetricSpec> specs = [] {
        std::vector<MetricSpec> v;
        for (const auto& id : album::albumSeamFieldIds()) {
            MetricSpec s;
            s.id = "album_seam." + id;
            s.category = MetricCategory::LongForm;
            s.family = "album_seam";
            s.kind = MetricKind::Descriptor;
            if (id == "key_distance_fifths") {
                s.formula = "circle-of-fifths steps between the relative majors of the notes-only keys of songs i and i+1, 0..6";
                s.units = "fifths";
                s.direction = "the songs' keys lie further apart on the circle of fifths";
            } else if (id == "key_profile_distance") {
                s.formula = "1 - pearson(Krumhansl-Kessler profile of key i, profile of key i+1), each rotated to its notes-only key";
                s.units = "ratio";
                s.direction = "the two keys' tonal hierarchies differ more";
            } else if (id == "tempo_ratio") {
                s.formula = "tempo at tick 0 of song i+1 / tempo at the last tick of song i (tempo maps)";
                s.units = "ratio";
                s.direction = "song i+1 starts faster relative to the end of song i";
            } else {
                s.formula = "seam." + id + " (frozen MG-756 definition) at the one boundary of the joined last 4 bars of song i and first 4 bars of song i+1";
                s.units = "as seam." + id;
                s.direction = "as seam." + id + " across the song-to-song seam";
            }
            s.scope = "album (adjacent song pair)";
            s.confidence = "one seam";
            s.unknownWhen = "a window is empty, the track has no music, or the frozen seam definition is undefined there";
            s.overlap = id.rfind("key_", 0) == 0 || id == "tempo_ratio" ? "independent" : "shared-input: seam." + id;
            s.fixture = "tests/r6/autonomy/album_relations (relations_check.cpp, seams_check.cpp)";
            s.source = "Krumhansl and Kessler 1982 (key distance); Kell and Tzanetakis 2013; Bittner et al. 2017; MG-756 seam definitions; original implementation (MG-759); descriptors, not quality scores";
            s.card.construct = "estimates: " + s.direction;
            s.card.status = EvidenceStatus::Unchecked;
            s.card.failureModes = "none recorded (no validity check)";
            s.card.interpretation = kMetricInterpretation;
            v.push_back(std::move(s));
        }
        return v;
    }();
    return specs;
}

}  // namespace mg::analysis
