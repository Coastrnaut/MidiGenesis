// MG-3596 (design v2 F3): chart_patch. Contract: specs/3596-mg-3596-chart-patch/contracts/chart-patch.md; the design
// decisions are numbered as in specs/3596-mg-3596-chart-patch/plan.md.
#include "midigenesis/orchestration/chart_patch.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <tuple>

#include "chart_patch_internal.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/chart_project.h"

namespace mg::orch::chartpatch {

namespace cp = ws::chartproj;
using chart::Dialect;

namespace {

struct Line {
    std::size_t begin = 0, bodyEnd = 0, end = 0;  // [begin, bodyEnd) the body, [bodyEnd, end) the line end
};
std::vector<Line> linesOf(std::string_view t) {
    std::vector<Line> out;
    std::size_t i = 0, start = 0;
    while (i < t.size()) {
        if (t[i] == '\n' || t[i] == '\r') {
            const std::size_t len = (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ? 2 : 1;
            out.push_back({start, i, i + len});
            i += len;
            start = i;
        } else {
            ++i;
        }
    }
    if (start < t.size()) out.push_back({start, t.size(), t.size()});
    return out;
}

// The code of a line as the reader sees it: comment cut and stripped; "" for blank, comment, fence and '#' lines.
std::string codeOf(std::string_view body) {
    const std::string ln = chart::py::strip(chart::py::cutComment(body));
    if (ln.empty() || ln.rfind("```", 0) == 0 || ln[0] == '#') return {};
    return ln;
}
bool endOfSong(const std::string& code) {
    std::string up = code;
    for (auto& c : up)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return up == "END OF SONG";
}
bool headerWord(const std::string& word, bool funk, bool inSection) {
    static const std::vector<std::string> ind = {"SONG", "TEMPO", "METRE", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    static const std::vector<std::string> fk = {"SONG", "TEMPO", "METRE", "SWING", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    const auto& head = funk ? fk : ind;
    if (std::find(head.begin(), head.end(), word) == head.end()) return false;
    const bool sectionWord = word == "TEMPO" || word == "METRE" || (funk && word == "SWING");
    return !(inSection && sectionWord);
}
std::string blockName(const std::string& kind, const std::string& rest) {
    if (kind == "SECTION" && !rest.empty() && rest[0] == '"') {
        const auto q = rest.find('"', 1);
        return q == std::string::npos ? rest.substr(1) : rest.substr(1, q - 1);
    }
    return chart::py::partition(rest, " ").head;
}

const char* lineEndOf(std::string_view text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') return (i + 1 < text.size() && text[i + 1] == '\n') ? "\r\n" : "\r";
        if (text[i] == '\n') return "\n";
    }
    return "\n";
}

std::string metaOf(const Composition& c, const char* key) {
    auto it = c.metadata.find(key);
    return it == c.metadata.end() ? std::string() : it->second;
}

}  // namespace

// ---------------- blocks ----------------

std::vector<BlockSpan> blocksOf(std::string_view text, Dialect dialect) {
    const bool funk = dialect == Dialect::Funk;
    const auto lines = linesOf(text);
    std::vector<BlockSpan> out;
    bool open = false, inSection = false;
    BlockSpan cur;
    int lastCode = 0;  // last line with code in the open block
    const auto close = [&]() {
        if (!open) return;
        cur.lastLine = lastCode;
        cur.end = lines[static_cast<std::size_t>(lastCode - 1)].bodyEnd;
        out.push_back(cur);
        open = false;
    };
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const int n = static_cast<int>(i) + 1;
        const std::string code = codeOf(text.substr(lines[i].begin, lines[i].bodyEnd - lines[i].begin));
        if (code.empty()) continue;
        if (endOfSong(code)) break;
        const auto p = chart::py::partition(code, " ");
        if (headerWord(p.head, funk, inSection)) {
            close();
            inSection = false;
            if (p.head == "PAT" || p.head == "SECTION") {
                open = true;
                inSection = p.head == "SECTION";
                cur = BlockSpan{};
                cur.ref = {p.head, blockName(p.head, chart::py::strip(p.tail))};
                cur.firstLine = n;
                cur.begin = lines[i].begin;
                lastCode = n;
            }
            continue;
        }
        if (open) lastCode = n;
    }
    close();
    return out;
}

Result<BlockSpan> findBlock(std::string_view text, Dialect dialect, const BlockRef& ref) {
    using R = Result<BlockSpan>;
    std::vector<BlockSpan> hits;
    for (auto& b : blocksOf(text, dialect))
        if (b.ref == ref) hits.push_back(b);
    if (hits.empty()) return R::fail("chart.patch.block_missing", "the source has no block " + ref.kind + " " + ref.name);
    if (hits.size() > 1)
        return R::fail("chart.patch.block_ambiguous", "the source has " + std::to_string(hits.size()) + " blocks " + ref.kind + " " + ref.name +
                                                          " (lines " + std::to_string(hits[0].firstLine) + " and " + std::to_string(hits[1].firstLine) + ")");
    return hits[0];
}

std::string blockText(std::string_view text, const BlockSpan& b) { return std::string(text.substr(b.begin, b.end - b.begin)); }

std::string spliceBlock(std::string_view text, const BlockSpan& b, std::string_view newBlock) {
    const std::string eol = lineEndOf(text);
    std::string body;
    const auto lines = linesOf(newBlock);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) body += eol;
        body += newBlock.substr(lines[i].begin, lines[i].bodyEnd - lines[i].begin);
    }
    return std::string(text.substr(0, b.begin)) + body + std::string(text.substr(b.end));
}

