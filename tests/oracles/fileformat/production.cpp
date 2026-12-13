// Production MIDI export oracle (MG-861, R6-286). Standard C++20 only; see production.h.
// Check order and wording follow the Python reference oracle it replaces, so the parity record compares line by line.
#include "production.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <set>

#include "pyval.h"
#include "sha256.h"

namespace oracle {
namespace {

namespace fs = std::filesystem;
using I = std::int64_t;

const JValue& at(const JValue& o, const std::string& k) {
    if (!o.has(k)) throw KeyErr(k);
    return o[k];
}

Py get(const JValue& o, const std::string& k) { return o.has(k) ? fromJson(o[k]) : Py::none(); }

// Python list indexing (negative counts from the end).
const JValue& item(const JValue& arr, I i) {
    I n = static_cast<I>(arr.arr.size());
    if (arr.kind != JValue::Kind::Array) throw std::runtime_error("object is not subscriptable");
    if (i < 0) i += n;
    if (i < 0 || i >= n) throw std::runtime_error("list index out of range");
    return arr.arr[static_cast<std::size_t>(i)];
}

template <class T>
const T& vitem(const std::vector<T>& v, I i) {
    I n = static_cast<I>(v.size());
    if (i < 0) i += n;
    if (i < 0 || i >= n) throw std::runtime_error("list index out of range");
    return v[static_cast<std::size_t>(i)];
}

I num(const JValue& v) {
    if (v.kind != JValue::Kind::Number && v.kind != JValue::Kind::Bool) throw std::runtime_error("unsupported operand type");
    return v.i();
}

bool truthy(const JValue& v) {
    switch (v.kind) {
        case JValue::Kind::Null: return false;
        case JValue::Kind::Bool: return v.b;
        case JValue::Kind::Number: return v.num != 0.0;
        case JValue::Kind::String: return !v.str.empty();
        case JValue::Kind::Array: return !v.arr.empty();
        case JValue::Kind::Object: return !v.obj.empty();
    }
    return false;
}

Py pi(I v) { return Py::integer(v); }
Py tup(std::initializer_list<I> v) {
    std::vector<Py> items;
    for (I x : v) items.push_back(pi(x));
    return Py::tuple(std::move(items));
}
Py spansPy(const std::vector<Span>& s) {
    std::vector<Py> items;
    for (const auto& [a, b, k, v] : s) items.push_back(tup({a, b, k, v}));
    return Py::list(std::move(items));
}

std::string readText(const fs::path& p) { return readFileBytes(p.string()); }

std::string latin1ToUtf8(const std::string& b) {
    std::string out;
    for (unsigned char c : b) {
        if (c < 0x80) out += static_cast<char>(c);
        else { out += static_cast<char>(0xC0 | (c >> 6)); out += static_cast<char>(0x80 | (c & 0x3F)); }
    }
    return out;
}

std::vector<std::string> trackNames(const std::vector<Event>& evs) {
    std::vector<std::string> out;
    for (const Event& e : evs)
        if (e.kind == EvKind::Meta && e.type == 0x03) out.push_back(latin1ToUtf8(e.data));
    return out;
}

Py firstName(const std::vector<std::string>& names) {
    std::vector<Py> items;
    if (!names.empty()) items.push_back(Py::str(names[0]));
    return Py::list(std::move(items));
}

std::vector<Event> stripNames(const std::vector<Event>& evs) {
    std::vector<Event> out;
    for (const Event& e : evs)
        if (!(e.kind == EvKind::Meta && e.type == 0x03)) out.push_back(e);
    return out;
}

const char* const ARTS[] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};

// SMF export version 2 rule, derived from its written definition (see the reference oracle): notes in (start, pitch,
// id) order; a note restarting while the previous same-pitch note sounds shortens that note to end one tick before the
// restart (keeping at least one tick); if the restart is not after that end, the restarting note starts one tick after
// it and keeps at least one tick. notes: (id, start, duration, pitch, velocity) -> (start, end, pitch, velocity).
std::vector<std::tuple<I, I, I, I>> resolveSameKeyOverlaps(std::vector<std::tuple<I, I, I, I, I>> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const auto& a, const auto& b) {
        return std::tie(std::get<1>(a), std::get<3>(a), std::get<0>(a)) < std::tie(std::get<1>(b), std::get<3>(b), std::get<0>(b));
    });
    struct W { I id, start, end, pitch, vel; };
    std::vector<W> work;
    for (const auto& n : notes)
        work.push_back({std::get<0>(n), std::get<1>(n), std::get<1>(n) + std::get<2>(n), std::get<3>(n), std::get<4>(n)});
    std::map<I, std::size_t> last;
    for (std::size_t k = 0; k < work.size(); ++k) {
        W& n = work[k];
        auto it = last.find(n.pitch);
        if (it != last.end()) {
            W& p = work[it->second];
            if (n.start < p.end) {
                p.end = std::max(p.start + 1, std::min(p.end, n.start - 1));
                if (n.start <= p.end) {
                    n.start = p.end + 1;
                    n.end = std::max(n.end, n.start + 1);
                }
            }
        }
        last[n.pitch] = k;
    }
    std::vector<std::tuple<I, I, I, I>> out;
    for (const W& n : work) out.emplace_back(n.start, n.end, n.pitch, n.vel);
    return out;
}

}  // namespace

