// daw-reaper-reports and daw-ableton-reports (CTest governance.daw_reaper_reports / governance.daw_ableton_reports;
// MG-104 / MG-295 / MG-526; ported by MG-862 from scripts/daw/reaper_report_compare.py and
// scripts/daw/ableton_report_compare.py with the same lines and the same comparison.json bytes).
//
//   mg_repo_check daw-reaper-reports RUN_ROOT|RUN_DIR [--write]
//   mg_repo_check daw-ableton-reports RUN_ROOT|RUN_DIR [--write]
//
// Each report is the JSON that a DAW wrote after importing one MIDI file (REAPER:
// tools/daw/reaper_import_check.lua; Ableton Live: the MIDI Remote Script
// tools/daw/ableton/MidiGenesisCheck, per mode "session" / "arrangement").
// The comparer re-reads the same MIDI file with the independent SMF reader of the file-format oracles
// (tests/oracles/fileformat/smf.cpp, MG-861; written from the SMF 1.0 structure, never the product reader) and
// compares, per file:
//   REAPER: track_count, track_names, note_counts, pitch_range, first_note, last_note_end, note_channels (positions in
//     quarter notes), first_note_sec, last_note_end_sec (the imported tempo map end to end), programs, controllers
//     (CC count and first/last value; pitch bend, channel and poly pressure counts), tempo (tempo changes and time
//     signatures), markers; informational: item_end, same_key_overlaps. KNOWN_FINDINGS (track_names on single-track
//     files, last_note_end on same-key overlaps) are accepted only for SMF export version 1 runs, and the newest run
//     must be version 2.
//     MG-1088: a report with "schema_version": 2 also lists every note (midi.note_list) and control event
//     (midi.event_list); the checks notes_exact and controls_exact then compare them one by one as sorted multisets in
//     whole file ticks (host quarter notes within 1e-6 of a tick). Reports without schema_version (or 1) keep exactly
//     the lines and comparison.json bytes above; any other schema value fails the file.
//   Ableton: load, track_count, note_counts, notes (pitch, start, duration in quarter notes, velocity), muted;
//     informational: track_names, tempo, meter. Program changes, controllers and the tempo map are not readable through
//     the Live Object Model and are listed as unreadable, never as agreement. A run without reports is pending.
// RUN_DIR (REAPER: holds inputs/manifest.json; Ableton: holds inputs.json naming the inputs folder) is checked alone;
// --write stores comparison.json, otherwise an existing comparison.json must match the recomputed one. RUN_ROOT checks
// every reaper-* / ableton-* run directory below it. Exit 0 when at least one run was compared and no check is DIFFER,
// else 1; 2 without arguments; 77 "NOT RUN" (MG-1142) when the run root is missing or, for Ableton, no checked run has
// Live reports (a CTest skip, never a pass).
#include <deque>
#include <fstream>
#include <iostream>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "../../../tests/oracles/fileformat/smf.h"
#include "py_values.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using namespace pyvalues;
using oracle::EvKind;

constexpr double kQnTol = 1e-4;   // quarter notes (well under one tick at 960 PPQ)
constexpr double kSecTol = 1e-4;  // seconds
constexpr double kBpmTol = 1e-3;

// ---------------------------------------------------------------- shared helpers

