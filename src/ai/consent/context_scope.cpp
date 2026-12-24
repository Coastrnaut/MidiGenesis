// MG-488 context minimization: scoped, private-aware, metadata-free provider context and the raw-media detector.
// Core module: no Qt, no network, no I/O. See include/midigenesis/ai/context_scope.h.
#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/sent_names.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string_view>

#include "midigenesis/theory/theory.h"

namespace mg::ai {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool inRange(int bar, int start, int end) { return bar >= start && bar < end; }

int songBars(const Composition& c) {
    Tick last = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) last = std::max(last, n.end());
    for (const auto& ch : c.chords) last = std::max(last, ch.start + ch.duration);
    int bars = 1;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    if (last > 0) bars = std::max(bars, c.timeMap.tickToBar(last - 1).bar + 1);
    return bars;
}

// "<role> <n>" by track order, as in the MG-179 summary; the redacted name when the user shares track names.
std::map<StableId, std::string> trackRefs(const Composition& c, const PrivacyPolicy& p, RedactionReport* r) {
    std::map<StableId, std::string> refs;
    std::map<TrackRole, int> perRole;
    for (const auto& t : c.tracks) {
        const std::string byRole = roleName(t.role) + " " + std::to_string(++perRole[t.role]);
        const std::string name = p.shareTrackNames ? nameForProvider(t.name, p, r) : std::string();
        refs[t.id] = name.empty() ? byRole : name;
    }
    return refs;
}

bool privateNote(const Composition& c, StableId track, const Note& n, const std::vector<PrivateRegion>& regions, int totalBars) {
    const int bar = c.timeMap.tickToBar(n.start).bar;
    for (const auto& reg : regions) {
        if (reg.track != 0 && reg.track != track) continue;
        const int end = reg.bars > 0 ? reg.startBar + reg.bars : totalBars + 1;
        if (inRange(bar, reg.startBar, end)) return true;
    }
    return false;
}

// MG-1306: the harmony roles (the harmony-role rule of the harmony specialist: pad, piano, chords, strings).
bool harmonyRole(TrackRole r) { return r == TrackRole::Pad || r == TrackRole::Piano || r == TrackRole::Chords || r == TrackRole::Strings; }

bool regionCovers(const PrivateRegion& reg, StableId track, int bar, int totalBars) {
    if (reg.track != 0 && reg.track != track) return false;
    const int end = reg.bars > 0 ? reg.startBar + reg.bars : totalBars + 1;
    return inRange(bar, reg.startBar, end);
}

// MG-1306: the bars of [start, end) whose harmony is withheld. A harmony track covers bar k when a note sounds in it;
// a covering note is private when its track is private or a private region of its track covers bar k.
std::vector<int> harmonyWithheldBars(const Composition& c, const ContextScope& scope, const std::set<StableId>& priv, int start,
                                     int end, int totalBars) {
    std::vector<int> out;
    for (int k = start; k < end; ++k) {
        const Tick a = c.timeMap.barToTick(k), b = c.timeMap.barToTick(k + 1);
        bool privateCover = false, sharedCover = false;
        for (const auto& t : c.tracks) {
            if (!harmonyRole(t.role)) continue;
            bool sounds = false;
            for (const auto& n : t.notes)
                if (n.start < b && n.end() > a) { sounds = true; break; }
            if (!sounds) continue;
            bool regionPrivate = false;
            for (const auto& reg : scope.privateRegions) regionPrivate = regionPrivate || regionCovers(reg, t.id, k, totalBars);
            if (priv.count(t.id) || regionPrivate) privateCover = true;
            else sharedCover = true;
        }
        if (privateCover && !sharedCover) out.push_back(k);
    }
    return out;
}

// 1-based runs: "2-4, 7".
std::string barRuns(const std::vector<int>& bars) {
    std::string s;
    for (std::size_t i = 0; i < bars.size();) {
        std::size_t j = i;
        while (j + 1 < bars.size() && bars[j + 1] == bars[j] + 1) ++j;
        s += (s.empty() ? "" : ", ") + std::to_string(bars[i] + 1);
        if (j > i) s += "-" + std::to_string(bars[j] + 1);
        i = j + 1;
    }
    return s;
}

}  // namespace