std::int64_t roundHalfAway(std::int64_t n, std::int64_t den) {
    I a = n < 0 ? -n : n;
    I q = a / den, r = a % den;
    if (2 * r >= den) ++q;
    return n >= 0 ? q : -q;
}

std::vector<std::pair<I, I>> laneEvents(const JValue& lane, int ppq, const std::vector<std::tuple<I, int, int>>& meters) {
    std::vector<std::pair<I, I>> pts;
    for (const JValue& p : at(lane, "points").arr) {
        I t = p.has("tick") ? num(p["tick"]) : barToTick(num(at(p, "bar")) - 1, meters, ppq);
        pts.emplace_back(t, num(at(p, "value")));
    }
    I res = lane.has("resolution_ticks") ? num(lane["resolution_ticks"]) : std::max<I>(1, ppq / 8);
    std::vector<std::pair<I, I>> out;
    auto push = [&](I t, I v) {
        if (out.empty() || out.back().second != v) out.emplace_back(t, v);
    };
    std::string interp = lane.has("interpolation") ? lane["interpolation"].s() : "step";
    if (interp == "linear") {
        for (std::size_t k = 0; k + 1 < pts.size(); ++k) {
            auto [t0, v0] = pts[k];
            auto [t1, v1] = pts[k + 1];
            for (I t = t0; t < t1; t += res) push(t, v0 + roundHalfAway((v1 - v0) * (t - t0), t1 - t0));
        }
        if (pts.empty()) throw std::runtime_error("list index out of range");
        push(pts.back().first, pts.back().second);
    } else {
        for (auto [t, v] : pts) push(t, v);
    }
    return out;
}

ArticulationExpect expectedArticulation(const std::vector<std::tuple<I, I, I>>& notes, const JValue& amap) {
    I lead = num(at(amap, "lead_ticks")), length = num(at(amap, "length_ticks")), vel = num(at(amap, "velocity"));
    const JValue& entries = at(amap, "entries");
    std::map<I, std::vector<std::pair<I, I>>> chords;
    for (const auto& [s, p, a] : notes) chords[s].emplace_back(p, a);
    ArticulationExpect r;
    bool hasState = false;
    I state = 0;
    std::map<I, I> lastEnd;
    for (auto& [start, group] : chords) {
        std::sort(group.begin(), group.end());
        I art = group[0].second;
        for (const auto& g : group)
            if (g.second != art) { ++r.mixed; break; }
        if (hasState && art == state) continue;
        hasState = true;
        state = art;
        if (art < 0 || art >= 6) throw std::runtime_error("list index out of range");
        std::string mode = "none";
        const JValue* m = entries.has(ARTS[art]) ? &entries[ARTS[art]] : nullptr;
        if (m) mode = at(*m, "mode").s();
        if (mode == "keyswitch") {
            I p = num(at(*m, "pitch"));
            I on, off;
            if (start == 0) {
                on = 0;
                off = length;
                ++r.clamped;
            } else {
                I le = lastEnd.count(p) ? lastEnd[p] : 0;
                on = std::max({I(0), start - lead, le});
                off = start;
                if (on != start - lead) ++r.clamped;
            }
            lastEnd[p] = off;
            r.keyswitches.emplace_back(on, off, p, vel);
        } else if (mode == "cc") {
            r.ccs.emplace_back(start, num(at(*m, "controller")), num(at(*m, "value")));
        }
    }
    std::sort(r.keyswitches.begin(), r.keyswitches.end());
    return r;
}