std::string latin1ToUtf8(const std::string& bytes) {
    std::string out;
    for (unsigned char c : bytes) {
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

fs::path resolveArg(const Context& ctx, const std::string& arg) {
    fs::path p = pathFromUtf8(arg);
    return p.is_absolute() ? p : ctx.root / p;
}

std::string nameOf(const fs::path& p) { return utf8(p.filename()); }
std::string stemOf(const std::string& name) { return utf8(pathFromUtf8(name).stem()); }

std::optional<V> loadJson(const fs::path& p) {
    std::string err;
    const auto j = readJson(p, &err);
    if (!j) return std::nullopt;
    return fromJson(*j);
}

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

// Sorted child directories whose name starts with prefix and that hold marker (relative path).
std::vector<fs::path> runDirs(const fs::path& root, const std::string& prefix, const std::string& marker) {
    std::vector<fs::path> out;
    std::error_code ec;
    for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = nameOf(it->path());
        if (n.rfind(prefix, 0) == 0 && isFile(it->path() / pathFromUtf8(marker))) out.push_back(it->path());
    }
    std::sort(out.begin(), out.end(), [](const fs::path& a, const fs::path& b) { return utf8(a) < utf8(b); });
    return out;
}

bool close(const V& a, const V& b, double tol) {
    if (a.isNone() || b.isNone()) return a.isNone() && b.isNone();
    return std::fabs(a.num() - b.num()) <= tol;
}

std::string trackName(const std::vector<oracle::Event>& ev) {
    for (const auto& e : ev)
        if (e.kind == EvKind::Meta && e.type == 0x03) return latin1ToUtf8(e.data);
    return "";
}

// A comparison dict {check: {"agree": bool, "differences": [str]}} kept in insertion order.
struct Checks {
    std::vector<std::pair<std::string, std::vector<std::string>>> items;
    std::vector<std::string>& operator[](const std::string& k) {
        for (auto& kv : items)
            if (kv.first == k) return kv.second;
        items.emplace_back(k, std::vector<std::string>{});
        return items.back().second;
    }
};

V checkDict(bool agree, const std::vector<std::string>& diffs, const std::string& state) {
    V d = dict();
    d.set("agree", boolean(agree));
    V l = list();
    for (const auto& s : diffs) l.items.push_back(str(s));
    d.set("differences", l);
    d.set("state", str(state));
    return d;
}

// Writes or compares comparison.json; returns false (after printing) when the stored record is stale.
enum class Stored { Ok, Stale, Missing };
Stored storeComparison(const fs::path& runDir, const std::string& text, bool write, bool requireExisting) {
    const fs::path rec = runDir / "comparison.json";
    if (write) {
        // Python's Path.write_text without newline=: text mode, so LF becomes the platform line end (CRLF on Windows);
        // a text-mode stream does the same.
        std::ofstream out(rec, std::ios::trunc);
        out << text;
        return Stored::Ok;
    }
    if (isFile(rec)) {
        if (universalNewlines(readText(rec).value_or(std::string())) != text) {
            std::cout << "comparison.json differs from the recomputed comparison\n";
            return Stored::Stale;
        }
        return Stored::Ok;
    }
    if (requireExisting) {
        std::cout << "comparison.json missing\n";
        return Stored::Missing;
    }
    return Stored::Ok;
}

// ---------------------------------------------------------------- REAPER

const std::vector<std::pair<std::string, std::string>> kKnownFindings = {
    {"track_names",
     "single-track files (stems, per-track bundle files): REAPER names the track after the first track-name event in the "
     "file, which is the song title on the conductor track"},
    {"last_note_end",
     "same-key overlapping notes on one channel: REAPER shortens the earlier note, so the last note-off moves; counts and "
     "starts still agree"},
    {"last_note_end_sec", "follows last_note_end"},
};
bool isKnownFinding(const std::string& k) {
    return std::any_of(kKnownFindings.begin(), kKnownFindings.end(), [&](auto& kv) { return kv.first == k; });
}

struct ReaperTrack {
    std::int64_t fileTrack = 0;
    std::string name;
    std::int64_t notes = 0;
    V pitchMin, pitchMax, firstQn, lastQn, firstSec, lastSec;
    V noteChannels = list();
    std::vector<V> programs;                         // (qn, ch, program)
    std::vector<std::tuple<int, std::int64_t, int, int>> ccLanes;  // (cc, count, first, last), sorted by cc
    std::int64_t bend = 0, pressure = 0, poly = 0;
    double eotQn = 0.0;
    std::int64_t overlaps = 0;
};
struct ReaperExpected {
    int ppq = 0;
    std::int64_t fileTracks = 0;
    std::vector<ReaperTrack> tracks;
    std::vector<std::pair<double, double>> tempos;  // (qn, bpm)
    std::vector<std::tuple<double, int, int>> meters;
    std::vector<std::pair<double, std::string>> markers;
};

std::int64_t sameKeyOverlaps(const std::vector<oracle::Event>& ev) {
    std::map<std::pair<int, int>, std::int64_t> active;
    std::int64_t n = 0;
    for (const auto& e : ev) {
        if (e.kind == EvKind::NoteOn) {
            auto& a = active[{e.ch, e.key}];
            n += a ? 1 : 0;
            ++a;
        } else if (e.kind == EvKind::NoteOff) {
            auto it = active.find({e.ch, e.key});
            if (it != active.end() && it->second) --it->second;
        }
    }
    return n;
}

ReaperExpected reaperExpected(const std::string& bytes) {
    const auto data = oracle::parseSmf(bytes);
    ReaperExpected x;
    x.ppq = data.division;
    const double ppq = data.division;
    x.fileTracks = static_cast<std::int64_t>(data.tracks.size());
    static const std::vector<oracle::Event> emptyTrack;
    const auto& conductor = data.tracks.empty() ? emptyTrack : data.tracks[0];
    const auto tempos = oracle::tempoList(conductor);
    const auto meters = oracle::meterList(conductor);
    for (std::size_t idx = 0; idx < data.tracks.size(); ++idx) {
        const auto& ev = data.tracks[idx];
        const bool hasChannel = std::any_of(ev.begin(), ev.end(), [](const oracle::Event& e) { return e.isChannel(); });
        if (!hasChannel) continue;
        ReaperTrack t;
        t.fileTrack = static_cast<std::int64_t>(idx);
        t.name = trackName(ev);
        std::int64_t eot = 0;
        for (const auto& e : ev) eot = std::max(eot, e.tick);
        const auto spans = oracle::noteSpans(ev);
        t.notes = static_cast<std::int64_t>(spans.size());
        if (!spans.empty()) {
            std::int64_t pmin = 1000, pmax = -1, first = std::get<0>(spans[0]), last = std::get<1>(spans[0]);
            for (const auto& s : spans) {
                pmin = std::min<std::int64_t>(pmin, std::get<2>(s));
                pmax = std::max<std::int64_t>(pmax, std::get<2>(s));
                first = std::min(first, std::get<0>(s));
                last = std::max(last, std::get<1>(s));
            }
            t.pitchMin = integer(pmin);
            t.pitchMax = integer(pmax);
            t.firstQn = real(static_cast<double>(first) / ppq);
            t.lastQn = real(static_cast<double>(last) / ppq);
            t.firstSec = real(oracle::secondsAt(first, tempos, data.division));
            t.lastSec = real(oracle::secondsAt(last, tempos, data.division));
        }
        std::set<int> chans;
        std::map<int, std::tuple<std::int64_t, int, int>> lanes;
        for (const auto& e : ev) {
            if (e.kind == EvKind::NoteOn) chans.insert(e.ch);
            if (e.kind == EvKind::Program) t.programs.push_back(tuple({real(static_cast<double>(e.tick) / ppq), integer(e.ch), integer(e.value)}));
            if (e.kind == EvKind::Cc) {
                auto it = lanes.find(e.num);
                if (it == lanes.end()) it = lanes.emplace(e.num, std::make_tuple(std::int64_t(0), e.value, e.value)).first;
                std::get<0>(it->second) += 1;
                std::get<2>(it->second) = e.value;
            }
            if (e.kind == EvKind::Bend) ++t.bend;
            if (e.kind == EvKind::Pressure) ++t.pressure;
            if (e.kind == EvKind::Poly) ++t.poly;
        }
        for (int ch : chans) t.noteChannels.items.push_back(integer(ch));
        for (const auto& [cc, v] : lanes) t.ccLanes.emplace_back(cc, std::get<0>(v), std::get<1>(v), std::get<2>(v));
        t.eotQn = static_cast<double>(eot) / ppq;
        t.overlaps = sameKeyOverlaps(ev);
        x.tracks.push_back(std::move(t));
    }
    for (const auto& e : conductor)
        if (e.kind == EvKind::Meta && e.type == 0x06) x.markers.emplace_back(static_cast<double>(e.tick) / ppq, latin1ToUtf8(e.data));
    for (const auto& [t, us] : tempos) x.tempos.emplace_back(static_cast<double>(t) / ppq, 60e6 / static_cast<double>(us));
    for (const auto& [t, n, d] : meters) x.meters.emplace_back(static_cast<double>(t) / ppq, n, d);
    return x;
}

double tempoAt(double qn, const std::vector<std::pair<double, double>>& tempos) {
    double bpm = 120.0;
    for (const auto& [q, b] : tempos)
        if (q <= qn + kQnTol) bpm = b;
    return bpm;
}

std::string reprList(const std::vector<V>& v) { return repr(list(v)); }

Checks reaperCompare(const ReaperExpected& exp, const V& rep) {
    Checks checks;
    for (const char* k : {"track_count", "track_names", "note_counts", "pitch_range", "first_note", "last_note_end",
                          "note_channels", "first_note_sec", "last_note_end_sec", "programs", "controllers", "item_end",
                          "same_key_overlaps"})
        checks[k];
    std::vector<const V*> midiTracks;
    std::vector<V> emptyTracks;
    for (const V& t : rep.get("tracks").items) {
        const auto& items = t.get("items").items;
        if (std::any_of(items.begin(), items.end(), [](const V& i) { return truthy(i.get("is_midi")); })) midiTracks.push_back(&t);
        if (!truthy(t.get("items"))) emptyTracks.push_back(t.get("name"));
    }
    if (midiTracks.size() != exp.tracks.size())
        checks["track_count"].push_back("REAPER has " + std::to_string(midiTracks.size()) + " MIDI tracks, file has " +
                                        std::to_string(exp.tracks.size()) + " tracks with channel events");
    if (!emptyTracks.empty()) checks["track_count"].push_back("empty REAPER tracks: " + reprList(emptyTracks));
    std::vector<V> namesR, namesE;
    for (const V* t : midiTracks) namesR.push_back(t->get("name"));
    for (const auto& t : exp.tracks) namesE.push_back(str(t.name));
    if (!eq(list(namesR), list(namesE)))
        checks["track_names"].push_back("track names REAPER " + reprList(namesR) + " vs file " + reprList(namesE));
    for (std::size_t n = 0; n < std::min(exp.tracks.size(), midiTracks.size()); ++n) {
        const ReaperTrack& e = exp.tracks[n];
        const V& r = *midiTracks[n];
        std::vector<const V*> items;
        for (const V& i : r.get("items").items)
            if (truthy(i.get("is_midi"))) items.push_back(&i);
        const std::string tag = !e.name.empty() ? e.name : "track " + std::to_string(e.fileTrack);
        if (e.overlaps)
            checks["same_key_overlaps"].push_back(tag + ": " + std::to_string(e.overlaps) + " same-key overlapping note pairs in the file");
        if (items.size() != 1) checks["track_count"].push_back(tag + ": " + std::to_string(items.size()) + " MIDI items (expected 1)");
        V notes = integer(0), pitchMin, pitchMax, firstQn, lastQn, firstSec, lastSec;
        std::vector<V> chans, programs;
        std::vector<std::pair<V, V>> cc;  // insertion-ordered dict keyed by the report's cc value
        std::vector<std::pair<std::string, V>> other;
        for (const V* it : items) {
            const V& mi = it->get("midi");
            notes = add(notes, mi.get("notes"));
            for (auto [key, slot] : {std::pair<const char*, V*>{"pitch_min", &pitchMin}, {"first_note_qn", &firstQn}, {"first_note_sec", &firstSec}}) {
                const V& v = mi.get(key);
                if (!v.isNone()) *slot = slot->isNone() ? v : minPy(*slot, v);
            }
            for (auto [key, slot] : {std::pair<const char*, V*>{"pitch_max", &pitchMax}, {"last_note_end_qn", &lastQn}, {"last_note_end_sec", &lastSec}}) {
                const V& v = mi.get(key);
                if (!v.isNone()) *slot = slot->isNone() ? v : maxPy(*slot, v);
            }
            for (const V& ch : mi.get("note_channels").items)
                if (std::none_of(chans.begin(), chans.end(), [&](const V& x) { return eq(x, ch); })) chans.push_back(ch);
            for (const V& p : mi.get("program_changes").items)
                programs.push_back(tuple({p.get("qn"), p.get("channel"), p.get("program")}));
            for (const V& lane : mi.get("cc_lanes").items) {
                auto f = std::find_if(cc.begin(), cc.end(), [&](auto& kv) { return eq(kv.first, lane.get("cc")); });
                if (f == cc.end()) cc.emplace_back(lane.get("cc"), lane);
                else f->second = lane;
            }
            for (const auto& [k, v] : mi.get("other_channel_events").dict) {
                auto f = std::find_if(other.begin(), other.end(), [&](auto& kv) { return kv.first == k; });
                if (f == other.end()) other.emplace_back(k, add(integer(0), v.get("count")));
                else f->second = add(f->second, v.get("count"));
            }
        }
        if (!eq(notes, integer(e.notes)))
            checks["note_counts"].push_back(tag + ": notes REAPER " + toStr(notes) + " vs file " + std::to_string(e.notes));
        if (!eq(tuple({pitchMin, pitchMax}), tuple({e.pitchMin, e.pitchMax})))
            checks["pitch_range"].push_back(tag + ": pitch range REAPER " + toStr(pitchMin) + ".." + toStr(pitchMax) + " vs file " +
                                            toStr(e.pitchMin) + ".." + toStr(e.pitchMax));
        if (!close(firstQn, e.firstQn, kQnTol))
            checks["first_note"].push_back(tag + ": first_note_qn REAPER " + toStr(firstQn) + " vs file " + toStr(e.firstQn));
        if (!close(lastQn, e.lastQn, kQnTol))
            checks["last_note_end"].push_back(tag + ": last_note_end_qn REAPER " + toStr(lastQn) + " vs file " + toStr(e.lastQn));
        sortPy(chans);
        if (!eq(list(chans), e.noteChannels))
            checks["note_channels"].push_back(tag + ": note channels REAPER " + reprList(chans) + " vs file " + repr(e.noteChannels));
        if (!close(firstSec, e.firstSec, kSecTol))
            checks["first_note_sec"].push_back(tag + ": first_note_sec REAPER " + toStr(firstSec) + " vs file " + toStr(e.firstSec));
        if (!close(lastSec, e.lastSec, kSecTol))
            checks["last_note_end_sec"].push_back(tag + ": last_note_end_sec REAPER " + toStr(lastSec) + " vs file " + toStr(e.lastSec));
        std::vector<V> pr = programs, pe = e.programs;
        sortPy(pr);
        sortPy(pe);
        bool progDiff = pr.size() != pe.size();
        for (std::size_t k = 0; !progDiff && k < pr.size(); ++k) {
            const auto& a = pr[k].items;
            const auto& b = pe[k].items;
            progDiff = std::fabs(a[0].num() - b[0].num()) > kQnTol || !eq(tuple({a[1], a[2]}), tuple({b[1], b[2]}));
        }
        if (progDiff) checks["programs"].push_back(tag + ": programs REAPER " + reprList(pr) + " vs file " + reprList(pe));
        std::vector<V> ccR, ccE;
        for (const auto& kv : cc) ccR.push_back(kv.first);
        sortPy(ccR);
        for (const auto& l : e.ccLanes) ccE.push_back(integer(std::get<0>(l)));
        if (!eq(list(ccR), list(ccE)))
            checks["controllers"].push_back(tag + ": CC numbers REAPER " + reprList(ccR) + " vs file " + reprList(ccE));
        for (const V& num : ccR) {
            auto le = std::find_if(e.ccLanes.begin(), e.ccLanes.end(), [&](auto& l) { return eq(integer(std::get<0>(l)), num); });
            if (le == e.ccLanes.end()) continue;
            const V& a = std::find_if(cc.begin(), cc.end(), [&](auto& kv) { return eq(kv.first, num); })->second;
            const V b = tuple({integer(std::get<1>(*le)), integer(std::get<2>(*le)), integer(std::get<3>(*le))});
            if (!eq(tuple({a.get("count"), a.get("first_value"), a.get("last_value")}), b))
                checks["controllers"].push_back(tag + ": CC" + toStr(num) + " REAPER count/first/last " + toStr(a.get("count")) + "/" +
                                                toStr(a.get("first_value")) + "/" + toStr(a.get("last_value")) + " vs file " +
                                                toStr(b.items[0]) + "/" + toStr(b.items[1]) + "/" + toStr(b.items[2]));
        }
        for (auto [k, want] : {std::pair<const char*, std::int64_t>{"pitch_bend", e.bend}, {"channel_pressure", e.pressure}, {"poly_aftertouch", e.poly}}) {
            V got = integer(0);
            for (const auto& kv : other)
                if (kv.first == k) got = kv.second;
            if (!eq(got, integer(want)))
                checks["controllers"].push_back(tag + ": " + k + " REAPER " + toStr(got) + " vs file " + std::to_string(want));
        }
        V itemEnd;
        for (const V* it : items) itemEnd = itemEnd.isNone() ? it->get("end_qn") : maxPy(itemEnd, it->get("end_qn"));
        if (!close(itemEnd, real(e.eotQn), kQnTol))
            checks["item_end"].push_back(tag + ": item ends at " + toStr(itemEnd) + " QN, End Of Track at " + floatRepr(e.eotQn) + " QN");
    }
    std::vector<std::string> tm;
    const auto& markers = rep.get("tempo_timesig_markers").items;
    for (const auto& [qn, bpm] : exp.tempos) {
        const bool hit = std::any_of(markers.begin(), markers.end(), [&](const V& mk) { return std::fabs(mk.get("qn").num() - qn) <= kQnTol; });
        if (!hit && !(qn == 0 && std::fabs(bpm - 120.0) <= kBpmTol))
            tm.push_back("tempo " + fixed(bpm, 6) + " BPM at " + floatRepr(qn) + " QN missing from REAPER");
    }
    for (const V& mk : markers) {
        const double want = tempoAt(mk.get("qn").num(), exp.tempos);
        if (std::fabs(mk.get("bpm").num() - want) > kBpmTol)
            tm.push_back("REAPER marker at " + toStr(mk.get("qn")) + " QN has " + toStr(mk.get("bpm")) + " BPM, file has " + fixed(want, 6));
    }
    for (const auto& [qn, num, den] : exp.meters) {
        const V* hit = nullptr;
        for (const V& mk : markers)
            if (std::fabs(mk.get("qn").num() - qn) <= kQnTol && mk.get("timesig_num").num() > 0) {
                hit = &mk;
                break;
            }
        if (hit) {
            if (!eq(tuple({hit->get("timesig_num"), hit->get("timesig_den")}), tuple({integer(num), integer(den)})))
                tm.push_back("meter at " + floatRepr(qn) + " QN REAPER " + toStr(hit->get("timesig_num")) + "/" +
                             toStr(hit->get("timesig_den")) + " vs file " + std::to_string(num) + "/" + std::to_string(den));
        } else if (!(qn == 0 && num == 4 && den == 4)) {
            tm.push_back("meter " + std::to_string(num) + "/" + std::to_string(den) + " at " + floatRepr(qn) + " QN missing from REAPER");
        }
    }
    for (const V& mk : markers) {
        if (!(mk.get("timesig_num").num() > 0)) continue;
        const bool inFile = std::any_of(exp.meters.begin(), exp.meters.end(),
                                        [&](auto& m) { return std::fabs(mk.get("qn").num() - std::get<0>(m)) <= kQnTol; });
        if (!inFile)
            tm.push_back("REAPER time signature " + toStr(mk.get("timesig_num")) + "/" + toStr(mk.get("timesig_den")) + " at " +
                         toStr(mk.get("qn")) + " QN not in the file");
    }
    checks["tempo"] = tm;
    std::vector<V> pm, em;
    for (const V& m : rep.get("project_markers").items)
        if (!truthy(m.get("region"))) pm.push_back(tuple({m.get("qn"), m.get("name")}));
    for (const auto& [q, nm] : exp.markers) em.push_back(tuple({real(q), str(nm)}));
    sortPy(pm);
    sortPy(em);
    bool mkDiff = pm.size() != em.size();
    for (std::size_t k = 0; !mkDiff && k < pm.size(); ++k)
        mkDiff = std::fabs(pm[k].items[0].num() - em[k].items[0].num()) > kQnTol || !eq(pm[k].items[1], em[k].items[1]);
    checks["markers"] = mkDiff ? std::vector<std::string>{"markers REAPER " + reprList(pm) + " vs file " + reprList(em)}
                               : std::vector<std::string>{};
    return checks;
}

// ---------------------------------------------------------------- REAPER report schema 2: exact checks (MG-1088)
//
// A schema 2 report lists every note (midi.note_list) and every control event (midi.event_list) of each MIDI take.
// notes_exact and controls_exact compare them, as sorted multisets in whole file ticks, with the notes and events the
// independent SMF reader finds in the matching file track. Host positions are project quarter notes rounded to 6
// decimals; a host position counts as tick t only when |qn - t/division| <= 1e-6 (twice the rounding), else it is
// "off grid" and matches nothing. Take PPQ values in the report are informational.

constexpr double kExactQnTol = 1e-6;
constexpr std::int64_t kMaxExactDivision = 500000;  // half a tick must stay above kExactQnTol
constexpr std::size_t kMaxExactLines = 20;          // per track and check

const std::vector<std::string> kEventKinds = {"cc", "program", "pitch_bend", "channel_pressure", "poly_aftertouch"};

struct ExactNote {
    std::tuple<int, int, int, std::int64_t, std::int64_t, bool, bool> key;  // ch, pitch, vel, start, end, muted, off grid
    std::string text;
    bool operator<(const ExactNote& o) const { return key < o.key; }
    bool operator==(const ExactNote& o) const { return key == o.key; }
};
struct ExactEvent {
    std::tuple<int, int, int, int, std::int64_t, bool> key;  // kind, ch, number (-1 none), value, tick, off grid
    std::string text;
    bool operator<(const ExactEvent& o) const { return key < o.key; }
    bool operator==(const ExactEvent& o) const { return key == o.key; }
};

std::int64_t hostTick(double qn, int ppq, bool& offGrid) {
    const auto t = static_cast<std::int64_t>(std::llround(qn * ppq));
    if (std::fabs(qn - static_cast<double>(t) / ppq) > kExactQnTol) offGrid = true;
    return t;
}

std::string qnTick(std::int64_t tick, int ppq) {
    return floatRepr(static_cast<double>(tick) / ppq) + " (tick " + std::to_string(tick) + ")";
}

std::string eventText(const std::string& kind, int ch, int number, int value) {
    return kind + " ch " + std::to_string(ch) + (number >= 0 ? " num " + std::to_string(number) : "") + " value " +
           std::to_string(value);
}

// File side: notes paired first in first out per (channel, key), the reader's own rule, with the channel kept.
std::vector<ExactNote> fileNotes(const std::vector<oracle::Event>& ev, int ppq) {
    std::map<std::pair<int, int>, std::deque<std::pair<std::int64_t, int>>> open;
    std::vector<ExactNote> out;
    for (const auto& e : ev) {
        if (e.kind == EvKind::NoteOn) {
            open[{e.ch, e.key}].emplace_back(e.tick, e.vel);
        } else if (e.kind == EvKind::NoteOff) {
            auto it = open.find({e.ch, e.key});
            if (it == open.end() || it->second.empty()) continue;
            const auto [start, vel] = it->second.front();
            it->second.pop_front();
            out.push_back({{e.ch, e.key, vel, start, e.tick, false, false},
                           "ch " + std::to_string(e.ch) + " pitch " + std::to_string(e.key) + " vel " + std::to_string(vel) +
                               " start " + qnTick(start, ppq) + " end " + qnTick(e.tick, ppq)});
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<ExactEvent> fileEvents(const std::vector<oracle::Event>& ev, int ppq) {
    std::vector<ExactEvent> out;
    for (const auto& e : ev) {
        int kind = -1, number = -1;
        switch (e.kind) {
            case EvKind::Cc: kind = 0; number = e.num; break;
            case EvKind::Program: kind = 1; break;
            case EvKind::Bend: kind = 2; break;
            case EvKind::Pressure: kind = 3; break;
            case EvKind::Poly: kind = 4; number = e.key; break;
            default: continue;
        }
        out.push_back({{kind, e.ch, number, e.value, e.tick, false},
                       eventText(kEventKinds[static_cast<std::size_t>(kind)], e.ch, number, e.value) + " at " + qnTick(e.tick, ppq)});
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Sorted multiset difference: file items missing in the host, then host items not in the file, capped per track.
template <class T>
void exactDiff(const std::string& tag, const char* what, const std::vector<T>& file, std::vector<T> host,
               std::vector<std::string>& lines) {
    std::sort(host.begin(), host.end());
    std::vector<std::string> missing, extra;
    std::size_t i = 0, j = 0;
    while (i < file.size() || j < host.size()) {
        if (i < file.size() && j < host.size() && file[i] == host[j]) {
            ++i;
            ++j;
        } else if (j >= host.size() || (i < file.size() && file[i] < host[j])) {
            missing.push_back(tag + ": file " + what + " missing in host: " + file[i++].text);
        } else {
            extra.push_back(tag + ": host " + what + " not in file: " + host[j++].text);
        }
    }
    missing.insert(missing.end(), extra.begin(), extra.end());
    for (std::size_t k = 0; k < missing.size() && k < kMaxExactLines; ++k) lines.push_back(missing[k]);
    if (missing.size() > kMaxExactLines)
        lines.push_back(tag + ": ... and " + std::to_string(missing.size() - kMaxExactLines) + " more");
}

// notes_exact and controls_exact for one schema 2 report (tracks matched as in reaperCompare).
Checks reaperExact(const std::string& bytes, const ReaperExpected& exp, const V& rep) {
    std::vector<std::string> noteLines, eventLines;
    const auto data = oracle::parseSmf(bytes);
    const int ppq = data.division;
    std::vector<const V*> midiTracks;
    for (const V& t : rep.get("tracks").items) {
        const auto& items = t.get("items").items;
        if (std::any_of(items.begin(), items.end(), [](const V& i) { return truthy(i.get("is_midi")); })) midiTracks.push_back(&t);
    }
    for (std::size_t n = 0; n < std::min(exp.tracks.size(), midiTracks.size()); ++n) {
        const ReaperTrack& e = exp.tracks[n];
        const std::string tag = !e.name.empty() ? e.name : "track " + std::to_string(e.fileTrack);
        const auto& ev = data.tracks[static_cast<std::size_t>(e.fileTrack)];
        std::vector<ExactNote> hostNotes;
        std::vector<ExactEvent> hostEvents;
        bool noNotes = false, noEvents = false;
        for (const V& it : midiTracks[n]->get("items").items) {
            if (!truthy(it.get("is_midi"))) continue;
            const V& mi = it.get("midi");
            if (mi.get("note_list").k != V::K::List) noNotes = true;
            if (mi.get("event_list").k != V::K::List) noEvents = true;
            for (const V& x : mi.get("note_list").items) {
                bool off = false;
                const double sq = x.get("start_qn").num(), eq = x.get("end_qn").num();
                const auto st = hostTick(sq, ppq, off), et = hostTick(eq, ppq, off);
                const int ch = static_cast<int>(toInt(x.get("channel"), -1)), p = static_cast<int>(toInt(x.get("pitch"), -1)),
                          v = static_cast<int>(toInt(x.get("velocity"), -1));
                const bool muted = truthy(x.get("muted"));
                hostNotes.push_back({{ch, p, v, st, et, muted, off},
                                     "ch " + std::to_string(ch) + " pitch " + std::to_string(p) + " vel " + std::to_string(v) +
                                         " start " + floatRepr(sq) + " end " + floatRepr(eq) + (muted ? " muted" : "") +
                                         (off ? " off grid" : "")});
            }
            for (const V& x : mi.get("event_list").items) {
                bool off = false;
                const double q = x.get("qn").num();
                const auto t = hostTick(q, ppq, off);
                const std::string kind = toStr(x.get("kind"));
                const auto k = std::find(kEventKinds.begin(), kEventKinds.end(), kind);
                const int ki = k == kEventKinds.end() ? 99 : static_cast<int>(k - kEventKinds.begin());
                const int ch = static_cast<int>(toInt(x.get("channel"), -1));
                const int num = x.has("number") ? static_cast<int>(toInt(x.get("number"), -1)) : -1;
                const int val = static_cast<int>(toInt(x.get("value"), 0));
                hostEvents.push_back({{ki, ch, num, val, t, off},
                                      eventText(kind, ch, num, val) + " at " + floatRepr(q) + (off ? " off grid" : "")});
            }
        }
        if (noNotes) noteLines.push_back(tag + ": schema 2 report has no note list");
        else exactDiff(tag, "note", fileNotes(ev, ppq), hostNotes, noteLines);
        if (noEvents) eventLines.push_back(tag + ": schema 2 report has no event list");
        else exactDiff(tag, "event", fileEvents(ev, ppq), hostEvents, eventLines);
    }
    Checks checks;
    checks["notes_exact"] = noteLines;
    checks["controls_exact"] = eventLines;
    return checks;
}

std::int64_t manifestVersion(const V& manifest) {
    return manifest.has("smf_export_version") ? toInt(manifest.get("smf_export_version"), 1) : 1;
}

// MG-1091 (FR-001): the small tracked run summary mg.daw.summary/1 (no paths; inputs by file name and sha256).
struct SummaryAsk {
    fs::path out;
    std::string date, edit = "not-run";
};

// MG-1156 load guard (lead, 2026-12-16: a run whose reports were all empty passed the sandbox check). The expected
// tracks, notes and tempo map come from the fixture file through the independent SMF reader, never from the report: the
// report must hold every MIDI track and note of the file and its first tempo, and must not say load_timeout. A fixture
// with no notes is itself a finding, so no check passes on empty data. Returns the findings (empty = loaded).
std::vector<std::string> loadGuard(const std::string& midBytes, const V& rep) {
    std::vector<std::string> out;
    ReaperExpected exp;
    try {
        exp = reaperExpected(midBytes);
    } catch (const std::exception& ex) {
        return {std::string("fixture unreadable: ") + ex.what()};
    }
    std::int64_t fileNotes = 0;
    for (const auto& t : exp.tracks) fileNotes += t.notes;
    if (fileNotes == 0) out.push_back("the fixture has no notes, so nothing can be checked");
    if (truthy(rep.get("load_timeout"))) out.push_back("load_timeout: REAPER never finished loading the file");
    std::int64_t midiTracks = 0, notes = 0;
    for (const V& t : rep.get("tracks").items) {
        bool midi = false;
        for (const V& i : t.get("items").items)
            if (truthy(i.get("is_midi"))) {
                midi = true;
                notes += toInt(i.get("midi").get("notes"), 0);
            }
        if (midi) ++midiTracks;
    }
    if (midiTracks == 0) out.push_back("the report holds no MIDI track (empty import)");
    if (midiTracks != static_cast<std::int64_t>(exp.tracks.size()))
        out.push_back("MIDI tracks: report " + std::to_string(midiTracks) + ", fixture " + std::to_string(exp.tracks.size()));
    if (notes != fileNotes) out.push_back("notes: report " + std::to_string(notes) + ", fixture " + std::to_string(fileNotes));
    const auto& markers = rep.get("tempo_timesig_markers").items;
    if (!exp.tempos.empty()) {
        if (markers.empty())
            out.push_back("tempo map: the report has no tempo marker, the fixture " + std::to_string(exp.tempos.size()) + " tempo event(s)");
        else if (std::fabs(markers[0].get("bpm").num() - exp.tempos[0].second) > kBpmTol)
            out.push_back("tempo map: first tempo " + toStr(markers[0].get("bpm")) + " BPM in the report, " + fixed(exp.tempos[0].second, 6) +
                          " in the fixture");
    }
    return out;
}

int reaperRun(const fs::path& runDir, bool write, const SummaryAsk* ask = nullptr) {
    const auto manifest = loadJson(runDir / "inputs" / "manifest.json");
    if (!manifest) {
        std::cout << nameOf(runDir) << ": cannot read inputs/manifest.json\n";
        return 1;
    }
    const std::int64_t version = manifestVersion(*manifest);
    V result = dict(), files = dict();
    int bad = 0, known = 0;
    std::string hostVersion;
    V inputs = list();
    std::vector<std::pair<std::string, V>> entries = manifest->get("files").dict;
    std::sort(entries.begin(), entries.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (const auto& [name, sha] : entries) {
        const fs::path mid = runDir / "inputs" / pathFromUtf8(name);
        const auto bytes = readText(mid);
        if (!bytes || mg::sha256Hex(std::string(*bytes)) != toStr(sha)) {
            std::cout << name << ": input sha256 differs from manifest\n";
            ++bad;
            continue;
        }
        const fs::path rp = runDir / "reports" / pathFromUtf8(stemOf(name) + ".json");
        if (!isFile(rp)) {
            std::cout << name << ": no REAPER report\n";
            ++bad;
            continue;
        }
        const auto rep = loadJson(rp);
        if (!rep) {
            std::cout << name << ": cannot read REAPER report\n";
            ++bad;
            continue;
        }
        if (hostVersion.empty() && rep->has("reaper_version")) hostVersion = toStr(rep->get("reaper_version"));
        {
            V in = dict();
            in.set("name", str(name));
            in.set("sha256", str(toStr(sha)));
            inputs.items.push_back(in);
        }
        // MG-1088: schema_version absent or 1 keeps the original checks and record bytes; 2 adds the exact checks.
        const std::int64_t schema = rep->has("schema_version") ? toInt(rep->get("schema_version"), -1) : 1;
        if (schema != 1 && schema != 2) {
            std::cout << name << ": unsupported report schema " << toStr(rep->get("schema_version")) << "\n";
            ++bad;
            continue;
        }
        ReaperExpected exp;
        try {
            exp = reaperExpected(*bytes);
        } catch (const std::exception& ex) {
            std::cout << name << ": " << ex.what() << "\n";
            ++bad;
            continue;
        }
        if (schema == 2 && exp.ppq > kMaxExactDivision) {
            std::cout << name << ": division " << exp.ppq << " too fine for the 1e-6 QN tolerance\n";
            ++bad;
            continue;
        }
        for (const auto& g : loadGuard(*bytes, *rep)) {
            std::cout << name << ": load DIFFER - " << g << "\n";
            ++bad;
        }
        Checks cmp = reaperCompare(exp, *rep);
        if (schema == 2) {
            Checks exact = reaperExact(*bytes, exp, *rep);
            cmp.items.insert(cmp.items.end(), exact.items.begin(), exact.items.end());
        }
        bool overlaps = false;
        for (const auto& kv : cmp.items)
            if (kv.first == "same_key_overlaps") overlaps = !kv.second.empty();
        V checks = dict();
        for (const auto& [k, diffs] : cmp.items) {
            const bool agree = diffs.empty();
            std::string state;
            if (agree) state = "agree";
            else if (k == "item_end" || k == "same_key_overlaps") state = "info";
            else if (version == 1 && isKnownFinding(k) && (k == "track_names" || overlaps)) {
                state = "finding";
                ++known;
            } else {
                state = "DIFFER";
                ++bad;
            }
            checks.set(k, checkDict(agree, diffs, state));
            std::cout << name << ": " << k << " " << state << (agree ? "" : " - " + join(diffs, "; ")) << "\n";
        }
        std::int64_t notes = 0;
        for (const auto& t : exp.tracks) notes += t.notes;
        V summary = dict();
        summary.set("reaper_tracks", rep->get("track_count"));
        summary.set("file_tracks", integer(exp.fileTracks));
        summary.set("notes", integer(notes));
        summary.set("checks", checks);
        if (schema == 2) summary.set("report_schema", integer(2));
        files.set(name, summary);
    }
    result.set("files", files);
    result.set("smf_export_version", integer(version));
    V kf = dict();
    for (const auto& [k, v] : kKnownFindings) kf.set(k, str(v));
    result.set("known_findings", kf);
    if (storeComparison(runDir, dumps(result) + "\n", write, false) != Stored::Ok) return 1;
    std::cout << "reaper reports: files=" << files.dict.size() << " smf_export_version=" << version
              << " unexplained_disagreements=" << bad << " recorded_findings=" << known << "\n";
    if (ask) {
        V sum = dict();
        sum.set("schema", str("mg.daw.summary/1"));
        sum.set("host", str("REAPER"));
        sum.set("host_version", str(hostVersion.empty() ? "unknown" : hostVersion));
        sum.set("method", str("scripted"));
        sum.set("export_version", integer(version));
        sum.set("date", str(ask->date));
        sum.set("inputs", inputs);
        sum.set("findings", integer(bad));
        sum.set("edit_roundtrip", str(ask->edit));
        sum.set("unreadable", list());
        sum.set("raw_bundle_sha256", str(mg::sha256Hex(dumps(result) + "\n")));
        std::ofstream o(ask->out, std::ios::binary);
        o << dumps(sum) << "\n";
        if (!o) {
            std::cout << "cannot write the summary\n";
            return kExitError;
        }
        std::cout << "summary written: " << utf8(ask->out.filename()) << "\n";
    }
    return bad == 0 ? 0 : 1;
}

// MG-1142: "not run" (no local evidence, or no Live run with reports); mg_add_repo_check registers SKIP_RETURN_CODE 77
// and cmake/RepoCheckDriver.cmake passes it through, so CTest shows Not Run, never Passed.
constexpr int kExitNotRun = 77;

int reaperMain(const Context& ctx) {
    if (ctx.args.empty()) {
        std::cout << "usage: mg_repo_check daw-reaper-reports RUN_ROOT|RUN_DIR [--write] [--summary FILE --date YYYY-MM-DD "
                     "[--edit agree|differ|not-run]]\n";
        return kExitError;
    }
    const fs::path root = resolveArg(ctx, ctx.args[0]);
    const bool write = std::find(ctx.args.begin() + 1, ctx.args.end(), "--write") != ctx.args.end();
    // MG-1091: --summary writes mg.daw.summary/1 for one run directory (tracked under tests/daw/evidence/).
    SummaryAsk ask;
    for (std::size_t i = 1; i + 1 < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--summary") ask.out = resolveArg(ctx, ctx.args[i + 1]);
        if (ctx.args[i] == "--date") ask.date = ctx.args[i + 1];
        if (ctx.args[i] == "--edit") ask.edit = ctx.args[i + 1];
    }
    if (!ask.out.empty()) {
        const bool dateOk = ask.date.size() == 10 && ask.date[4] == '-' && ask.date[7] == '-';
        if (!dateOk || (ask.edit != "agree" && ask.edit != "differ" && ask.edit != "not-run") || !isFile(root / "inputs" / "manifest.json")) {
            std::cout << "--summary needs one run directory, --date YYYY-MM-DD and --edit agree|differ|not-run\n";
            return kExitError;
        }
        return reaperRun(root, write, &ask);
    }
    if (isFile(root / "inputs" / "manifest.json")) return reaperRun(root, write);
    std::error_code ec;
    if (!fs::exists(root, ec)) {
        // Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); absent runs are not a failure. MG-1142: nor a
        // pass: NOT RUN and exit 77, a CTest skip through SKIP_RETURN_CODE 77.
        std::cout << "daw_reaper_reports: NOT RUN (local evidence not available: " << ctx.args[0] << "; not in git)\n";
        return kExitNotRun;
    }
    const auto runs = runDirs(root, "reaper-", "inputs/manifest.json");
    if (runs.empty()) {
        std::cout << "no REAPER run directories under " << ctx.args[0] << "\n";
        return 1;
    }
    int rc = 0;
    for (const auto& r : runs) {
        std::cout << "== " << nameOf(r) << "\n";
        rc |= reaperRun(r, false);
    }
    const auto latest = loadJson(runs.back() / "inputs" / "manifest.json");
    const std::int64_t lv = latest ? manifestVersion(*latest) : 1;
    if (lv < 2) {
        std::cout << "newest run " << nameOf(runs.back()) << " imports SMF export version " << lv << "; version 2 required\n";
        rc = 1;
    }
    std::cout << (rc == 0 ? "daw_reaper_reports: OK" : "daw_reaper_reports: FAILED") << "\n";
    return rc;
}

// ---------------------------------------------------------------- Ableton

struct LiveTrack {
    std::int64_t fileTrack = 0;
    std::string name;
    std::vector<V> notes;  // [pitch, start_qn, dur_qn, velocity], sorted
};
struct LiveExpected {
    std::vector<LiveTrack> tracks;
    double tempo0 = 120.0;
    std::int64_t tempoChanges = 0, meterChanges = 0;
    V meter0;
};

LiveExpected liveExpected(const std::string& bytes) {
    const auto data = oracle::parseSmf(bytes);
    const double ppq = data.division;
    LiveExpected x;
    static const std::vector<oracle::Event> emptyTrack;
    const auto& conductor = data.tracks.empty() ? emptyTrack : data.tracks[0];
    for (std::size_t idx = 0; idx < data.tracks.size(); ++idx) {
        const auto spans = oracle::noteSpans(data.tracks[idx]);
        if (spans.empty()) continue;
        LiveTrack t;
        t.fileTrack = static_cast<std::int64_t>(idx);
        t.name = trackName(data.tracks[idx]);
        for (const auto& [on, off, key, vel] : spans)
            t.notes.push_back(list({integer(key), roundTo(real(static_cast<double>(on) / ppq), 6),
                                    roundTo(real(static_cast<double>(off - on) / ppq), 6), integer(vel)}));
        sortPy(t.notes);
        x.tracks.push_back(std::move(t));
    }
    const auto tempos = oracle::tempoList(conductor);
    const auto meters = oracle::meterList(conductor);
    x.tempo0 = tempos[0].first == 0 ? 60e6 / static_cast<double>(tempos[0].second) : 120.0;
    x.tempoChanges = static_cast<std::int64_t>(tempos.size());
    x.meter0 = std::get<0>(meters[0]) == 0 ? list({integer(std::get<1>(meters[0])), integer(std::get<2>(meters[0]))})
                                           : list({integer(4), integer(4)});
    x.meterChanges = static_cast<std::int64_t>(meters.size());
    return x;
}

std::vector<V> liveNotes(const V& clip) {
    std::vector<V> out;
    for (const V& n : clip.get("notes").items)
        out.push_back(list({n.items.at(0), roundTo(n.items.at(1), 6), roundTo(n.items.at(2), 6), roundInt(n.items.at(3))}));
    sortPy(out);
    return out;
}

Checks liveCompareMode(const LiveExpected& exp, const V& rec) {
    Checks checks;
    for (const char* k : {"load", "track_count", "track_names", "note_counts", "notes", "muted", "tempo", "meter"}) checks[k];
    if (truthy(rec.get("error"))) checks["load"].push_back(toStr(rec.get("error")));
    std::vector<const V*> ltracks;
    for (const V& t : rec.get("tracks").items) {
        const auto& clips = t.get("clips").items;
        if (std::any_of(clips.begin(), clips.end(), [](const V& c) { return truthy(c.get("is_midi_clip")); })) ltracks.push_back(&t);
    }
    if (ltracks.size() != exp.tracks.size())
        checks["track_count"].push_back("Live has " + std::to_string(ltracks.size()) + " tracks with MIDI clips, file has " +
                                        std::to_string(exp.tracks.size()) + " tracks with notes");
    std::vector<V> namesL, namesE;
    for (const V* t : ltracks) namesL.push_back(t->get("name"));
    for (const auto& t : exp.tracks) namesE.push_back(str(t.name));
    if (!eq(list(namesL), list(namesE))) checks["track_names"].push_back("Live " + reprList(namesL) + " vs file " + reprList(namesE));
    for (std::size_t n = 0; n < std::min(exp.tracks.size(), ltracks.size()); ++n) {
        const LiveTrack& e = exp.tracks[n];
        const std::string tag = !e.name.empty() ? e.name : "track " + std::to_string(e.fileTrack);
        std::vector<const V*> clips;
        for (const V& c : ltracks[n]->get("clips").items)
            if (truthy(c.get("is_midi_clip"))) clips.push_back(&c);
        if (clips.size() != 1) checks["track_count"].push_back(tag + ": " + std::to_string(clips.size()) + " MIDI clips (expected 1)");
        std::vector<V> got;
        std::int64_t muted = 0;
        for (const V* c : clips) {
            for (V& nv : liveNotes(*c)) got.push_back(std::move(nv));
            for (const V& nv : c->get("notes").items)
                if (truthy(nv.items.at(4))) ++muted;
        }
        sortPy(got);
        if (muted) checks["muted"].push_back(tag + ": " + std::to_string(muted) + " muted notes");
        if (got.size() != e.notes.size())
            checks["note_counts"].push_back(tag + ": notes Live " + std::to_string(got.size()) + " vs file " + std::to_string(e.notes.size()));
        std::vector<std::pair<const V*, const V*>> badPairs;
        for (std::size_t k = 0; k < std::min(got.size(), e.notes.size()); ++k) {
            const auto& a = got[k].items;
            const auto& b = e.notes[k].items;
            if (!eq(a[0], b[0]) || !eq(a[3], b[3]) || std::fabs(a[1].num() - b[1].num()) > kQnTol ||
                std::fabs(a[2].num() - b[2].num()) > kQnTol)
                badPairs.emplace_back(&got[k], &e.notes[k]);
        }
        if (!badPairs.empty())
            checks["notes"].push_back(tag + ": " + std::to_string(badPairs.size()) + " notes differ, first Live " +
                                      repr(*badPairs[0].first) + " vs file " + repr(*badPairs[0].second));
    }
    const V& after = rec.get("after");
    const V& before = rec.get("before");
    if (!after.get("tempo").isNone() && std::fabs(after.get("tempo").num() - exp.tempo0) > kBpmTol)
        checks["tempo"].push_back("song tempo after load " + toStr(after.get("tempo")) + " (before " + toStr(before.get("tempo")) +
                                  ") vs file's first tempo " + fixed(exp.tempo0, 6) + " (" + std::to_string(exp.tempoChanges) +
                                  " tempo events)");
    if (truthy(after.get("signature")) && !eq(list(after.get("signature").items), exp.meter0))
        checks["meter"].push_back("song signature after load " + repr(after.get("signature")) + " vs file's first meter " +
                                  repr(exp.meter0) + " (" + std::to_string(exp.meterChanges) + " meter events)");
    return checks;
}

const std::vector<std::pair<std::string, std::string>> kUnreadable = {
    {"programs", "program changes are not exposed by the Live Object Model"},
    {"controllers", "MIDI CC / pitch bend / pressure clip envelopes are not exposed by the Live Object Model"},
    {"tempo_map", "the Live Object Model exposes only the current song tempo and signature, no tempo map"},
};

int liveRun(const fs::path& runDir, bool write) {
    const auto ref = loadJson(runDir / "inputs.json");
    if (!ref) {
        std::cout << nameOf(runDir) << ": cannot read inputs.json\n";
        return 1;
    }
    std::error_code ec;
    const fs::path inputs = fs::weakly_canonical(runDir / pathFromUtf8(toStr(ref->get("inputs_dir"))), ec);
    const auto manifest = loadJson(inputs / "manifest.json");
    if (!manifest) {
        std::cout << nameOf(runDir) << ": cannot read " << utf8(inputs / "manifest.json") << "\n";
        return 1;
    }
    const fs::path reports = runDir / "reports";
    bool anyReport = false;
    for (fs::directory_iterator it(reports, ec), end; !ec && it != end; it.increment(ec))
        if (pySuffix(utf8(it->path())) == ".json") anyReport = true;
    if (!anyReport) {
        std::cout << nameOf(runDir) << ": no Live reports (run pending)\n";
        return kExitNotRun;  // MG-1142: nothing compared; the caller decides (never OK on its own)
    }
    V result = dict(), files = dict();
    int bad = 0, seen = 0;
    std::vector<std::pair<std::string, V>> entries = manifest->get("files").dict;
    std::sort(entries.begin(), entries.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (const auto& [name, sha] : entries) {
        if (name.size() < 4 || name.compare(name.size() - 4, 4, ".mid") != 0) continue;
        const auto bytes = readText(inputs / pathFromUtf8(name));
        if (!bytes || mg::sha256Hex(std::string(*bytes)) != toStr(sha)) {
            std::cout << name << ": input sha256 differs from manifest\n";
            ++bad;
            continue;
        }
        const fs::path rp = reports / pathFromUtf8(stemOf(name) + ".json");
        if (!isFile(rp)) {
            std::cout << name << ": no Live report\n";
            ++bad;
            continue;
        }
        ++seen;
        const auto rep = loadJson(rp);
        if (!rep) {
            std::cout << name << ": cannot read Live report\n";
            ++bad;
            continue;
        }
        LiveExpected exp;
        try {
            exp = liveExpected(*bytes);
        } catch (const std::exception& ex) {
            std::cout << name << ": " << ex.what() << "\n";
            ++bad;
            continue;
        }
        std::size_t total = 0;
        for (const auto& t : exp.tracks) total += t.notes.size();
        V fres = dict(), modes = dict();
        fres.set("file_tracks_with_notes", integer(static_cast<std::int64_t>(exp.tracks.size())));
        fres.set("notes", integer(static_cast<std::int64_t>(total)));
        std::vector<std::pair<std::string, V>> recs = rep->get("modes").dict;
        std::sort(recs.begin(), recs.end(), [](auto& a, auto& b) { return a.first < b.first; });
        for (const auto& [mode, rec] : recs) {
            Checks cmp = liveCompareMode(exp, rec);
            V checks = dict();
            for (const auto& [k, diffs] : cmp.items) {
                const bool agree = diffs.empty();
                std::string state;
                if (agree) state = "agree";
                else if (k == "track_names" || k == "tempo" || k == "meter") state = "info";
                else {  // LIVE_BEHAVIOURS is empty: every other disagreement is DIFFER
                    state = "DIFFER";
                    ++bad;
                }
                checks.set(k, checkDict(agree, diffs, state));
                std::cout << name << " [" << mode << "]: " << k << " " << state << (agree ? "" : " - " + join(diffs, "; ")) << "\n";
            }
            modes.set(mode, checks);
        }
        fres.set("modes", modes);
        files.set(name, fres);
    }
    result.set("files", files);
    V un = dict();
    for (const auto& [k, v] : kUnreadable) un.set(k, str(v));
    result.set("unreadable", un);
    result.set("live_behaviours", dict());
    if (storeComparison(runDir, dumps(result) + "\n", write, true) != Stored::Ok) return 1;
    std::cout << "ableton reports: files=" << seen << " unexplained_disagreements=" << bad << "\n";
    return bad == 0 ? 0 : 1;
}

int liveMain(const Context& ctx) {
    if (ctx.args.empty()) {
        std::cout << "usage: mg_repo_check daw-ableton-reports RUN_ROOT|RUN_DIR [--write]\n";
        return kExitError;
    }
    const fs::path root = resolveArg(ctx, ctx.args[0]);
    const bool write = std::find(ctx.args.begin() + 1, ctx.args.end(), "--write") != ctx.args.end();
    if (isFile(root / "inputs.json")) {
        const int one = liveRun(root, write);
        if (one == kExitNotRun) std::cout << "daw_ableton_reports: NOT RUN (no Live run has reports: " << ctx.args[0] << ")\n";
        return one;
    }
    std::error_code ec;
    if (!fs::exists(root, ec)) {
        // Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); absent runs are not a failure. MG-1142: nor a
        // pass: NOT RUN and exit 77.
        std::cout << "daw_ableton_reports: NOT RUN (local evidence not available: " << ctx.args[0] << "; not in git)\n";
        return kExitNotRun;
    }
    const auto runs = runDirs(root, "ableton-", "inputs.json");
    if (runs.empty()) {
        std::cout << "no Ableton run directories under " << ctx.args[0] << "\n";
        return 1;
    }
    int rc = 0, compared = 0;
    for (const auto& r : runs) {
        std::cout << "== " << nameOf(r) << "\n";
        const int one = liveRun(r, false);
        if (one == kExitNotRun) continue;  // pending: neither agreement nor failure
        ++compared;
        rc |= one;
    }
    if (rc == 0 && compared == 0) {  // MG-1142: every run pending is a skip, never OK
        std::cout << "daw_ableton_reports: NOT RUN (no Live run has reports: " << ctx.args[0] << ")\n";
        return kExitNotRun;
    }
    std::cout << (rc == 0 ? "daw_ableton_reports: OK" : "daw_ableton_reports: FAILED") << "\n";
    return rc;
}

// ---------------------------------------------------------------- planted cases

// A small format 1 SMF: conductor (tempo 100 BPM, 3/4, song name, marker "A"), one track "lead" (program 5, CC7 x2,
// two notes C4 and E4) and one drum track without a name (one note on channel 10).
std::string vlq(std::uint32_t v) {
    std::string out(1, static_cast<char>(v & 0x7F));
    while (v >>= 7) out.insert(out.begin(), static_cast<char>(0x80 | (v & 0x7F)));
    return out;
}
std::string chunk(const std::string& body) {
    std::string out = "MTrk";
    const auto n = static_cast<std::uint32_t>(body.size());
    out += static_cast<char>(n >> 24);
    out += static_cast<char>(n >> 16);
    out += static_cast<char>(n >> 8);
    out += static_cast<char>(n);
    return out + body;
}
std::string bytes(std::initializer_list<int> b) {
    std::string out;
    for (int x : b) out += static_cast<char>(x);
    return out;
}
std::string plantedSmf(int secondNoteKey = 64) {
    std::string head = "MThd" + bytes({0, 0, 0, 6, 0, 1, 0, 3, 0x01, 0xE0});  // 480 PPQ
    std::string cond = vlq(0) + bytes({0xFF, 0x03, 4}) + "song" + vlq(0) + bytes({0xFF, 0x51, 3, 0x09, 0x27, 0xC0}) +
                       vlq(0) + bytes({0xFF, 0x58, 4, 3, 2, 24, 8}) + vlq(480) + bytes({0xFF, 0x06, 1}) + "A" + vlq(960) +
                       bytes({0xFF, 0x2F, 0});
    std::string lead = vlq(0) + bytes({0xFF, 0x03, 4}) + "lead" + vlq(0) + bytes({0xC0, 5}) + vlq(0) + bytes({0xB0, 7, 100}) +
                       vlq(0) + bytes({0x90, 60, 90}) + vlq(480) + bytes({0x80, 60, 0}) + vlq(0) + bytes({0xB0, 7, 80}) +
                       vlq(0) + bytes({0x90, secondNoteKey, 70}) + vlq(240) + bytes({0x80, secondNoteKey, 0}) + vlq(720) +
                       bytes({0xFF, 0x2F, 0});
    std::string drums = vlq(0) + bytes({0x99, 36, 100}) + vlq(120) + bytes({0x89, 36, 0}) + vlq(1320) + bytes({0xFF, 0x2F, 0});
    return head + chunk(cond) + chunk(lead) + chunk(drums);
}

// REAPER report agreeing with plantedSmf(): 100 BPM, quarter = 0.6 s; lead notes at 0..1 QN and 1..1.5 QN.
std::string plantedReaperReport() {
    return R"({"track_count": 2, "tracks": [
 {"name": "lead", "items": [{"is_midi": true, "end_qn": 3, "midi": {"notes": 2, "pitch_min": 60, "pitch_max": 64,
   "first_note_qn": 0, "last_note_end_qn": 1.5, "first_note_sec": 0.0, "last_note_end_sec": 0.9, "note_channels": [0],
   "program_changes": [{"qn": 0, "channel": 0, "program": 5}],
   "cc_lanes": [{"cc": 7, "count": 2, "first_value": 100, "last_value": 80}], "other_channel_events": {}}}]},
 {"name": "", "items": [{"is_midi": true, "end_qn": 3.0, "midi": {"notes": 1, "pitch_min": 36, "pitch_max": 36,
   "first_note_qn": 0.0, "last_note_end_qn": 0.25, "first_note_sec": 0.0, "last_note_end_sec": 0.15, "note_channels": [9],
   "program_changes": [], "cc_lanes": [], "other_channel_events": {}}}]}],
 "tempo_timesig_markers": [{"qn": 0, "bpm": 100.0, "timesig_num": 3, "timesig_den": 4}],
 "project_markers": [{"qn": 1.0, "name": "A", "region": false}]})";
}

std::string plantedLiveReport() {
    return R"({"modes": {"session": {"tracks": [
 {"name": "lead", "clips": [{"is_midi_clip": true, "notes": [[60, 0.0, 1.0, 90.0, false], [64, 1.0, 0.5, 70, false]]}]},
 {"name": "drums", "clips": [{"is_midi_clip": true, "notes": [[36, 0, 0.25, 100, false]]}]}],
 "before": {"tempo": 120.0, "signature": [4, 4]}, "after": {"tempo": 100.0, "signature": [3, 4]}}}})";
}