Result<BlockSpan> singleBlock(std::string_view fragment, Dialect dialect, const BlockRef* ref) {
    using R = Result<BlockSpan>;
    const bool funk = dialect == Dialect::Funk;
    const auto lines = linesOf(fragment);
    int headers = 0;
    bool inSection = false, before = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string code = codeOf(fragment.substr(lines[i].begin, lines[i].bodyEnd - lines[i].begin));
        if (code.empty()) continue;
        if (endOfSong(code)) return R::fail("chart.patch.block_shape", "the new block holds END OF SONG");
        const auto p = chart::py::partition(code, " ");
        if (headerWord(p.head, funk, inSection)) {
            if (p.head != "PAT" && p.head != "SECTION")
                return R::fail("chart.patch.block_shape", "the new text holds a " + p.head + " line; a block is one PAT or SECTION");
            ++headers;
            inSection = p.head == "SECTION";
            continue;
        }
        if (headers == 0) before = true;
    }
    if (headers != 1 || before) return R::fail("chart.patch.block_shape", "the new text must be exactly one PAT or SECTION block");
    auto blocks = blocksOf(fragment, dialect);
    if (blocks.size() != 1) return R::fail("chart.patch.block_shape", "the new text must be exactly one PAT or SECTION block");
    if (ref && !(blocks[0].ref == *ref))
        return R::fail("chart.patch.block_shape", "the new block is " + blocks[0].ref.kind + " " + blocks[0].ref.name + ", not " + ref->kind + " " + ref->name);
    return blocks[0];
}

// ---------------- request ----------------

Result<ChartPatch> patchFromJson(const Json& j) {
    using R = Result<ChartPatch>;
    const auto bad = [](const std::string& why) { return R::fail("chart.patch.request", why); };
    if (!j.isObject()) return bad("the patch is a JSON object");
    ChartPatch p;
    if (j.contains("branch")) {
        if (!j["branch"].isString() || j["branch"].asString().empty()) return bad("branch is a non-empty string");
        p.branch = j["branch"].asString();
    }
    for (const char* k : {"base_revision", "source_sha256", "old_block_sha256", "new_block"})
        if (!j[k].isString() || (std::string(k) != "new_block" && j[k].asString().empty())) return bad(std::string(k) + " is required");
    p.baseRevision = j["base_revision"].asString();
    p.sourceSha256 = j["source_sha256"].asString();
    p.oldBlockSha256 = j["old_block_sha256"].asString();
    p.newBlock = j["new_block"].asString();
    const Json& b = j["block"];
    if (!b.isObject() || !b["kind"].isString() || !b["name"].isString() || b["name"].asString().empty()) return bad("block needs kind and name");
    p.block = {b["kind"].asString(), b["name"].asString()};
    if (p.block.kind != "PAT" && p.block.kind != "SECTION") return bad("block kind is PAT or SECTION");
    const Json& s = j["scope"];
    if (!s.isObject() || !s["lanes"].isArray() || s["lanes"].size() == 0) return bad("scope.lanes needs at least one lane id");
    for (const auto& l : s["lanes"].asArray()) {
        auto v = l.asIntExact();
        if (!v.ok() || v.value() <= 0) return bad("scope.lanes are positive lane ids");
        p.scope.lanes.push_back(static_cast<StableId>(v.value()));
    }
    std::sort(p.scope.lanes.begin(), p.scope.lanes.end());
    p.scope.lanes.erase(std::unique(p.scope.lanes.begin(), p.scope.lanes.end()), p.scope.lanes.end());
    auto be = s["begin"].asIntExact(), en = s["end"].asIntExact();
    if (!be.ok() || !en.ok()) return bad("scope.begin and scope.end are integer ticks");
    p.scope.begin = be.value();
    p.scope.end = en.value();
    if (p.scope.begin < 0 || p.scope.begin >= p.scope.end) return bad("scope ticks [begin, end) need 0 <= begin < end");
    const bool hasPlacement = s.contains("placement"), hasIteration = s.contains("iteration");
    if (hasPlacement != hasIteration) return bad("scope.placement and scope.iteration come together");
    if (hasPlacement) {
        auto it = s["iteration"].asIntExact();
        if (!s["placement"].isString() || s["placement"].asString().empty() || !it.ok() || it.value() < 0)
            return bad("scope.placement is s<i>.l<j>.p<k> and scope.iteration a pass from 0");
        p.scope.placement = s["placement"].asString();
        p.scope.iteration = static_cast<int>(it.value());
    }
    if (!j["fields"].isArray() || j["fields"].size() == 0) return bad("fields needs at least one of pitch start length velocity articulation notes controls");
    static const std::set<std::string> known = {"pitch", "start", "length", "velocity", "articulation", "notes", "controls"};
    for (const auto& f : j["fields"].asArray()) {
        if (!f.isString() || !known.count(f.asString())) return bad("unknown field " + f.dump());
        p.fields.push_back(f.asString());
    }
    std::sort(p.fields.begin(), p.fields.end());
    p.fields.erase(std::unique(p.fields.begin(), p.fields.end()), p.fields.end());
    return p;
}

// ---------------- the shared staging core (internal, also used by the repair loop) ----------------