std::vector<std::string> localExclusionMarkers(const Composition& c, const ContextScope& scope) {
    std::vector<std::string> out;
    const int total = songBars(c);
    const std::set<StableId> priv(scope.privateTracks.begin(), scope.privateTracks.end());
    for (const auto& t : c.tracks)
        if (priv.count(t.id)) out.push_back("Private track '" + t.name + "': not sent (" + std::to_string(t.notes.size()) + " notes)");
    for (const auto& reg : scope.privateRegions) {
        std::string name = "every track";
        std::size_t n = 0;
        for (const auto& t : c.tracks) {
            if (reg.track != 0 && reg.track != t.id) continue;
            if (reg.track != 0) name = t.name;
            for (const auto& note : t.notes)
                if (regionCovers(reg, t.id, c.timeMap.tickToBar(note.start).bar, total)) ++n;
        }
        const int last = reg.bars > 0 ? reg.startBar + reg.bars : total;
        out.push_back("Private part of '" + name + "', bars " + std::to_string(reg.startBar + 1) + "-" + std::to_string(last) + ": not sent (" +
                      std::to_string(n) + " notes)");
    }
    return out;
}

// MG-2531: the builder's own bar count and track references, for the excluded-bar listing (same code, so no drift).
int contextSongBars(const Composition& c) { return songBars(c); }
std::map<StableId, std::string> contextTrackRefs(const Composition& c, const PrivacyPolicy& p) {
    RedactionReport ignored;
    return trackRefs(c, p, &ignored);
}