std::string replaced(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

void writeReaperRun(const TempTree& t, const std::string& dir, int version, const std::string& report,
                    const std::string& midi = plantedSmf(), const std::string& sha = "") {
    t.write(dir + "/inputs/song.mid", midi);
    t.write(dir + "/inputs/manifest.json", R"({"files": {"song.mid": ")" + (sha.empty() ? mg::sha256Hex(std::string(midi)) : sha) +
                                               R"("}, "smf_export_version": )" + std::to_string(version) + "}");
    if (!report.empty()) t.write(dir + "/reports/song.json", report);
}

void pyValueSelfTest(Cases& c) {
    c.expect("py/float-repr", floatRepr(96.0) == "96.0" && floatRepr(0.1) == "0.1" && floatRepr(1e-05) == "1e-05" &&
                                  floatRepr(1e16) == "1e+16" && floatRepr(123456789012345.6) == "123456789012345.6" &&
                                  floatRepr(0.0001) == "0.0001" && floatRepr(-0.0) == "-0.0",
             "float repr");
    c.expect("py/fixed", fixed(100.0, 6) == "100.000000" && fixed(0.0000005, 6) == "0.000000" && fixed(2.675, 2) == "2.67", "format .6f");
    c.expect("py/round", repr(roundTo(real(2.675), 2)) == "2.67" && repr(roundTo(real(0.1 + 0.2), 6)) == "0.3" && repr(roundTo(integer(3), 6)) == "3" &&
                             repr(roundInt(real(2.5))) == "2" && repr(roundInt(real(3.5))) == "4",
             "round");
    V d = dict();
    d.set("b", list({tuple({real(1.0), str("it's")}), none()}));
    d.set("a", dict());
    d.set("c", list());
    c.expect("py/dumps", dumps(d) == "{\n  \"a\": {},\n  \"b\": [\n    [\n      1.0,\n      \"it's\"\n    ],\n    null\n  ],\n  \"c\": []\n}",
             "json.dumps indent=2 sort_keys");
    c.expect("py/repr", repr(list({tuple({real(1.0), str("it's")}), str("a\"b'c"), none(), boolean(true)})) ==
                            "[(1.0, \"it's\"), 'a\"b\\'c', None, True]",
             "repr");
    c.expect("py/json-ascii", jsonString("\xc3\xa9\n") == "\"\\u00e9\\n\"", "ensure_ascii");
    c.expect("py/eq-lt", eq(integer(1), real(1.0)) && !eq(list({integer(1)}), tuple({integer(1)})) && lt(integer(1), real(1.5)) &&
                             lt(tuple({real(1.0), str("a")}), tuple({integer(1), str("b")})),
             "== and <");
}