namespace detail {

namespace {

using NoteKey = std::tuple<Tick, Tick, int, int, int>;  // start, duration, pitch, velocity, articulation
NoteKey keyOf(const Note& n) { return {n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation)}; }
using CtlKey = std::tuple<Tick, int, int, int>;
CtlKey keyOf(const ControlEvent& c) { return {c.tick, static_cast<int>(c.type), c.a, c.b}; }

// The song-level part of a score: everything but notes, controls, ids of notes, locks, mute, solo, group, metadata.
Json songLevel(const Composition& c) {
    Composition s = c;
    s.metadata.clear();
    s.nextId = 0;
    for (auto& sec : s.sections) sec.locked = false;
    s.chords.clear();  // MG-3599: compared on their own in compareScores (version 1 never has chords)
    for (auto& t : s.tracks) {
        t.notes.clear();
        t.controls.clear();
        t.locked = t.muted = t.solo = false;
        t.group.clear();
    }
    Json j = toJson(s);
    return j;
}

std::string noteText(const Track& t, const Note& n) {
    return t.name + " note at tick " + std::to_string(n.start) + " (pitch " + std::to_string(n.pitch) + ", length " + std::to_string(n.duration) +
           ", velocity " + std::to_string(n.velocity) + ")";
}

}  // namespace

std::string headerOf(const Composition& c) { return metaOf(c, cp::kDialectKey); }

Status compareScores(const Composition& base, const Composition& result, const Scope& scope, const std::set<std::string>& fields,
                     Counts* counts, const Traces* baseTraces, const Traces* resultTraces) {
    const Json a = songLevel(base), b = songLevel(result);
    if (a.dump() != b.dump()) {
        for (const auto& [k, v] : a.asObject())
            if (v.dump() != b[k].dump())
                return Status::fail("chart.patch.out_of_scope", "the change alters the song's " + k + " (only notes and controls of the scope may change)");
        return Status::fail("chart.patch.out_of_scope", "the change alters the song outside notes and controls");
    }
    {  // MG-3599: declared chords may change only when they lie inside the scope's time range
        const auto inside = [&](const ChordEvent& c) { return c.start >= scope.begin && c.start + c.duration <= scope.end; };
        std::vector<ChordEvent> ob, orr, ib, ir;
        for (auto c : base.chords) (c.locked = false, inside(c) ? ib : ob).push_back(c);
        for (auto c : result.chords) (c.locked = false, inside(c) ? ir : orr).push_back(c);
        if (ob != orr) return Status::fail("chart.patch.out_of_scope", "the change alters a declared chord outside the scope's time range");
        if (counts && ib != ir) {
            int changed = 0;
            for (std::size_t i = 0; i < std::max(ib.size(), ir.size()); ++i)
                if (i >= ib.size() || i >= ir.size() || !(ib[i] == ir[i])) ++changed;
            counts->chords += changed;
        }
    }
    const auto inScope = [&](StableId lane, Tick t) {  // controls, and notes without a pass
        return std::binary_search(scope.lanes.begin(), scope.lanes.end(), lane) && t >= scope.begin && t < scope.end &&
               (!scope.pass() || (t >= scope.passBegin && t < scope.passEnd));
    };
    // With a pass, a note belongs to it by its MG-3595 trace (placement and repeat), never by its humanised tick.
    const auto noteIn = [&](StableId lane, const Note& n, const Traces* traces) {
        if (!scope.pass()) return inScope(lane, n.start);
        if (!std::binary_search(scope.lanes.begin(), scope.lanes.end(), lane) || n.start < scope.begin || n.start >= scope.end) return false;
        if (!traces) return false;
        auto it = traces->find(n.id);
        if (it == traces->end() || it->second.placement != scope.placement || it->second.repeat != scope.iteration) return false;
        const auto al = scope.allowance.find(lane);
        const Tick a = al == scope.allowance.end() ? 60 : al->second;
        return n.start >= scope.passBegin - a && n.start < scope.passEnd + a;
    };
    const bool notesFree = fields.count("notes") != 0;
    for (std::size_t ti = 0; ti < base.tracks.size(); ++ti) {
        const Track& tb = base.tracks[ti];
        const Track& tr = result.tracks[ti];
        // outside the scope: equal multisets of notes, equal control lists in order
        std::multiset<NoteKey> ob, orr, ib, ir;
        for (const auto& n : tb.notes) (noteIn(tb.id, n, baseTraces) ? ib : ob).insert(keyOf(n));
        for (const auto& n : tr.notes) (noteIn(tr.id, n, resultTraces) ? ir : orr).insert(keyOf(n));
        if (ob != orr) {
            for (const auto& n : tb.notes)
                if (!noteIn(tb.id, n, baseTraces) && orr.count(keyOf(n)) < ob.count(keyOf(n)))
                    return Status::fail("chart.patch.out_of_scope", "the change removes or alters the " + noteText(tb, n) + ", outside the scope");
            for (const auto& n : tr.notes)
                if (!noteIn(tr.id, n, resultTraces) && ob.count(keyOf(n)) < orr.count(keyOf(n)))
                    return Status::fail("chart.patch.out_of_scope", "the change adds the " + noteText(tr, n) + ", outside the scope");
        }
        std::vector<CtlKey> cob, cor, cib, cir;
        for (const auto& c : tb.controls) (inScope(tb.id, c.tick) ? cib : cob).push_back(keyOf(c));
        for (const auto& c : tr.controls) (inScope(tr.id, c.tick) ? cir : cor).push_back(keyOf(c));
        if (cob != cor) return Status::fail("chart.patch.out_of_scope", "the change alters controls of " + tb.name + " outside the scope");
        // inside the scope: equal after the permitted fields are removed
        const auto strip = [&](const NoteKey& k) {
            auto [s, d, p, v, a] = k;
            return NoteKey{fields.count("start") ? 0 : s, fields.count("length") ? 0 : d, fields.count("pitch") ? 0 : p,
                           fields.count("velocity") ? 0 : v, fields.count("articulation") ? 0 : a};
        };
        std::multiset<NoteKey> sb, sr;
        for (const auto& k : ib) sb.insert(strip(k));
        for (const auto& k : ir) sr.insert(strip(k));
        if (!notesFree && ib.size() != ir.size())
            return Status::fail("chart.patch.field_not_permitted", "the change adds or removes notes of " + tb.name + " (field notes is not permitted)");
        if (!notesFree && sb != sr)
            return Status::fail("chart.patch.field_not_permitted", "the change alters a field of a note of " + tb.name + " that is not permitted");
        if (!fields.count("controls") && cib != cir)
            return Status::fail("chart.patch.field_not_permitted", "the change alters controls of " + tb.name + " (field controls is not permitted)");
        if (counts) {
            std::multiset<NoteKey> onlyB, onlyR;
            std::set_difference(ib.begin(), ib.end(), ir.begin(), ir.end(), std::inserter(onlyB, onlyB.end()));
            std::set_difference(ir.begin(), ir.end(), ib.begin(), ib.end(), std::inserter(onlyR, onlyR.end()));
            const int changed = static_cast<int>(std::min(onlyB.size(), onlyR.size()));
            counts->notesChanged += changed;
            counts->notesRemoved += static_cast<int>(onlyB.size()) - changed;
            counts->notesAdded += static_cast<int>(onlyR.size()) - changed;
            if (cib != cir) ++counts->controlLanes;
        }
    }
    return okStatus();
}