Result<ScopedContext> buildScopedContext(const Composition& c, const ContextScope& scope, const PrivacyPolicy& policy) {
    if (scope.tracks.empty()) return fail("context.empty_selection", "select at least one track to share");
    if (scope.startBar < 0 || scope.bars < 0) return fail("context.bad_range", "the bar range must start at bar 0 or later");
    if (scope.maxNotes < 1 || scope.maxNotes > kMaxContextNotes) return fail("context.bad_limits", "the note limit must be 1..20000");
    if (scope.constraints.size() > kMaxContextConstraints) return fail("context.bad_limits", "at most 16 constraints can be shared");
    std::set<StableId> known;
    for (const auto& t : c.tracks) known.insert(t.id);
    for (auto id : scope.tracks)
        if (!known.count(id)) return fail("context.unknown_track", "the selection names a track that is not in the song");
    for (const auto& reg : scope.privateRegions)
        if (reg.startBar < 0 || reg.bars < 0) return fail("context.bad_range", "a private region has an invalid bar range");

    ScopedContext out;
    RedactionReport& rep = out.report;
    const int total = songBars(c);
    const int start = std::min(scope.startBar, total);
    const int end = scope.bars > 0 ? std::min(scope.startBar + scope.bars, total) : total;
    const Tick a = c.timeMap.barToTick(start), b = c.timeMap.barToTick(end);
    const std::set<StableId> selected(scope.tracks.begin(), scope.tracks.end());
    const std::set<StableId> priv(scope.privateTracks.begin(), scope.privateTracks.end());
    const auto refs = trackRefs(c, policy, &rep);

    Json ctx = Json::object();
    Json sc = Json::object();
    sc["startBar"] = start;
    sc["bars"] = end - start;
    sc["wider"] = scope.widerContext;
    ctx["scope"] = sc;
    const auto meter = c.timeMap.meterAtBar(start);
    Json music = Json::object();
    music["tempo"] = std::round(c.timeMap.bpmAt(a) * 100.0) / 100.0;
    music["meter"] = std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator);
    music["key"] = theory::spellPitchClass(c.key.tonic, false) + " " + plainValue(c.key.scale);
    music["ppq"] = c.timeMap.ppq();
    ctx["music"] = music;
    if (policy.shareTitle) ctx["title"] = nameForProvider(c.title, policy, &rep);  // metadata is never read

    // Selected, non-private tracks: notes starting inside [start, end), minus private regions, deterministic order.
    struct Item {
        std::size_t track;
        const Note* note;
    };
    std::vector<std::pair<const Track*, std::vector<const Note*>>> shared;
    for (const auto& t : c.tracks) {
        if (!selected.count(t.id)) continue;
        if (priv.count(t.id)) {
            ++out.withheldPrivateTracks;
            continue;
        }
        std::vector<const Note*> notes;
        for (const auto& n : t.notes) {
            if (n.start < a || n.start >= b) continue;
            if (privateNote(c, t.id, n, scope.privateRegions, total)) {
                ++out.withheldPrivateNotes;
                continue;
            }
            notes.push_back(&n);
        }
        std::sort(notes.begin(), notes.end(), [](const Note* x, const Note* y) {
            if (x->start != y->start) return x->start < y->start;
            if (x->pitch != y->pitch) return x->pitch < y->pitch;
            return x->id < y->id;
        });
        shared.emplace_back(&t, std::move(notes));
    }
    // Truncation: keep the earliest notes across tracks (start, pitch, id), mark the context truncated.
    std::size_t totalNotes = 0;
    for (const auto& s : shared) totalNotes += s.second.size();
    if (totalNotes > scope.maxNotes) {
        std::vector<std::pair<std::size_t, const Note*>> all;
        for (std::size_t i = 0; i < shared.size(); ++i)
            for (const Note* n : shared[i].second) all.emplace_back(i, n);
        std::sort(all.begin(), all.end(), [](const auto& x, const auto& y) {
            if (x.second->start != y.second->start) return x.second->start < y.second->start;
            if (x.second->pitch != y.second->pitch) return x.second->pitch < y.second->pitch;
            return x.second->id < y.second->id;
        });
        all.resize(scope.maxNotes);
        for (auto& s : shared) s.second.clear();
        for (const auto& [i, n] : all) shared[i].second.push_back(n);
        out.truncated = true;
    }
    Json tracks = Json::array();
    for (const auto& [t, notes] : shared) {
        Json tj = Json::object();
        tj["ref"] = refs.at(t->id);
        tj["role"] = roleName(t->role);
        tj["locked"] = t->locked;
        Json nj = Json::array();
        for (const Note* n : notes) {
            const auto pos = c.timeMap.tickToBar(n->start);
            Json row = Json::array();
            row.push(pos.bar);
            row.push(static_cast<std::int64_t>(pos.tickInBar));
            row.push(static_cast<std::int64_t>(n->duration));
            row.push(n->pitch);
            row.push(n->velocity);
            row.push(n->locked || t->locked);
            nj.push(std::move(row));
            ++out.sharedNotes;
            if (n->locked || t->locked) ++out.lockedNotes;
        }
        tj["notes"] = std::move(nj);
        tracks.push(std::move(tj));
        ++out.sharedTracks;
    }
    ctx["tracks"] = std::move(tracks);

    // MG-1306: a chord entry overlapping a bar whose harmony is withheld is left out whole (privacy wins).
    const std::vector<int> harmonyBars = harmonyWithheldBars(c, scope, priv, start, end, total);
    auto overlapsWithheld = [&](const ChordEvent& ch) {
        const Tick to = ch.start + std::max<Tick>(ch.duration, 1);
        for (int k : harmonyBars)
            if (ch.start < c.timeMap.barToTick(k + 1) && to > c.timeMap.barToTick(k)) return true;
        return false;
    };
    Json chords = Json::array();
    int lockedChords = 0;
    for (const auto& ch : c.chords) {
        if (ch.start >= b || ch.start + std::max<Tick>(ch.duration, 1) <= a) continue;
        if (!harmonyBars.empty() && overlapsWithheld(ch)) {
            ++out.withheldChords;
            continue;
        }
        Json cj = Json::object();
        cj["bar"] = c.timeMap.tickToBar(ch.start).bar;
        cj["symbol"] = redactText(plainValue(ch.symbol), policy, &rep);
        cj["roman"] = redactText(plainValue(ch.roman), policy, &rep);
        cj["locked"] = ch.locked;
        if (ch.estimated) cj["estimated"] = true;  // MG-1602
        if (ch.locked) ++lockedChords;
        chords.push(std::move(cj));
    }
    ctx["chords"] = std::move(chords);

    auto sectionJson = [&](const Section& s) {
        Json sj = Json::object();
        sj["label"] = nameForProvider(s.label, policy, &rep);
        sj["type"] = nameForProvider(s.type, policy, &rep);
        sj["startBar"] = s.startBar;
        sj["bars"] = s.bars;
        sj["energy"] = std::round(s.energy * 100.0) / 100.0;
        sj["locked"] = s.locked;
        return sj;
    };
    Json sections = Json::array();
    Json lockedSections = Json::array();
    for (const auto& s : c.sections) {
        if (s.startBar >= end || s.startBar + std::max(s.bars, 1) <= start) continue;
        sections.push(sectionJson(s));
        if (s.locked) lockedSections.push(nameForProvider(s.label, policy, &rep));
    }
    ctx["sections"] = std::move(sections);

    Json cons = Json::object();
    Json lockedTracks = Json::array();
    for (const auto& t : c.tracks)
        if (t.locked && !priv.count(t.id)) lockedTracks.push(refs.at(t.id));  // references only, never notes
    cons["lockedTracks"] = std::move(lockedTracks);
    cons["lockedSections"] = std::move(lockedSections);
    cons["lockedNotes"] = out.lockedNotes;
    cons["lockedChords"] = lockedChords;
    Json user = Json::array();
    for (const auto& text : scope.constraints) {
        std::string t = redactText(text, policy, &rep);
        if (t.size() > kMaxConstraintChars) {
            t.resize(kMaxConstraintChars);
            rep.truncated = true;
        }
        user.push(std::move(t));
    }
    cons["user"] = std::move(user);
    ctx["constraints"] = std::move(cons);

    if (scope.widerContext) {
        out.wider = true;
        Json song = Json::object();
        Json all = Json::array();
        for (const auto& s : c.sections) all.push(sectionJson(s));
        song["sections"] = std::move(all);
        Json others = Json::array();
        for (const auto& t : c.tracks) {
            if (selected.count(t.id)) continue;
            if (priv.count(t.id)) {
                ++out.withheldPrivateTracks;
                continue;
            }
            int lo = 127, hi = 0, count = 0;
            for (const auto& n : t.notes) {
                if (privateNote(c, t.id, n, scope.privateRegions, total)) continue;  // private regions stay out of summaries
                lo = std::min(lo, n.pitch);
                hi = std::max(hi, n.pitch);
                ++count;
            }
            Json oj = Json::object();
            oj["ref"] = refs.at(t.id);
            oj["role"] = roleName(t.role);
            oj["notes"] = count;
            oj["low"] = count ? lo : 0;
            oj["high"] = count ? hi : 0;
            others.push(std::move(oj));
        }
        song["otherTracks"] = std::move(others);
        ctx["song"] = std::move(song);
    }
    Json withheld = Json::object();
    withheld["privateTracks"] = out.withheldPrivateTracks;
    withheld["privateNotes"] = out.withheldPrivateNotes;
    if (!harmonyBars.empty()) {  // MG-1306; absent otherwise, so such requests stay byte-identical
        const std::string runs = barRuns(harmonyBars);
        Json hj = Json::object();
        hj["bars"] = runs;
        hj["chords"] = static_cast<std::int64_t>(out.withheldChords);
        hj["statement"] = "Harmony of bars " + runs + " is not shared: the harmony track is private. Do not assume chords for these bars.";
        withheld["harmony"] = std::move(hj);
    }
    ctx["withheld"] = std::move(withheld);
    ctx["truncated"] = out.truncated;
    out.text = ctx.dump();
    out.context = std::move(ctx);
    return out;
}