JValue loadProject(const std::string& path) {
    std::string raw = readFileBytes(path), text;
    for (std::size_t k = 0; k < raw.size(); ++k) {  // universal newlines (Python text mode)
        if (raw[k] == '\r') {
            text += '\n';
            if (k + 1 < raw.size() && raw[k + 1] == '\n') ++k;
        } else text += raw[k];
    }
    auto nl = text.find('\n');
    std::string header = nl == std::string::npos ? text : text.substr(0, nl);
    std::string body = nl == std::string::npos ? std::string() : text.substr(nl + 1);
    if (!body.empty() && body.back() == '\n') body.pop_back();
    JValue h = parseJson(header);
    if (!h.has("contentSha256") || h["contentSha256"].kind != JValue::Kind::String ||
        sha256Hex(body) != h["contentSha256"].str)
        throw SmfError("project content hash mismatch");
    return parseJson(body);
}

// MG-1390: track of the song file that holds project track `idx` (1-based; track 0 is the conductor). An export with
// exclude_muted leaves the muted tracks out of the song file, so a kept track moves down by the muted ones before it.
// Exports written before that rule hold every track; their song file has one track more per muted entry.
static bool stemIsMutedOut(const JValue& stem) {
    for (const auto& [k, v] : stem.obj)
        if (k == "excluded") return v.kind == JValue::Kind::String && v.str == "muted";
    return false;
}
static bool songLeavesMutedOut(const JValue& meta, const SmfFile& song) {
    bool option = false;
    for (const auto& [k, v] : at(meta, "options").obj)
        if (k == "exclude_muted") option = truthy(v);
    if (!option) return false;
    std::size_t kept = 0;
    for (const JValue& s : at(meta, "stems").arr)
        if (!stemIsMutedOut(s)) ++kept;
    return song.tracks.size() == kept + 1;
}
static I songTrackOf(const JValue& meta, bool mutedLeftOut, I idx) {
    if (!mutedLeftOut) return idx;
    I place = 1;
    for (const JValue& s : at(meta, "stems").arr) {
        if (num(at(s, "index")) >= idx) break;
        if (!stemIsMutedOut(s)) ++place;
    }
    return place;
}