bool sameMusic(const Composition& a, const Composition& b) {
    Scope none;
    return compareScores(a, b, none, {}, nullptr).ok();
}

Composition carryOver(const Composition& head, Composition built, std::map<StableId, StableId>* idMap) {
    Composition out = std::move(built);
    std::vector<std::vector<StableId>> builtIds;
    for (const auto& t : out.tracks) {
        builtIds.emplace_back();
        for (const auto& n : t.notes) builtIds.back().push_back(n.id);
    }
    std::map<std::string, std::string> meta = head.metadata;
    for (const char* k : {cp::kSourceKey, cp::kSourceShaKey, cp::kDialectKey, cp::kTimingKey, cp::kWriterKey, cp::kBuildDateKey})
        meta.erase(k);
    for (const auto& [k, v] : out.metadata)
        if (k.rfind("mgchart.", 0) == 0) meta[k] = v;
    out.metadata = std::move(meta);
    for (auto& s : out.sections)
        for (const auto& h : head.sections)
            if (h.label == s.label && h.startBar == s.startBar) s.locked = h.locked;
    StableId next = std::max(head.nextId, StableId{1});
    for (const auto& t : head.tracks) next = std::max(next, t.id + 1);
    for (auto& t : out.tracks) {
        const Track* h = nullptr;
        for (const auto& x : head.tracks)
            if (x.id == t.id) h = &x;
        std::map<NoteKey, std::vector<const Note*>> pool;
        if (h) {
            t.locked = h->locked;
            t.muted = h->muted;
            t.solo = h->solo;
            t.group = h->group;
            t.engine = h->engine;
            for (const auto& n : h->notes) pool[keyOf(n)].push_back(&n);
            for (auto& [k, v] : pool) std::reverse(v.begin(), v.end());
        }
        for (auto& n : t.notes) {
            auto it = pool.find(keyOf(n));
            if (it != pool.end() && !it->second.empty()) {
                n.id = it->second.back()->id;
                n.locked = it->second.back()->locked;
                n.motifId = it->second.back()->motifId;
                it->second.pop_back();
            } else {
                n.id = 0;  // fresh, numbered below
            }
        }
    }
    for (std::size_t ti = 0; ti < out.tracks.size(); ++ti)
        for (std::size_t ni = 0; ni < out.tracks[ti].notes.size(); ++ni) {
            Note& n = out.tracks[ti].notes[ni];
            if (n.id == 0) n.id = next++;
            if (idMap) (*idMap)[builtIds[ti][ni]] = n.id;
        }
    out.nextId = next;
    return out;
}

Result<Built> buildText(const Composition& head, std::string_view text, const Scope* pass) {
    using R = Result<Built>;
    const auto dialect = chart::dialectFromName(metaOf(head, cp::kDialectKey));
    if (!dialect) return R::fail("chart.project.no_source", "the version names no MG Chart dialect");
    chart::ExpandOptions opt;
    if (!metaOf(head, cp::kBuildDateKey).empty()) opt.buildDate = metaOf(head, cp::kBuildDateKey);
    auto env = cp::chartEnvelope(text, *dialect, metaOf(head, cp::kWriterKey), opt);
    if (!env.ok()) return env.error();
    Built b;
    std::map<StableId, StableId> ids;
    b.score = carryOver(head, std::move(env).take().score, &ids);
    if (pass) {  // MG-3595 note traces of the same build (the ids are allocated the same way), keyed by final id
        chart::ExpandOptions o2 = opt;
        o2.model = metaOf(head, cp::kWriterKey);
        auto c = chart::compileChart(text, *dialect, o2);
        if (!c.ok()) return c.error();
        for (auto& lane : c.value().song.lanes) {
            auto& other = b.outsidePass.emplace_back();
            for (const auto& e : lane.events)
                if (e.placement != pass->placement || e.repeat != pass->iteration) other.push_back(e);
        }
        std::map<StableId, chart::NoteTrace> tr;
        (void)chart::toComposition(c.value().song, c.value().doc, &tr);
        for (auto& [id, t] : tr) {
            auto it = ids.find(id);
            if (it != ids.end()) b.traces[it->second] = std::move(t);
        }
    }
    return b;
}