void reaperSelfTest(Cases& c, const Context&) {
    pyValueSelfTest(c);
    const auto runRoot = [](const TempTree& t, std::vector<std::string> extra = {}) {
        Context k;
        k.root = t.root();
        k.args = {"runs"};
        k.args.insert(k.args.end(), extra.begin(), extra.end());
        return runCaptured(&reaperMain, k);
    };
    const auto runOne = [](const TempTree& t, const std::string& dir, bool write) {
        Context k;
        k.root = t.root();
        k.args = {"runs/" + dir};
        if (write) k.args.push_back("--write");
        return runCaptured(&reaperMain, k);
    };
    {
        TempTree t("daw_reaper_ok");
        writeReaperRun(t, "runs/reaper-1", 2, plantedReaperReport());
        const auto w = runOne(t, "reaper-1", true);
        c.expect("agree", w.exit == 0 && w.contains("song.mid: note_counts agree") && w.contains("song.mid: item_end agree") &&
                              w.contains("reaper reports: files=1 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0"),
                 "planted run must agree");
        const auto rec = readText(t.root() / "runs/reaper-1/comparison.json").value_or("");
        c.expect("comparison-written", rec.find("\"reaper_tracks\": 2") != std::string::npos && rec.find("\"smf_export_version\": 2") != std::string::npos,
                 "comparison.json written");
        c.expect("root-ok", runRoot(t).contains("daw_reaper_reports: OK"), "root check must pass");
        t.write("runs/reaper-1/comparison.json", rec + " ");
        const auto s = runRoot(t);
        c.expect("stale-comparison", s.exit == 1 && s.contains("comparison.json differs from the recomputed comparison"), "stale record");
    }
    {  // MG-1091: --summary writes mg.daw.summary/1 without paths
        TempTree t("daw_reaper_summary");
        writeReaperRun(t, "runs/reaper-1", 3, plantedReaperReport());
        Context k;
        k.root = t.root();
        k.args = {"runs/reaper-1", "--write", "--summary", "sum.json", "--date", "2026-12-16", "--edit", "agree"};
        const auto o = runCaptured(&reaperMain, k);
        const auto sum = readJson(t.root() / "sum.json", nullptr);
        c.expect("summary", o.exit == 0 && sum && (*sum)["schema"].asString() == "mg.daw.summary/1" && (*sum)["export_version"].asInt() == 3 &&
                                (*sum)["findings"].asInt() == 0 && (*sum)["edit_roundtrip"].asString() == "agree" &&
                                (*sum)["inputs"].asArray().size() == 1 && (*sum)["inputs"].asArray()[0]["name"].asString() == "song.mid" &&
                                (*sum)["raw_bundle_sha256"].asString().size() == 64 &&
                                readText(t.root() / "sum.json").value_or("").find(utf8(t.root())) == std::string::npos,
                 "summary written with no paths");
        k.args = {"runs/reaper-1", "--summary", "sum.json", "--date", "16-12-2026"};
        c.expect("summary-usage", runCaptured(&reaperMain, k).exit == kExitError, "a bad date is refused");
    }
    struct Plant {
        const char* name;
        std::string from, to, needle;
    };
    const std::vector<Plant> plants = {
        {"note-count", "\"notes\": 2,", "\"notes\": 3,", "song.mid: note_counts DIFFER - lead: notes REAPER 3 vs file 2"},
        {"pitch", "\"pitch_max\": 64", "\"pitch_max\": 65", "song.mid: pitch_range DIFFER - lead: pitch range REAPER 60..65 vs file 60..64"},
        {"controller", "\"last_value\": 80", "\"last_value\": 81", "lead: CC7 REAPER count/first/last 2/100/81 vs file 2/100/80"},
        {"tempo", "\"bpm\": 100.0", "\"bpm\": 101.0", "REAPER marker at 0 QN has 101.0 BPM, file has 100.000000"},
        {"marker", "\"name\": \"A\"", "\"name\": \"B\"", "markers REAPER [(1.0, 'B')] vs file [(1.0, 'A')]"},
        {"item-end-info", "\"end_qn\": 3,", "\"end_qn\": 80,", "song.mid: item_end info - lead: item ends at 80 QN, End Of Track at 3.0 QN"},
    };
    for (const auto& p : plants) {
        TempTree t("daw_reaper_bad");
        writeReaperRun(t, "runs/reaper-1", 2, replaced(plantedReaperReport(), p.from, p.to));
        const auto o = runRoot(t);
        const bool info = std::string(p.name) == "item-end-info";
        c.expect(p.name, (info ? o.exit == 0 : o.exit == 1) && o.contains(p.needle), "expected: " + p.needle);
    }
    {  // MG-1156: an empty import (no tracks, no tempo map) never passes, whatever else agrees.
        TempTree t("daw_reaper_empty");
        writeReaperRun(t, "runs/reaper-1", 2, R"({"track_count": 0, "tracks": [], "tempo_timesig_markers": [], "project_markers": []})");
        const auto o = runRoot(t);
        c.expect("empty-import", o.exit == 1 && o.contains("song.mid: load DIFFER - the report holds no MIDI track (empty import)") &&
                                     o.contains("notes: report 0, fixture 3") && o.contains("tempo map: the report has no tempo marker") &&
                                     !o.contains("daw_reaper_reports: OK"),
                 "a report with track_count 0 must fail");
        writeReaperRun(t, "runs/reaper-1", 2, replaced(plantedReaperReport(), "\"track_count\": 2,", "\"load_timeout\": true, \"track_count\": 2,"));
        c.expect("load-timeout", runRoot(t).contains("load_timeout: REAPER never finished loading the file"), "load_timeout fails");
    }
    {
        TempTree t("daw_reaper_sha");
        writeReaperRun(t, "runs/reaper-1", 2, plantedReaperReport(), plantedSmf(), std::string(64, '0'));
        c.expect("sha-mismatch", runRoot(t).contains("song.mid: input sha256 differs from manifest"), "sha mismatch");
        writeReaperRun(t, "runs/reaper-1", 2, "");
        t.remove("runs/reaper-1/reports");
        c.expect("missing-report", runRoot(t).contains("song.mid: no REAPER report"), "missing report");
    }
    {
        TempTree t("daw_reaper_v1");
        const std::string renamed = replaced(plantedReaperReport(), "{\"name\": \"lead\"", "{\"name\": \"song\"");
        writeReaperRun(t, "runs/reaper-1", 1, renamed);
        writeReaperRun(t, "runs/reaper-2", 2, plantedReaperReport());
        const auto o = runRoot(t);
        c.expect("v1-known-finding", o.exit == 0 && o.contains("song.mid: track_names finding") &&
                                         o.contains("recorded_findings=1"),
                 "version 1 finding accepted");
        writeReaperRun(t, "runs/reaper-2", 2, renamed);
        c.expect("v2-no-findings", runRoot(t).contains("song.mid: track_names DIFFER"), "version 2 accepts no findings");
        t.remove("runs/reaper-2");
        const auto n = runRoot(t);
        c.expect("newest-v1", n.exit == 1 && n.contains("newest run reaper-1 imports SMF export version 1; version 2 required"),
                 "newest run must be version 2");
    }
    {  // MG-1142 (b81 D1): no evidence folder is a skip, never OK
        TempTree t("daw_reaper_missing");
        const auto o = runRoot(t);
        c.expect("missing-root", o.exit == 77 && o.contains("daw_reaper_reports: NOT RUN (local evidence not available: runs; not in git)") &&
                                     !o.contains("daw_reaper_reports: OK"),
                 "missing root: NOT RUN, exit 77, no OK line");
        c.expect("missing-root-write", runRoot(t, {"--write"}).exit == 77, "missing root with --write is a skip too");
    }
    {
        TempTree t("daw_reaper_none");
        t.write("runs/readme.txt", "x");
        c.expect("no-runs", runRoot(t).contains("no REAPER run directories under runs"), "no runs");
        Context k;
        k.root = t.root();
        c.expect("usage", runCaptured(&reaperMain, k).exit == 2, "no argument exits 2");
    }
}