// MG-1040 (FR-009): every clip of a version 3 pack, derived from the song file alone. The region is half-open
// [start_tick, end_tick); a note starting inside and ending after it is cut at the end (a tail); a note starting before
// and sounding into it is left out (a pickup); every clip file ends at its length, holds no event after it and no
// event at it except note-offs and the end of track, pairs every note, and carries the song's tempo and meter in force
// at the start (at local 0) and the changes inside at local ticks.
static void checkClips(const fs::path& folder, const JValue& meta, const SmfFile& song, const std::vector<Event>& cond, int ppq,
                std::vector<std::string>& bad) {
    auto expect = [&](const std::string& what, const Py& got, const Py& want) {
        if (!pyEq(got, want)) bad.push_back(what + ": got " + pyRepr(got) + " want " + pyRepr(want));
    };
    const auto tempos = tempoList(cond);
    const auto meters = meterList(cond);
    const bool mutedLeftOut = songLeavesMutedOut(meta, song);
    std::vector<I> exported;
    for (const JValue& st : at(meta, "stems").arr)
        if (!at(st, "file").isNull()) exported.push_back(num(at(st, "index")));
    for (const JValue& k : at(meta, "clips").arr) {
        const std::string tag = "clip " + at(k, "name").s();
        const I sb = num(at(k, "start_bar")), bars = num(at(k, "bars"));
        const I s = num(at(k, "start_tick")), e = num(at(k, "end_tick")), len = num(at(k, "length_ticks"));
        expect(tag + ".start_tick", pi(s), pi(barToTick(sb - 1, meters, ppq)));
        expect(tag + ".end_tick", pi(e), pi(barToTick(sb - 1 + bars, meters, ppq)));
        expect(tag + ".length_ticks", pi(len), pi(e - s));
        std::vector<std::pair<I, I>> wantTempo;
        std::vector<std::tuple<I, int, int>> wantMeter;
        {
            std::pair<I, I> t0{0, 500000};
            for (const auto& [t, us] : tempos)
                if (t <= s) t0 = {0, us};
            wantTempo.push_back(t0);
            for (const auto& [t, us] : tempos)
                if (t > s && t < e) wantTempo.emplace_back(t - s, us);
            std::tuple<I, int, int> m0{0, 4, 4};
            for (const auto& [t, n, d] : meters)
                if (t <= s) m0 = {0, n, d};
            wantMeter.push_back(m0);
            for (const auto& [t, n, d] : meters)
                if (t > s && t < e) wantMeter.emplace_back(t - s, n, d);
        }
        std::map<I, std::string> files;
        for (const JValue& f : at(k, "files").arr) files[num(at(f, "track"))] = at(f, "file").s();
        std::set<I> empty;
        for (const JValue& x : at(k, "empty").arr) empty.insert(num(x));
        std::vector<Py> wantPickups, wantTails, gotPickups, gotTails;
        for (const JValue& x : at(k, "pickups").arr)
            gotPickups.push_back(Py::tuple({fromJson(at(x, "track")), fromJson(at(x, "pitch")), fromJson(at(x, "start")), fromJson(at(x, "end"))}));
        for (const JValue& x : at(k, "tails").arr)
            gotTails.push_back(Py::tuple({fromJson(at(x, "track")), fromJson(at(x, "pitch")), fromJson(at(x, "start")),
                                          fromJson(at(x, "end")), fromJson(at(x, "cut_end"))}));
        for (I idx : exported) {
            const std::string ttag = tag + " track " + std::to_string(idx);
            std::vector<Span> want;
            for (const auto& [on, off, key, vel] : noteSpans(vitem(song.tracks, songTrackOf(meta, mutedLeftOut, idx)))) {
                if (on >= s && on < e) {
                    want.emplace_back(on - s, std::min(off, e) - s, key, vel);
                    if (off > e) wantTails.push_back(tup({idx, key, on, off, e}));
                } else if (on < s && off > s) {
                    wantPickups.push_back(tup({idx, key, on, off}));
                }
            }
            std::sort(want.begin(), want.end());
            auto fit = files.find(idx);
            if (fit == files.end()) {
                expect(ttag + ".listed_empty", Py::boolean(empty.count(idx) > 0), Py::boolean(true));
                expect(ttag + ".notes_in_region", pi(static_cast<I>(want.size())), pi(0));
                continue;
            }
            SmfFile clip = parseSmf(readText(folder / fs::path(fit->second)));
            expect(ttag + ".tracks", pi(static_cast<I>(clip.tracks.size())), pi(2));
            if (clip.tracks.size() != 2) continue;
            for (std::size_t t = 0; t < 2; ++t) {
                const auto& evs = clip.tracks[t];
                expect(ttag + ".eot" + std::to_string(t), pi(evs.empty() ? -1 : evs.back().tick), pi(len));
                I late = 0;
                for (const Event& x : evs) {
                    const bool eot = x.kind == EvKind::Meta && x.type == 0x2F;
                    if (x.tick > len || (x.tick == len && !eot && x.kind != EvKind::NoteOff)) ++late;
                }
                expect(ttag + ".events_at_or_after_length" + std::to_string(t), pi(late), pi(0));
            }
            std::vector<Span> got;
            try {
                got = noteSpans(clip.tracks[1]);
                std::sort(got.begin(), got.end());
                expect(ttag + ".notes", spansPy(got), spansPy(want));
            } catch (const SmfError& err) {
                bad.push_back(ttag + ": stuck note (" + std::string(err.what()) + ")");
            }
            std::vector<Py> gt, wt, gm, wm;
            for (const auto& [t, us] : tempoList(clip.tracks[0])) gt.push_back(tup({t, us}));
            for (const auto& [t, us] : wantTempo) wt.push_back(tup({t, us}));
            for (const auto& [t, n, d] : meterList(clip.tracks[0])) gm.push_back(tup({t, n, d}));
            for (const auto& [t, n, d] : wantMeter) wm.push_back(tup({t, n, d}));
            expect(ttag + ".tempos", Py::list(gt), Py::list(wt));
            expect(ttag + ".meters", Py::list(gm), Py::list(wm));
        }
        expect(tag + ".pickups", Py::list(gotPickups), Py::list(wantPickups));
        expect(tag + ".tails", Py::list(gotTails), Py::list(wantTails));
    }
}