namespace {

bool isB64(unsigned char ch) { return std::isalnum(ch) || ch == '+' || ch == '/' || ch == '='; }

std::optional<std::string> scan(std::string_view s) {
    // data: URI with a media type (data:audio/wav;base64,... or data:application/octet-stream,...)
    for (std::size_t i = s.find("data:"); i != std::string_view::npos; i = s.find("data:", i + 1)) {
        const std::size_t semi = s.find_first_of(";,", i + 5);
        const std::size_t slash = s.find('/', i + 5);
        if (semi != std::string_view::npos && slash != std::string_view::npos && slash < semi && semi - i < 80) {
            bool token = true;
            for (std::size_t k = i + 5; k < semi; ++k) {
                const auto ch = static_cast<unsigned char>(s[k]);
                token = token && (std::isalnum(ch) || ch == '/' || ch == '-' || ch == '+' || ch == '.');
            }
            if (token) return "data_uri";
        }
    }
    {
        std::string lower(s.substr(0, std::min<std::size_t>(s.size(), 1 << 20)));
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (lower.find("file:/") != std::string::npos) return "file_uri";
    }
    std::size_t run = 0;
    for (unsigned char ch : s) {
        run = isB64(ch) ? run + 1 : 0;
        if (run >= kRawMediaBase64Run) return "base64";
    }
    for (std::size_t i = s.find("RIFF"); i != std::string_view::npos; i = s.find("RIFF", i + 1)) {
        const auto w = s.substr(i, 16);
        if (w.find("WAVE") != std::string_view::npos || w.find("AVI ") != std::string_view::npos) return "signature";
    }
    for (std::string_view sig : {std::string_view("MThd"), std::string_view("OggS"), std::string_view("fLaC")})
        if (s.find(sig) != std::string_view::npos) return "signature";
    for (std::size_t i = s.find("ID3"); i != std::string_view::npos; i = s.find("ID3", i + 1))
        if (i + 3 < s.size() && static_cast<unsigned char>(s[i + 3]) >= 2 && static_cast<unsigned char>(s[i + 3]) <= 4) return "signature";
    if (s.find('\0') != std::string_view::npos) return "binary";  // after signatures: a file header names the format
    return std::nullopt;
}

}  // namespace