void liveSelfTest(Cases& c, const Context&) {
    const auto runRoot = [](const TempTree& t) {
        Context k;
        k.root = t.root();
        k.args = {"runs"};
        return runCaptured(&liveMain, k);
    };
    const auto setup = [](const TempTree& t, const std::string& report) {
        writeReaperRun(t, "inputs-run", 2, "");
        t.write("runs/ableton-1/inputs.json", R"({"inputs_dir": "../../inputs-run/inputs"})");
        if (!report.empty()) t.write("runs/ableton-1/reports/song.json", report);
    };
    const auto writeRec = [](const TempTree& t) {
        Context k;
        k.root = t.root();
        k.args = {"runs/ableton-1", "--write"};
        return runCaptured(&liveMain, k);
    };
    {
        TempTree t("daw_live_pending");
        setup(t, "");
        const auto o = runRoot(t);
        // MG-1142: every run pending is a skip (NOT RUN, 77), never OK
        c.expect("pending", o.exit == 77 && o.contains("ableton-1: no Live reports (run pending)") &&
                                o.contains("daw_ableton_reports: NOT RUN (no Live run has reports: runs)") &&
                                !o.contains("daw_ableton_reports: OK"),
                 "pending run is not agreement and does not fail: NOT RUN, exit 77");
        const auto one = writeRec(t);
        c.expect("pending-single", one.exit == 77 && one.contains("daw_ableton_reports: NOT RUN (no Live run has reports: runs/ableton-1)"),
                 "a single pending run checked alone is NOT RUN");
    }
    {  // MG-1142: a pending run beside a compared, agreeing run is not a skip
        TempTree t("daw_live_mixed");
        setup(t, plantedLiveReport());
        writeRec(t);
        t.write("runs/ableton-2/inputs.json", R"({"inputs_dir": "../../inputs-run/inputs"})");
        const auto o = runRoot(t);
        c.expect("pending-beside-compared", o.exit == 0 && o.contains("ableton-2: no Live reports (run pending)") &&
                                                o.contains("daw_ableton_reports: OK"),
                 "one compared run is enough for OK");
    }
    {  // MG-1142: no evidence folder is a skip, never OK
        TempTree t("daw_live_missing");
        const auto o = runRoot(t);
        c.expect("missing-root", o.exit == 77 && o.contains("daw_ableton_reports: NOT RUN (local evidence not available: runs; not in git)") &&
                                     !o.contains("daw_ableton_reports: OK"),
                 "missing root: NOT RUN, exit 77, no OK line");
    }
    {
        TempTree t("daw_live_ok");
        setup(t, plantedLiveReport());
        const auto m = runRoot(t);
        c.expect("missing-comparison", m.exit == 1 && m.contains("comparison.json missing"), "missing record fails");
        const auto w = writeRec(t);
        c.expect("agree", w.exit == 0 && w.contains("song.mid [session]: notes agree") &&
                              w.contains("song.mid [session]: track_names info - Live ['lead', 'drums'] vs file ['lead', '']") &&
                              w.contains("ableton reports: files=1 unexplained_disagreements=0"),
                 "planted Live run must agree");
        c.expect("root-ok", runRoot(t).contains("daw_ableton_reports: OK"), "root check must pass");
        const auto rec = readText(t.root() / "runs/ableton-1/comparison.json").value_or("");
        t.write("runs/ableton-1/comparison.json", rec + "\n");
        c.expect("stale-comparison", runRoot(t).contains("comparison.json differs from the recomputed comparison"), "stale record");
    }
    struct Plant {
        const char* name;
        std::string from, to, needle;
        bool fails;
    };
    const std::vector<Plant> plants = {
        {"note-changed", "[64, 1.0, 0.5, 70, false]", "[65, 1.0, 0.5, 70, false]",
         "lead: 1 notes differ, first Live [65, 1.0, 0.5, 70] vs file [64, 1.0, 0.5, 70]", true},
        {"note-count", "[64, 1.0, 0.5, 70, false]]", "[64, 1.0, 0.5, 70, false], [67, 2.0, 0.5, 70, false]]",
         "lead: notes Live 3 vs file 2", true},
        {"muted", "[64, 1.0, 0.5, 70, false]", "[64, 1.0, 0.5, 70, true]", "song.mid [session]: muted DIFFER - lead: 1 muted notes", true},
        {"tempo-info", "\"after\": {\"tempo\": 100.0", "\"after\": {\"tempo\": 120.0",
         "song tempo after load 120.0 (before 120.0) vs file's first tempo 100.000000 (1 tempo events)", false},
        {"meter-info", "\"signature\": [3, 4]", "\"signature\": [4, 4]", "song signature after load [4, 4] vs file's first meter [3, 4] (1 meter events)", false},
        {"load-error", "\"session\": {\"tracks\"", "\"session\": {\"error\": \"browser timeout\", \"tracks\"",
         "song.mid [session]: load DIFFER - browser timeout", true},
    };
    for (const auto& p : plants) {
        TempTree t("daw_live_bad");
        setup(t, replaced(plantedLiveReport(), p.from, p.to));
        const auto w = writeRec(t);
        c.expect(p.name, (p.fails ? w.exit == 1 : w.exit == 0) && w.contains(p.needle), "expected: " + p.needle);
    }
    {
        TempTree t("daw_live_none");
        t.write("runs/x.txt", "x");
        c.expect("no-runs", runRoot(t).contains("no Ableton run directories under runs"), "no runs");
    }
}

}  // namespace