std::vector<std::string> errorKeys(std::string_view text, Dialect dialect, const std::vector<std::pair<int, int>>& blockLines,
                                   const std::vector<int>& shiftAfter, std::vector<chart::Diagnostic>* errors) {
    const auto check = chart::checkChart(text, dialect);
    std::vector<std::string> keys;
    for (const auto& d : check.findings) {
        if (d.severity != chart::Severity::Error) continue;
        if (errors) errors->push_back(d);
        if (d.songLevel || d.span.line == 0) {
            keys.push_back(d.code + "|song");
            continue;
        }
        const int line = d.span.line;
        bool inBlock = false;
        for (std::size_t k = 0; k < blockLines.size(); ++k)
            if (line >= blockLines[k].first && line <= blockLines[k].second) {
                keys.push_back(d.code + "|block" + std::to_string(k));
                inBlock = true;
                break;
            }
        if (inBlock) continue;
        int shift = 0;
        for (std::size_t k = 0; k < blockLines.size(); ++k)
            if (line > blockLines[k].second) shift += shiftAfter[k];
        keys.push_back(d.code + "|" + std::to_string(line - shift));
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

StageOutcome stageText(ws::WorkspaceService& service, CandidateFlow& flow, const ws::Snapshot& head, std::string_view headText,
                       const std::string& newText, const std::vector<Replaced>& replaced, const Scope& scope,
                       const std::set<std::string>& fields, CandidateSource source, const std::string& tool, const std::string& note) {
    (void)service;
    StageOutcome o;
    const auto refuse = [&](const std::string& code, const std::string& message) {
        o.result.verdict = "refused";
        o.result.refusals.push_back({code, message});
        return o;
    };
    const Composition& base = head.envelope.score;
    const auto dialect = chart::dialectFromName(metaOf(base, cp::kDialectKey));
    if (!dialect) return refuse("chart.project.no_source", "the version names no MG Chart dialect");
    // block lines in both texts, in block order (FR-003 keys)
    std::vector<std::pair<int, int>> oldLines, newLines;
    std::vector<int> shift;
    for (const auto& r : replaced) {
        auto ob = findBlock(headText, *dialect, r.ref);
        auto nb = findBlock(newText, *dialect, r.ref);
        if (!ob.ok() || !nb.ok()) return refuse("chart.patch.block_shape", "the replaced block " + r.ref.kind + " " + r.ref.name + " cannot be found again");
        oldLines.push_back({ob.value().firstLine, ob.value().lastLine});
        newLines.push_back({nb.value().firstLine, nb.value().lastLine});
        shift.push_back((nb.value().lastLine - nb.value().firstLine) - (ob.value().lastLine - ob.value().firstLine));
    }
    // FR-003: new error keys; a swapped error is new
    std::vector<chart::Diagnostic> baseErrors, resultErrors;
    const auto baseKeys = errorKeys(headText, *dialect, oldLines, std::vector<int>(oldLines.size(), 0), &baseErrors);
    // keys of the result: lines outside the blocks map back to the head's numbering
    const auto resultKeys = errorKeys(newText, *dialect, newLines, shift, &resultErrors);
    o.baseErrors = baseErrors;
    o.resultErrors = resultErrors;
    std::vector<std::string> added;
    std::set_difference(resultKeys.begin(), resultKeys.end(), baseKeys.begin(), baseKeys.end(), std::back_inserter(added));
    std::vector<std::string> fixed;
    std::set_difference(baseKeys.begin(), baseKeys.end(), resultKeys.begin(), resultKeys.end(), std::back_inserter(fixed));
    o.fixedKeys = fixed;
    o.baseKeys = baseKeys;
    o.resultKeys = resultKeys;
    Json check = Json::object();
    Json bc = Json::object(), rc = Json::object();
    bc["errors"] = Json(static_cast<int>(baseKeys.size()));
    rc["errors"] = Json(static_cast<int>(resultKeys.size()));
    check["base"] = bc;
    check["result"] = rc;
    Json newErrors = Json::array();
    for (const auto& k : added) newErrors.push(Json(k));
    check["new_errors"] = newErrors;
    Json fixedJ = Json::array();
    for (const auto& k : fixed) fixedJ.push(Json(k));
    check["fixed"] = fixedJ;
    if (const auto rows = chart::filledRowWarnings(chart::readChart(newText, *dialect)); !rows.empty()) {
        Json list = Json::array();  // MG-4253: no error, but the person must know which drum rows were filled with rests
        for (const auto& row : rows) list.push(Json(row));
        check["warnings"] = std::move(list);
    }
    o.result.check = check;
    Json block = Json::array();
    for (std::size_t k = 0; k < replaced.size(); ++k) {
        Json b = Json::object();
        b["kind"] = Json(replaced[k].ref.kind);
        b["name"] = Json(replaced[k].ref.name);
        b["line"] = Json(oldLines[k].first);
        b["old_sha256"] = Json(replaced[k].oldSha);
        b["new_sha256"] = Json(replaced[k].newSha);
        block.push(b);
    }
    o.result.block = block;
    Json sc = Json::object();
    Json lanes = Json::array();
    for (auto l : scope.lanes) lanes.push(Json(static_cast<std::int64_t>(l)));
    sc["lanes"] = lanes;
    sc["begin"] = Json(static_cast<std::int64_t>(scope.begin));
    sc["end"] = Json(scope.end == std::numeric_limits<Tick>::max() ? Json() : Json(static_cast<std::int64_t>(scope.end)));
    if (scope.pass()) {
        sc["placement"] = Json(scope.placement);
        sc["iteration"] = Json(scope.iteration);
        sc["pass_begin"] = Json(static_cast<std::int64_t>(scope.passBegin));
        sc["pass_end"] = Json(static_cast<std::int64_t>(scope.passEnd));
    }
    o.result.scope = sc;
    Json preview = Json::object();
    if (replaced.size() == 1) {
        auto ob = findBlock(headText, *dialect, replaced[0].ref);
        auto nb = findBlock(newText, *dialect, replaced[0].ref);
        preview["old_block"] = Json(blockText(headText, ob.value()));
        preview["new_block"] = Json(blockText(newText, nb.value()));
    }
    o.result.preview = preview;
    if (newText == headText) return refuse("chart.patch.no_op", "the new block is the old block");
    if (!added.empty()) {
        std::string first;
        if (!resultErrors.empty()) {
            const auto& d = resultErrors.front();
            first = d.code + " at line " + std::to_string(d.span.line) + ": " + d.message;
        }
        return refuse("chart.patch.new_errors", std::to_string(added.size()) + " error(s) the song did not have, first " + added.front() +
                                                     (first.empty() ? std::string() : " (" + first + ")"));
    }
    auto built = buildText(base, newText, scope.pass() ? &scope : nullptr);
    if (!built.ok()) return refuse("chart.patch.new_errors", "the patched text does not build: " + built.error().code + ": " + built.error().message);
    const Composition& result = built.value().score;
    Traces baseTraces;
    if (scope.pass()) {
        auto b = buildText(base, headText, &scope);
        if (!b.ok()) return refuse(b.error().code, b.error().message);
        if (b.value().outsidePass != built.value().outsidePass)
            return refuse("chart.patch.out_of_scope", "a control changed outside the selected pass or has no unique placement");
        baseTraces = std::move(b.value().traces);
    }
    Counts counts;
    if (auto st = compareScores(base, result, scope, fields, &counts, scope.pass() ? &baseTraces : nullptr,
                                scope.pass() ? &built.value().traces : nullptr);
        !st.ok())
        return refuse(st.error().code, st.error().message);
    Json changes = Json::object();
    changes["notes_added"] = Json(counts.notesAdded);
    changes["notes_removed"] = Json(counts.notesRemoved);
    changes["notes_changed"] = Json(counts.notesChanged);
    changes["control_lanes_changed"] = Json(counts.controlLanes);
    if (counts.chords) changes["chords_changed"] = Json(counts.chords);  // MG-3599: version 2 only
    o.result.changes = changes;
    if (sameMusic(base, result)) return refuse("chart.patch.no_op", "the patched text builds the same score");
    if (auto st = checkLocksBeforeSaving(base, result); !st.ok()) return refuse("chart.patch.locked", st.error().message);
    // keep it (FR-008)
    edit::ScopedProposal proposal;
    proposal.baseToken = head.token.str();
    proposal.base = base;
    proposal.result = result;
    proposal.scope.tracks = scope.lanes;
    proposal.scope.begin = scope.pass() ? std::max(scope.begin, scope.passBegin) : scope.begin;
    proposal.scope.end = scope.end == std::numeric_limits<Tick>::max() ? std::max(base.endTick(), result.endTick()) + 1 : scope.end;
    if (scope.pass()) proposal.scope.end = std::min(proposal.scope.end, scope.passEnd);
    edit::CandidateDetails details;
    details.tool = tool;
    details.toolVersion = 1;
    details.parameters["base_revision"] = head.revision.id.str();
    details.parameters["source_sha256"] = metaOf(base, cp::kSourceShaKey);
    for (std::size_t k = 0; k < replaced.size(); ++k) {
        const std::string n = "block." + std::to_string(k + 1);
        details.parameters[n] = replaced[k].ref.kind + " " + replaced[k].ref.name;
        details.parameters[n + ".old_sha256"] = replaced[k].oldSha;
        details.parameters[n + ".new_sha256"] = replaced[k].newSha;
    }
    std::string laneText;
    for (auto l : scope.lanes) laneText += (laneText.empty() ? "" : ",") + std::to_string(l);
    details.parameters["scope.lanes"] = laneText;
    details.parameters["scope.ticks"] = std::to_string(proposal.scope.begin) + "-" + std::to_string(proposal.scope.end);
    if (scope.pass()) details.parameters["scope.pass"] = scope.placement + "/r" + std::to_string(scope.iteration);
    std::string fieldText;
    for (const auto& f : fields) fieldText += (fieldText.empty() ? "" : ",") + f;
    details.parameters["fields"] = fieldText;
    auto kept = flow.keep(proposal, std::move(details), source, note);
    if (!kept.ok()) return refuse(kept.error().code, kept.error().message);
    o.result.verdict = "staged";
    o.result.candidate = kept.value();
    o.newText = newText;
    return o;
}

}  // namespace detail

// ---------------- the public staging and Apply ----------------

namespace {

// Pass ticks of a placement (plan decision 6): the bars of pass `iteration`, as half-open ticks.
Result<std::pair<Tick, Tick>> passTicks(std::string_view text, Dialect dialect, const Composition& score, const std::string& placement, int iteration) {
    using R = Result<std::pair<Tick, Tick>>;
    const auto doc = chart::readChart(text, dialect);
    int startBar = 0;
    for (const auto& sec : doc.sections) {
        for (const auto& u : sec.uses) {
            if (u.id != placement) continue;
            const chart::Pattern* p = doc.pattern(u.pattern);
            if (!p || p->bars < 1) return R::fail("chart.patch.scope", "placement " + placement + " has no pattern");
            const auto S = [&](int i) { return score.timeMap.barToTick(startBar + i); };
            Tick lo = 0, hi = 0;
            if (u.loop) {
                const Tick total = static_cast<Tick>(p->bars) * p->size() * 120;
                const Tick end = S(u.b + 1);
                lo = S(u.a) + iteration * total;
                hi = std::min(end, lo + total);
                if (lo >= end) return R::fail("chart.patch.scope", "placement " + placement + " has no pass " + std::to_string(iteration));
            } else {
                int first = -1, last = -1;
                for (int i = u.a; i <= u.b; ++i) {
                    const int pass = (i - u.a + u.start) / p->bars;
                    if (pass == iteration) {
                        if (first < 0) first = i;
                        last = i;
                    }
                }
                if (first < 0) return R::fail("chart.patch.scope", "placement " + placement + " has no pass " + std::to_string(iteration));
                lo = S(first);
                hi = S(last + 1);
            }
            return std::pair<Tick, Tick>{lo, hi};
        }
        startBar += sec.bars;
    }
    return R::fail("chart.patch.scope", "the source has no placement " + placement);
}

}  // namespace

Json toJson(const PatchResult& r) {
    Json j = Json::object();
    j["schema"] = Json(kPatchSchema);
    j["verdict"] = Json(r.verdict);
    Json refusals = Json::array();
    for (const auto& e : r.refusals) {
        Json x = Json::object();
        x["code"] = Json(e.code);
        x["message"] = Json(e.message);
        refusals.push(x);
    }
    j["refusals"] = refusals;
    j["candidate"] = Json(r.candidate);  // "" when refused (one schema type on every surface)
    j["block"] = r.block.isNull() ? Json::array() : r.block;
    j["scope"] = r.scope.isNull() ? Json::object() : r.scope;
    j["check"] = r.check.isNull() ? Json::object() : r.check;
    j["changes"] = r.changes.isNull() ? Json::object() : r.changes;
    j["preview"] = r.preview.isNull() ? Json::object() : r.preview;
    return j;
}

PatchResult stagePatch(ws::WorkspaceService& service, CandidateFlow& flow, const ChartPatch& patch, CandidateSource source) {
    PatchResult r;
    const auto refuse = [&](const std::string& code, const std::string& message) {
        r.verdict = "refused";
        r.refusals.push_back({code, message});
        return r;
    };
    auto head = service.snapshot(patch.branch);
    if (!head.ok()) return refuse(head.error().code, head.error().message);
    const ws::Snapshot& snap = head.value();
    if (snap.revision.id.str() != patch.baseRevision)
        return refuse("chart.patch.stale_base", "the song is at " + snap.revision.id.str() + ", not at " + patch.baseRevision + "; make the patch again");
    const Composition& base = snap.envelope.score;
    auto src = cp::chartSourceOf(base);
    if (!src.ok()) return refuse(src.error().code, src.error().message);
    const std::string text = std::move(src).take();
    const auto dialect = chart::dialectFromName(metaOf(base, cp::kDialectKey));
    if (!dialect) return refuse("chart.project.no_source", "the version names no MG Chart dialect");
    if (sha256Hex(text) != patch.sourceSha256 || metaOf(base, cp::kSourceShaKey) != patch.sourceSha256)
        return refuse("chart.patch.source_mismatch", "the kept source is not the text with SHA-256 " + patch.sourceSha256);
    // decision 2: the head must be the build of its kept source
    auto rebuilt = detail::buildText(base, text);
    if (!rebuilt.ok()) return refuse(rebuilt.error().code, rebuilt.error().message);
    if (!detail::sameMusic(base, rebuilt.value().score))
        return refuse("chart.patch.source_stale", "the song holds edits its chart text does not carry; refresh the chart first (MG-3595)");
    auto block = findBlock(text, *dialect, patch.block);
    if (!block.ok()) return refuse(block.error().code, block.error().message);
    if (sha256Hex(blockText(text, block.value())) != patch.oldBlockSha256)
        return refuse("chart.patch.block_changed", "block " + patch.block.kind + " " + patch.block.name + " is not the block with SHA-256 " + patch.oldBlockSha256);
    if (auto one = singleBlock(patch.newBlock, *dialect, &patch.block); !one.ok()) return refuse(one.error().code, one.error().message);
    // scope (decision 6 for a pass)
    detail::Scope scope;
    scope.lanes = patch.scope.lanes;
    scope.begin = patch.scope.begin;
    scope.end = patch.scope.end;
    for (auto l : scope.lanes)
        if (std::none_of(base.tracks.begin(), base.tracks.end(), [&](const Track& t) { return t.id == l; }))
            return refuse("chart.patch.scope", "the song has no lane with id " + std::to_string(l));
    if (!patch.scope.placement.empty()) {
        auto pass = passTicks(text, *dialect, base, patch.scope.placement, *patch.scope.iteration);
        if (!pass.ok()) return refuse(pass.error().code, pass.error().message);
        scope.placement = patch.scope.placement;
        scope.iteration = *patch.scope.iteration;
        scope.passBegin = pass.value().first;
        scope.passEnd = pass.value().second;
        for (const auto& t : base.tracks) {
            Tick a = 60;
            for (const auto& l : chart::dialectInfo(*dialect).lanes)
                if (l.trackName == t.name) a = l.loose + 60;
            scope.allowance[t.id] = a;
        }
        if (std::max(scope.begin, scope.passBegin) >= std::min(scope.end, scope.passEnd))
            return refuse("chart.patch.scope", "the pass and the scope ticks do not overlap");
    }
    const std::string newText = spliceBlock(text, block.value(), patch.newBlock);
    auto newSpan = findBlock(newText, *dialect, patch.block);
    detail::Replaced rep{patch.block, patch.oldBlockSha256, newSpan.ok() ? sha256Hex(blockText(newText, newSpan.value())) : std::string()};
    const std::set<std::string> fields(patch.fields.begin(), patch.fields.end());
    auto o = detail::stageText(service, flow, snap, text, newText, {rep}, scope, fields, source, "chart.patch",
                               "chart patch " + patch.block.kind + " " + patch.block.name);
    return o.result;
}

bool isChartPatchCandidate(const FlowCandidate& c) {
    return c.record.details.tool == "chart.patch" || c.record.details.tool == "chart.repair";
}

Status recheckApply(ws::WorkspaceService& service, const CandidateFlow& flow, const std::string& candidateId) {
    using R = Status;
    const FlowCandidate* c = flow.find(candidateId);
    const Composition* stored = flow.resultOf(candidateId);
    if (!c || !stored) return R::fail("candidate.unknown", "there is no candidate " + candidateId);
    const auto& p = c->record.details.parameters;
    const auto param = [&](const std::string& k) {
        auto it = p.find(k);
        return it == p.end() ? std::string() : it->second;
    };
    if (!isChartPatchCandidate(*c))
        return R::fail("chart.patch.request", "candidate " + candidateId + " is not a chart patch");
    auto head = service.snapshot(c->branch);
    if (!head.ok()) return head.error();
    const ws::Snapshot& snap = head.value();
    const Composition& base = snap.envelope.score;
    // A lock the person set after staging moves the head too: name the lock first (the stored result seen with the
    // head's locks carried over), then the moved head.
    if (auto st = checkLocksBeforeSaving(base, detail::carryOver(base, *stored)); !st.ok()) return R::fail("chart.patch.locked", st.error().message);
    if (snap.token.str() != c->record.baseToken || snap.revision.id.str() != param("base_revision"))
        return R::fail("chart.patch.stale_base", "the song moved since the patch was staged; stage it again");
    auto src = cp::chartSourceOf(base);
    if (!src.ok()) return src.error();
    std::string text = std::move(src).take();
    if (sha256Hex(text) != param("source_sha256")) return R::fail("chart.patch.source_mismatch", "the song's chart text changed since the patch was staged");
    const auto dialect = chart::dialectFromName(metaOf(base, cp::kDialectKey));
    if (!dialect) return R::fail("chart.project.no_source", "the version names no MG Chart dialect");
    auto storedSrc = cp::chartSourceOf(*stored);
    if (!storedSrc.ok()) return storedSrc.error();
    for (int k = 1; !param("block." + std::to_string(k)).empty(); ++k) {
        const std::string n = "block." + std::to_string(k);
        const std::string ref = param(n);
        const auto sp = ref.find(' ');
        const BlockRef br{ref.substr(0, sp), sp == std::string::npos ? std::string() : ref.substr(sp + 1)};
        auto ob = findBlock(text, *dialect, br);
        if (!ob.ok()) return ob.error();
        if (sha256Hex(blockText(text, ob.value())) != param(n + ".old_sha256"))
            return R::fail("chart.patch.block_changed", "block " + ref + " changed since the patch was staged");
        auto nb = findBlock(storedSrc.value(), *dialect, br);
        if (!nb.ok()) return nb.error();
        const std::string nbText = blockText(storedSrc.value(), nb.value());
        if (sha256Hex(nbText) != param(n + ".new_sha256"))
            return R::fail("chart.patch.not_reproduced", "the stored candidate's block " + ref + " is not the staged block");
        text = spliceBlock(text, ob.value(), nbText);
    }
    auto rebuilt = detail::buildText(base, text);
    if (!rebuilt.ok()) return rebuilt.error();
    if (toJson(rebuilt.value().score).dump() != toJson(*stored).dump())
        return R::fail("chart.patch.not_reproduced", "rebuilding the patch on the song does not give the stored result; stage it again");
    if (auto st = checkLocksBeforeSaving(base, *stored); !st.ok()) return R::fail("chart.patch.locked", st.error().message);
    return okStatus();
}

Result<ws::CommitResult> applyPatch(ws::WorkspaceService& service, CandidateFlow& flow, const std::string& candidateId, const ws::Actor& person) {
    (void)service;  // CandidateFlow::apply runs recheckApply for every chart patch candidate (FR-009), on every surface
    const FlowCandidate* c = flow.find(candidateId);
    if (c && !isChartPatchCandidate(*c))
        return Result<ws::CommitResult>::fail("chart.patch.request", "candidate " + candidateId + " is not a chart patch");
    return flow.apply(candidateId, person, "chart patch");
}

}  // namespace mg::orch::chartpatch