std::optional<std::string> rawMediaViolation(const StructuredRequest& req) {
    if (auto v = scan(req.system)) return v;
    for (const auto& t : req.turns) {
        if (auto v = scan(t.text)) return v;
        for (const auto& r : t.toolResults)
            if (auto v = scan(r.content)) return v;
    }
    return std::nullopt;
}

// ---- MG-2480 shared-field rows ----

namespace {
void addRow(std::vector<SharedFieldRow>& rows, std::string field, std::string covers, std::int64_t count) {
    if (count <= 0) return;
    rows.push_back({std::move(field), std::move(covers), count});
}
std::int64_t arraySize(const Json& j) { return j.isArray() ? static_cast<std::int64_t>(j.size()) : 0; }
}  // namespace

std::vector<SharedFieldRow> scopedContextFields(const Json& ctx) {
    std::vector<SharedFieldRow> rows;
    if (!ctx.isObject()) return rows;
    const Json& music = ctx["music"];
    if (music.contains("tempo")) addRow(rows, "tempo", "the song's tempo", 1);
    if (music.contains("meter")) addRow(rows, "metre", "the song's metre", 1);
    if (music.contains("key")) addRow(rows, "key", "the song's key", 1);
    if (ctx.contains("title")) addRow(rows, "title", "the song's title", 1);
    const Json& sc = ctx["scope"];
    const std::int64_t start = sc["startBar"].asInt(0), bars = sc["bars"].asInt(0);
    const std::string barText = "bars " + std::to_string(start + 1) + "-" + std::to_string(start + bars);
    std::int64_t notes = 0;
    std::string refs;
    for (const auto& t : ctx["tracks"].isArray() ? ctx["tracks"].asArray() : JsonArray{}) {
        const std::int64_t n = arraySize(t["notes"]);
        if (n == 0) continue;
        notes += n;
        refs += (refs.empty() ? "" : ", ") + (t["ref"].isString() ? t["ref"].asString() : std::string("track"));
    }
    addRow(rows, "note_events", "note events of " + refs + ", " + barText, notes);
    addRow(rows, "chords", "chords in " + barText, arraySize(ctx["chords"]));
    addRow(rows, "sections", "sections overlapping " + barText, arraySize(ctx["sections"]));
    const Json& cons = ctx["constraints"];
    const std::int64_t locks = arraySize(cons["lockedTracks"]) + arraySize(cons["lockedSections"]) + cons["lockedNotes"].asInt(0) +
                               cons["lockedChords"].asInt(0);
    addRow(rows, "locks", "locks as constraints (locked tracks elsewhere by reference only)", locks);
    addRow(rows, "constraints", "your constraints (redacted)", arraySize(cons["user"]));
    const Json& song = ctx["song"];
    addRow(rows, "song_sections", "summaries of every section (wider context)", arraySize(song["sections"]));
    addRow(rows, "track_summaries", "other tracks by role, note count and range, never their notes (wider context)", arraySize(song["otherTracks"]));
    const Json& w = ctx["withheld"];
    const std::int64_t pt = w["privateTracks"].asInt(0), pn = w["privateNotes"].asInt(0);
    addRow(rows, "withheld", "private, counted only: " + std::to_string(pt) + " track(s), " + std::to_string(pn) + " note(s)", pt + pn);
    if (w["harmony"].isObject())  // MG-1306: shown even when no chord entry was withheld (the statement is sent)
        rows.push_back({"harmony", w["harmony"]["statement"].asString(), w["harmony"]["chords"].asInt(0)});
    return rows;
}