// Shared with daw-sandbox-receipt (MG-1156).
std::vector<std::string> reaperLoadGuard(const std::string& midBytes, const fs::path& reportPath) {
    const auto rep = loadJson(reportPath);
    if (!rep) return {"cannot read the report"};
    return loadGuard(midBytes, *rep);
}
// MG-1156: every note and control event of the file, tick by tick, with no tolerance (reaperExact).
std::vector<std::string> reaperExactGuard(const std::string& midBytes, const fs::path& reportPath) {
    const auto rep = loadJson(reportPath);
    if (!rep) return {"cannot read the report"};
    if (!rep->has("schema_version") || toInt(rep->get("schema_version"), -1) != 2)
        return {"the report lists no single notes (report schema 2 is needed)"};
    try {
        const ReaperExpected exp = reaperExpected(midBytes);
        if (exp.ppq > kMaxExactDivision) return {"the file's ticks are too fine for the exact comparison"};
        std::vector<std::string> out;
        for (const auto& [check, lines] : reaperExact(midBytes, exp, *rep).items)
            for (const auto& line : lines) out.push_back(line);
        return out;
    } catch (const std::exception& ex) {
        return {std::string("fixture unreadable: ") + ex.what()};
    }
}
std::string reaperPlantedSmf() { return plantedSmf(); }
// Schema 2, agrees with plantedSmf() when the second note ends at tick 720.
std::string reaperPlantedReport(int secondNoteEnd) {
    const auto qn = [](int tick) { return fixed(tick / 480.0, 6); };
    const auto note = [&](int ch, int pitch, int vel, int start, int end) {
        return R"({"channel": )" + std::to_string(ch) + R"(, "pitch": )" + std::to_string(pitch) + R"(, "velocity": )" +
               std::to_string(vel) + R"(, "start_qn": )" + qn(start) + R"(, "end_qn": )" + qn(end) + R"(, "muted": false})";
    };
    std::string s = replaced(plantedReaperReport(), R"("track_count": 2)", R"("schema_version": 2, "track_count": 2)");
    s = replaced(s, R"("notes": 2,)",
                 R"("notes": 2, "note_list": [)" + note(0, 60, 90, 0, 480) + ", " + note(0, 64, 70, 480, secondNoteEnd) +
                     R"(], "event_list": [{"kind": "program", "channel": 0, "value": 5, "qn": 0.0},
   {"kind": "cc", "channel": 0, "number": 7, "value": 100, "qn": 0.0}, {"kind": "cc", "channel": 0, "number": 7, "value": 80, "qn": 1.0}],)");
    return replaced(s, R"("notes": 1,)", R"("notes": 1, "note_list": [)" + note(9, 36, 100, 0, 120) + R"(], "event_list": [],)");
}

MG_REPO_CHECK(daw_reaper_reports, "daw-reaper-reports",
              "stored REAPER import reports agree with the independent SMF reader (was scripts/daw/reaper_report_compare.py)",
              reaperMain, reaperSelfTest);
MG_REPO_CHECK(daw_ableton_reports, "daw-ableton-reports",
              "stored Ableton Live import reports agree with the independent SMF reader (was scripts/daw/ableton_report_compare.py)",
              liveMain, liveSelfTest);

}  // namespace mg::repo_check