ProductionResult checkExport(const std::string& folderArg, const JValue* project, const JValue* lanesDoc) {
    fs::path folder(folderArg);
    JValue meta = parseJson(readText(folder / "stems.json"));
    ProductionResult res;
    auto& bad = res.bad;
    auto expect = [&](const std::string& what, const Py& got, const Py& want) {
        if (!pyEq(got, want)) bad.push_back(what + ": got " + pyRepr(got) + " want " + pyRepr(want));
    };

    expect("format", get(meta, "format"), Py::str("mg.stems"));
    Py version = get(meta, "version");
    // MG-1040: version 3 adds the clips array; versions 1 and 2 keep their checks and texts.
    if (!pyEq(version, pi(1)) && !pyEq(version, pi(2)) && !pyEq(version, pi(3)))
        bad.push_back("version: got " + pyRepr(version) + " want 1, 2 or 3");
    const bool v3 = pyEq(version, pi(3));
    bool v2 = pyEq(version, pi(2)) || v3;
    if (v2) {
        Py sev = get(meta, "smf_export_version");
        if (!pyEq(sev, pi(2)) && !pyEq(sev, pi(3)))
            bad.push_back("smf_export_version: got " + pyRepr(sev) + " want 2 or 3");
    }
    int ppq = static_cast<int>(num(at(meta, "ppq")));
    const JValue& songMeta = at(meta, "song");
    std::string songBytes = readText(folder / fs::path(at(songMeta, "file").s()));
    expect("song.sha256", Py::str(sha256Hex(songBytes)), fromJson(at(songMeta, "sha256")));
    expect("song.bytes", pi(static_cast<I>(songBytes.size())), fromJson(at(songMeta, "bytes")));
    SmfFile song = parseSmf(songBytes);
    expect("song.format", pi(song.format), pi(1));
    expect("song.division", pi(song.division), fromJson(at(meta, "ppq")));
    expect("song.tracks", pi(static_cast<I>(song.tracks.size())), fromJson(at(songMeta, "tracks")));
    const std::vector<Event>& cond = vitem(song.tracks, 0);
    auto tempos = tempoList(cond);
    auto meters = meterList(cond);
    {
        std::vector<Py> got, want;
        for (const JValue& t : at(meta, "tempos").arr)
            got.push_back(Py::tuple({fromJson(at(t, "tick")), fromJson(at(t, "us_per_quarter"))}));
        for (auto [t, us] : tempos) want.push_back(tup({t, us}));
        expect("tempos", Py::list(got), Py::list(want));
        got.clear();
        want.clear();
        for (const JValue& m : at(meta, "meters").arr)
            got.push_back(Py::tuple({fromJson(at(m, "tick")), fromJson(at(m, "numerator")), fromJson(at(m, "denominator"))}));
        for (auto [t, n, d] : meters) want.push_back(tup({t, n, d}));
        expect("meters", Py::list(got), Py::list(want));
    }
    I end = vitem(cond, -1).tick;
    expect("end_tick", fromJson(at(meta, "end_tick")), pi(end));
    if (std::fabs(at(meta, "duration_seconds").d() - secondsAt(end, tempos, ppq)) > 1e-6)
        bad.push_back("duration_seconds mismatch");
    const JValue& amap = at(at(meta, "options"), "articulation_map");
    std::set<I> ksPitches;
    for (const auto& [name, e] : at(amap, "entries").obj)
        if (at(e, "mode").kind == JValue::Kind::String && e["mode"].str == "keyswitch") ksPitches.insert(num(at(e, "pitch")));
    std::vector<std::pair<Py, const JValue*>> lanesByTrack;  // (track key, lane) in document order
    if (lanesDoc)
        for (const JValue& lane : at(*lanesDoc, "lanes").arr) lanesByTrack.emplace_back(fromJson(at(lane, "track")), &lane);

    const bool mutedLeftOut = songLeavesMutedOut(meta, song);
    I notesTotal = 0, ksTotal = 0, laneTotal = 0;
    int files = 0;
    for (const JValue& s : at(meta, "stems").arr) {
        I idx = num(at(s, "index"));
        std::string tag = "stem " + std::to_string(idx);
        const JValue* ptrack = project ? &item(at(*project, "tracks"), idx - 1) : nullptr;
        if (at(s, "file").isNull()) {
            if (ptrack) {
                const bool byOption = mutedLeftOut && truthy(at(*ptrack, "muted"));  // the option decides before "empty"
                Py reason = byOption ? Py::str("muted")
                          : (!truthy(at(*ptrack, "notes")) && !truthy(at(*ptrack, "controls")))
                                ? Py::str("empty")
                                : (truthy(at(*ptrack, "muted")) ? Py::str("muted") : Py::none());
                expect(tag + ".excluded", fromJson(at(s, "excluded")), reason);
            }
            continue;
        }
        ++files;
        std::string data = readText(folder / fs::path(at(s, "file").s()));
        expect(tag + ".sha256", Py::str(sha256Hex(data)), fromJson(at(s, "sha256")));
        expect(tag + ".bytes", pi(static_cast<I>(data.size())), fromJson(at(s, "bytes")));
        SmfFile stem = parseSmf(data);
        expect(tag + ".tracks", pi(static_cast<I>(stem.tracks.size())), pi(2));
        const I place = songTrackOf(meta, mutedLeftOut, idx);
        if (v2) {
            expect(tag + ".conductor_events", Py::boolean(stripNames(vitem(stem.tracks, 0)) == stripNames(cond)), Py::boolean(true));
            auto names = trackNames(vitem(stem.tracks, 0));
            auto part = trackNames(vitem(song.tracks, place));
            expect(tag + ".first_track_name", firstName(names), firstName(part));
        } else {
            expect(tag + ".conductor_chunk", Py::boolean(vitem(stem.chunks, 0) == vitem(song.chunks, 0)), Py::boolean(true));
        }
        expect(tag + ".track_chunk", Py::boolean(vitem(stem.chunks, 1) == vitem(song.chunks, place)), Py::boolean(true));
        const std::vector<Event>& trk = vitem(stem.tracks, 1);
        expect(tag + ".eot", pi(vitem(trk, -1).tick), pi(end));
        std::vector<const Event*> chan;
        for (const Event& e : trk)
            if (e.isChannel()) chan.push_back(&e);
        {
            std::set<I> chs;
            for (const Event* e : chan) chs.insert(e->ch);
            std::vector<Py> got;
            for (I c : chs) got.push_back(pi(c));
            const JValue& sc = at(s, "channel");
            Py want = sc.isInt ? pi(num(sc) - 1) : Py::real(sc.d() - 1);
            expect(tag + ".channel", Py::list(got), Py::list({want}));
        }
        std::vector<Span> spans = noteSpans(trk);
        if (v2) {
            std::map<std::pair<int, int>, I> active;
            I overl = 0;
            for (const Event& e : trk) {
                std::pair<int, int> k{e.ch, e.key};
                if (e.kind == EvKind::NoteOn) {
                    if (active[k] != 0) ++overl;
                    active[k] += 1;
                } else if (e.kind == EvKind::NoteOff && active.count(k) && active[k] != 0) {
                    active[k] -= 1;
                }
            }
            expect(tag + ".same_key_overlaps", pi(overl), pi(0));
        }
        bool applyMap = at(s, "articulation").kind == JValue::Kind::String && s["articulation"].str == "applied";
        std::vector<Span> musical, keys;
        for (const Span& x : spans) (applyMap && ksPitches.count(std::get<2>(x)) ? keys : musical).push_back(x);
        expect(tag + ".note_count", fromJson(at(s, "note_count")), pi(static_cast<I>(musical.size())));
        expect(tag + ".keyswitch_count", fromJson(at(s, "keyswitch_count")), pi(static_cast<I>(keys.size())));
        Py pmin = Py::none(), pmax = Py::none();
        if (!musical.empty()) {
            I lo = std::get<2>(musical[0]), hi = lo;
            for (const Span& x : musical) { lo = std::min<I>(lo, std::get<2>(x)); hi = std::max<I>(hi, std::get<2>(x)); }
            pmin = pi(lo);
            pmax = pi(hi);
        }
        expect(tag + ".pitch_min", fromJson(at(s, "pitch_min")), pmin);
        expect(tag + ".pitch_max", fromJson(at(s, "pitch_max")), pmax);
        Py first = Py::none(), last = Py::none();
        if (!chan.empty()) {
            I lo = chan[0]->tick, hi = lo;
            for (const Event* e : chan) { lo = std::min(lo, e->tick); hi = std::max(hi, e->tick); }
            first = pi(lo);
            last = pi(hi);
        }
        expect(tag + ".first_tick", fromJson(at(s, "first_tick")), first);
        expect(tag + ".last_tick", fromJson(at(s, "last_tick")), last);
        if (std::fabs(at(s, "duration_seconds").d() - secondsAt(end, tempos, ppq)) > 1e-6)
            bad.push_back(tag + ".duration_seconds mismatch");
        for (const Event* e : chan)
            if (e->kind == EvKind::Program && e->tick == 0) {
                expect(tag + ".program", fromJson(at(s, "program")), pi(e->value));
                break;
            }
        notesTotal += static_cast<I>(musical.size());
        ksTotal += static_cast<I>(keys.size());
        if (ptrack) {
            const JValue& pn = at(*ptrack, "notes");
            std::vector<std::tuple<I, I, I>> pnotes;
            for (const JValue& n : pn.arr) pnotes.emplace_back(num(item(n, 1)), num(item(n, 3)), num(item(n, 5)));
            if (v2) {
                std::vector<std::tuple<I, I, I, I, I>> in;
                for (const JValue& n : pn.arr)
                    in.emplace_back(num(item(n, 0)), num(item(n, 1)), num(item(n, 2)), num(item(n, 3)),
                                    std::max<I>(1, std::min<I>(127, num(item(n, 4)))));
                auto want = resolveSameKeyOverlaps(in);
                std::sort(want.begin(), want.end());
                std::vector<Py> w;
                for (const auto& [a, b, c, d] : want) w.push_back(tup({a, b, c, d}));
                expect(tag + ".project_notes_v2", Py::list(w), spansPy(musical));
            } else {
                std::vector<std::tuple<I, I, I>> po, mo;
                std::vector<std::pair<I, I>> pr, mr;
                for (const JValue& n : pn.arr) {
                    po.emplace_back(num(item(n, 1)), num(item(n, 3)), num(item(n, 4)));
                    pr.emplace_back(num(item(n, 1)) + num(item(n, 2)), num(item(n, 3)));
                }
                for (const Span& x : musical) {
                    mo.emplace_back(std::get<0>(x), std::get<2>(x), std::get<3>(x));
                    mr.emplace_back(std::get<1>(x), std::get<2>(x));
                }
                std::sort(po.begin(), po.end()); std::sort(mo.begin(), mo.end());
                std::sort(pr.begin(), pr.end()); std::sort(mr.begin(), mr.end());
                auto l3 = [](const std::vector<std::tuple<I, I, I>>& v) {
                    std::vector<Py> o;
                    for (const auto& [a, b, c] : v) o.push_back(tup({a, b, c}));
                    return Py::list(o);
                };
                auto l2 = [](const std::vector<std::pair<I, I>>& v) {
                    std::vector<Py> o;
                    for (const auto& [a, b] : v) o.push_back(tup({a, b}));
                    return Py::list(o);
                };
                expect(tag + ".project_onsets", l3(po), l3(mo));
                expect(tag + ".project_releases", l2(pr), l2(mr));
            }
            if (applyMap) {
                ArticulationExpect ex = expectedArticulation(pnotes, amap);
                std::vector<Py> wk;
                for (const auto& [a, b, c, d] : ex.keyswitches) wk.push_back(tup({a, b, c, d}));
                expect(tag + ".keyswitches", spansPy(keys), Py::list(wk));
                expect(tag + ".keyswitch_clamped", fromJson(at(s, "keyswitch_clamped")), pi(ex.clamped));
                expect(tag + ".mixed_chords", fromJson(at(s, "mixed_chords")), pi(ex.mixed));
                std::vector<std::tuple<I, I, I>> gotCc;
                for (const Event* e : chan)
                    if (e->kind == EvKind::Cc) gotCc.emplace_back(e->tick, e->num, e->value);
                for (const auto& ev : ex.ccs)
                    if (std::find(gotCc.begin(), gotCc.end(), ev) == gotCc.end())
                        bad.push_back(tag + ": articulation controller " +
                                      pyRepr(tup({std::get<0>(ev), std::get<1>(ev), std::get<2>(ev)})) + " missing");
                expect(tag + ".articulation_events", fromJson(at(s, "articulation_events")), pi(static_cast<I>(ex.ccs.size())));
            } else {
                expect(tag + ".keyswitches_absent", spansPy(keys), Py::list({}));
            }
        }
        std::vector<std::pair<std::string, const JValue*>> lanesMeta;  // dict: last value for a repeated target wins
        auto metaFor = [&](const std::string& tgt) -> const JValue* {
            for (auto it = lanesMeta.rbegin(); it != lanesMeta.rend(); ++it)
                if (it->first == tgt) return it->second;
            return nullptr;
        };
        for (const JValue& l : at(s, "lanes").arr) lanesMeta.emplace_back(at(l, "target").s(), &at(l, "events"));
        Py nameKey = ptrack && ptrack->has("name") ? fromJson((*ptrack)["name"]) : Py::none();
        for (const Py& key : {pi(idx), nameKey}) {
            for (const auto& [trackKey, lanePtr] : lanesByTrack) {
                if (!pyEq(trackKey, key)) continue;
                if (trackKey.isNumber() != key.isNumber()) continue;
                const JValue& lane = *lanePtr;
                auto want = laneEvents(lane, ppq, meters);
                std::string tgt = at(lane, "target").s();
                const JValue* lm = metaFor(tgt);
                expect(tag + ".lane " + tgt + " events", lm ? fromJson(*lm) : Py::none(), pi(static_cast<I>(want.size())));
                std::vector<std::pair<I, I>> got;
                for (const Event* e : chan) {
                    if (tgt.rfind("cc:", 0) == 0) {
                        if (e->kind == EvKind::Cc && e->num == std::stoi(tgt.substr(3))) got.emplace_back(e->tick, e->value);
                    } else if (tgt == "pitch_bend") {
                        if (e->kind == EvKind::Bend) got.emplace_back(e->tick, e->value);
                    } else if (e->kind == EvKind::Pressure) {
                        got.emplace_back(e->tick, e->value);
                    }
                }
                for (const auto& ev : want)
                    if (std::find(got.begin(), got.end(), ev) == got.end())
                        bad.push_back(tag + ": lane " + tgt + " event " + pyRepr(tup({ev.first, ev.second})) + " missing");
                laneTotal += static_cast<I>(want.size());
            }
        }
        if (!lanesDoc) {
            I sum = 0;
            bool any = false;
            std::map<std::string, I> dedup;
            for (const auto& [t, v] : lanesMeta) dedup[t] = num(*v);
            for (const auto& [t, v] : dedup) { sum += v; any = any || v > 0; }
            if (any) laneTotal += sum;
        }
    }
    if (v3) checkClips(folder, meta, song, cond, ppq, bad);
    res.files = files;
    res.notes = notesTotal;
    res.keyswitches = ksTotal;
    res.laneEvents = laneTotal;
    return res;
}

}  // namespace oracle