std::vector<SharedFieldRow> summaryContextFields(std::string_view text) {
    std::vector<SharedFieldRow> rows;
    std::int64_t tempo = 0, metre = 0, key = 0, title = 0, sections = 0, chords = 0, tracks = 0;
    enum class Part { None, Sections, Tracks } part = Part::None;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        const std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        auto starts = [&](std::string_view p) { return line.substr(0, p.size()) == p; };
        if (starts("tempo: ")) tempo = 1;
        else if (starts("meter: ")) metre = 1;
        else if (starts("key: ")) key = 1;
        else if (starts("title: ")) title = line != "title: (title withheld)" ? 1 : 0;
        else if (line == "sections:") part = Part::Sections;
        else if (line == "tracks:") part = Part::Tracks;
        else if (starts("- ") && part == Part::Sections) {
            ++sections;
            const std::size_t c = line.find(" chords:");
            if (c != std::string_view::npos) {
                std::string_view rest = line.substr(c + 8);
                for (std::size_t i = 0; i < rest.size();) {
                    while (i < rest.size() && rest[i] == ' ') ++i;
                    if (i >= rest.size()) break;
                    ++chords;
                    while (i < rest.size() && rest[i] != ' ') ++i;
                }
            }
        } else if (starts("- ") && part == Part::Tracks) ++tracks;
    }
    addRow(rows, "tempo", "the song's tempo", tempo);
    addRow(rows, "metre", "the song's metre", metre);
    addRow(rows, "key", "the song's key", key);
    addRow(rows, "title", "the song's title", title);
    addRow(rows, "chords", "chord numerals of every section", chords);
    addRow(rows, "sections", "every section", sections);
    addRow(rows, "track_summaries", "every track by role, note count and range, never its notes", tracks);
    return rows;
}

std::string sharedFieldsText(const std::vector<SharedFieldRow>& rows) {
    std::string out;
    for (const auto& r : rows) out += r.field + ": " + r.covers + " (" + std::to_string(r.count) + ")\n";
    return out;
}

}  // namespace mg::ai
