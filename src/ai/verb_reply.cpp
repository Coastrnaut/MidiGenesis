// MG-3589: reading and checking a verb reply (see include/midigenesis/ai/verbs.h).
//
// Lead decision (recorded in specs/3589-mg-3589-studio-ai-verbs/amendments/001.md, item 4): the chart builders draw
// looseness and loudness spread from ONE random stream for the whole song, so a section edit that adds or removes a note
// re-rolls the humanization of every later note when the edited chart is built again. The section edit's result therefore
// keeps the base's built notes exactly outside the scope and takes the rebuilt notes only inside it; whether the reply
// changed music outside the scope is judged against the rebuilt chart with the lane's looseness and spread as tolerance
// (same pitch and written event, start and length within twice the looseness, loudness within twice the spread). The
// applied version records mgchart.events_sha256 so FR-018 still sees any later manual edit.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/workspace/chart_project.h"
#include "verbs_internal.h"

namespace mg::ai::verbs {

namespace cp = mg::ws::chartproj;
using namespace detail;

namespace {

Error refuse(std::string code, const std::string& what) { return Error{std::move(code), what + "; the song is unchanged"}; }

struct Blocks {
    std::optional<std::string> chart;
    std::vector<std::pair<std::string, std::vector<std::string>>> edits;  // placement id, PAT lines
    std::optional<std::vector<std::string>> before, after;
    std::optional<std::vector<std::string>> removed;
    bool decline = false;
};

std::string trimmed(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

std::vector<std::string> splitLines(std::string_view t) {
    std::vector<std::string> out;
    std::size_t s = 0;
    for (std::size_t i = 0; i <= t.size(); ++i)
        if (i == t.size() || t[i] == '\n') {
            std::string l(t.substr(s, i - s));
            if (!l.empty() && l.back() == '\r') l.pop_back();
            out.push_back(std::move(l));
            s = i + 1;
        }
    if (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}

Blocks parseBlocks(std::string_view reply) {
    Blocks b;
    const auto lines = splitLines(reply);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string l = trimmed(lines[i]);
        auto collect = [&](const char* endTag, bool raw) {
            std::vector<std::string> body;
            for (++i; i < lines.size() && trimmed(lines[i]) != endTag; ++i)
                if (trimmed(lines[i]).rfind("```", 0) != 0) body.push_back(raw ? lines[i] : trimmed(lines[i]));
            return body;
        };
        if (l.rfind("DECLINE", 0) == 0) b.decline = true;
        else if (l == "BEGIN CHART") {
            std::string t;
            for (const auto& x : collect("END CHART", true)) t += x + "\n";
            b.chart = t;
        } else if (l.rfind("BEGIN EDIT ", 0) == 0) {
            const std::string id = trimmed(l.substr(11));
            b.edits.emplace_back(id, collect("END EDIT", true));
        } else if (l == "BEGIN CONTEXT BEFORE") {
            auto body = collect("END CONTEXT", false);
            body.erase(std::remove(body.begin(), body.end(), std::string()), body.end());
            b.before = body;
        } else if (l == "BEGIN CONTEXT AFTER") {
            auto body = collect("END CONTEXT", false);
            body.erase(std::remove(body.begin(), body.end(), std::string()), body.end());
            b.after = body;
        } else if (l.rfind("REMOVED", 0) == 0) {
            std::vector<std::string> ids;
            std::string rest = l.substr(7), cur;
            for (char ch : rest + " ") {
                if (ch == ' ' || ch == ',' || ch == '\t') {
                    if (!cur.empty() && cur != "none") ids.push_back(cur);
                    cur.clear();
                } else {
                    cur += ch;
                }
            }
            b.removed = ids;
        }
    }
    return b;
}

// The findings of a chart as midi-export prints them: from reading it and from building it.
chart::ChartDocument findingsOf(std::string_view text, chart::Dialect d) {
    if (auto built = chart::compileChart(text, d); built.ok()) return std::move(built).take().doc;
    return chart::readChart(text, d);
}

// An error of the reader refuses the reply; everything else is a remark. The missing end line has its own message.
bool isError(const chart::Diagnostic& p) { return p.severity == chart::Severity::Error && p.phase == chart::Phase::Read; }
bool isMissingEnd(const chart::Diagnostic& p, const chart::ChartDocument& doc) { return p.songLevel && !doc.finished && isError(p); }

// The errors (or the remarks) of `after` that `before` does not have, compared by content and counted: line numbers move
// when a pattern is copied, and one solved finding must not hide a new one. Remarks: warnings first, then notes.
std::vector<std::string> newFindings(const chart::ChartDocument& before, const chart::ChartDocument& after, bool errors) {
    const auto key = [](const chart::Diagnostic& p) { return p.code + "\n" + p.message + "\n" + p.excerpt; };
    std::map<std::string, int> known;
    for (const auto& p : before.problems)
        if (isError(p) == errors) ++known[key(p)];
    std::vector<std::string> out, notes;
    for (const auto& p : after.problems) {
        if (isError(p) != errors || isMissingEnd(p, after)) continue;
        if (auto it = known.find(key(p)); it != known.end() && it->second > 0) {
            --it->second;
            continue;
        }
        (p.severity == chart::Severity::Note ? notes : out).push_back(p.text());
    }
    out.insert(out.end(), notes.begin(), notes.end());
    return out;
}

std::vector<std::string> refusingFindings(const chart::ChartDocument& doc) {
    std::vector<std::string> out = newFindings({}, doc, true);
    if (!doc.fatal.empty()) out.push_back(doc.fatal);
    if (!doc.finished) out.push_back("no END OF SONG line: the chart is cut off");
    return out;
}

struct Tol {
    Tick start = 0, dur = 0;
    int vel = 0;
};

Tol tolOf(chart::Dialect d, const std::string& trackName) {
    for (const auto& l : chart::dialectInfo(d).lanes)
        if (l.trackName == trackName) return Tol{2 * static_cast<Tick>(l.loose), 2 * static_cast<Tick>(l.loose), 2 * l.spread};
    return Tol{};
}

bool near(const Note& a, const Note& b, const Tol& t) {
    return a.pitch == b.pitch && std::llabs(a.start - b.start) <= t.start && std::llabs(a.duration - b.duration) <= t.dur &&
           std::abs(a.velocity - b.velocity) <= t.vel;
}

// Greedy tolerant matching: index into `ys` for every x (or -1).
std::vector<int> matchNotes(const std::vector<Note>& xs, const std::vector<Note>& ys, const Tol& t) {
    std::vector<int> out(xs.size(), -1);
    std::vector<bool> used(ys.size(), false);
    for (std::size_t i = 0; i < xs.size(); ++i)
        for (std::size_t j = 0; j < ys.size(); ++j)
            if (!used[j] && near(xs[i], ys[j], t)) {
                used[j] = true;
                out[i] = static_cast<int>(j);
                break;
            }
    return out;
}

bool sectionLocked(const Composition& c, Tick t) {
    const int bar = c.timeMap.tickToBar(t).bar;
    for (const auto& s : c.sections)
        if (s.locked && bar >= s.startBar && bar < s.startBar + s.bars) return true;
    return false;
}

std::string where(const Composition& c, const Track& t, Tick tick) { return "lane " + t.name + " bar " + std::to_string(barOf(c, tick)); }

BoundaryState boundary(const Composition& c, const std::vector<StableId>& tracks, Tick at) {
    BoundaryState b;
    b.tick = at;
    for (const auto& t : c.tracks) {
        if (!tracks.empty() && std::find(tracks.begin(), tracks.end(), t.id) == tracks.end()) continue;
        for (const auto& n : t.notes)
            if (n.start < at && n.end() > at) b.sounding.push_back(t.name + " " + std::to_string(n.pitch));
        int pedal = 0, bend = 0;
        for (const auto& e : t.controls) {
            if (e.tick > at) break;
            if (e.type == ControlType::ControlChange && e.a == 64) pedal = e.b;
            if (e.type == ControlType::PitchBend) bend = e.b;
        }
        if (pedal >= 64) b.pedal.push_back(t.name);
        if (bend != 0) b.bends.push_back(t.name + " " + std::to_string(bend));
    }
    return b;
}

std::string eventIdOf(const Note& n) {
    if (n.motifId.rfind("chart:", 0) != 0) return {};
    const auto at = n.motifId.find('@');
    return n.motifId.substr(6, at == std::string::npos ? std::string::npos : at - 6);
}

void recordChart(Composition& r, const Composition& rebuilt) {
    for (const char* k : {cp::kSourceKey, cp::kSourceShaKey, cp::kDialectKey, cp::kTimingKey, cp::kWriterKey, cp::kBuildDateKey})
        if (auto it = rebuilt.metadata.find(k); it != rebuilt.metadata.end()) r.metadata[k] = it->second;
    r.metadata.erase(kEventsShaKey);
    r.metadata[kEventsShaKey] = sha256Hex(chartEventsText(r));
}

std::vector<BarRef> barRefsIn(const std::string& text, int totalBars) {
    std::vector<BarRef> out;
    const std::string low = lowerAscii(text);
    std::size_t i = 0;
    while ((i = low.find("bar", i)) != std::string::npos) {
        if (i > 0 && std::isalpha(static_cast<unsigned char>(low[i - 1]))) {
            i += 3;
            continue;
        }
        std::size_t j = i + 3;
        if (j < low.size() && low[j] == 's') ++j;
        while (j < low.size() && low[j] == ' ') ++j;
        std::size_t k = j;
        while (k < low.size() && std::isdigit(static_cast<unsigned char>(low[k]))) ++k;
        if (k == j || k - j > 5) {
            i += 3;
            continue;
        }
        const int first = std::stoi(low.substr(j, k - j));
        int last = first;
        std::size_t end = k;
        if (k + 1 < low.size() && (low[k] == '-' || low[k] == '_')) {
            std::size_t m = k + 1;
            while (m < low.size() && std::isdigit(static_cast<unsigned char>(low[m]))) ++m;
            if (m > k + 1 && m - k - 1 <= 5) {
                last = std::stoi(low.substr(k + 1, m - k - 1));
                end = m;
            }
        }
        for (int b = first; b <= last && b - first < 64; ++b) out.push_back(BarRef{b, b >= 1 && b <= totalBars, i, end - i});
        i = end;
    }
    return out;
}

// ---------------- section edit ----------------

Result<VerbCheck> checkSectionEdit(const VerbRequest& req, const Composition& base, const Blocks& b, VerbCheck chk) {
    using R = Result<VerbCheck>;
    const auto d = req.dialect;
    std::set<std::string> allowed;
    for (const auto& p : req.placements) allowed.insert(p.substr(0, p.find(' ')));
    std::string text = req.chartText;
    std::string copiesOnly = req.chartText;
    for (const auto& [id, body] : b.edits) {
        if (!allowed.count(id)) return refuse("ai.verb.unknown_target", "the reply edits placement " + id + ", which is not in the selected occurrence and lanes");
        auto copy = cp::copyPatternForPlacement(text, d, id);
        if (!copy.ok()) return refuse("ai.verb.unknown_target", "placement " + id + ": " + copy.error().message);
        if (auto same = cp::copyPatternForPlacement(copiesOnly, d, id); same.ok()) copiesOnly = same.value().text;
        const auto doc = chart::readChart(copy.value().text, d);
        const chart::Pattern* pat = doc.pattern(copy.value().name);
        if (!pat) return refuse("ai.verb.unknown_target", "placement " + id + " has no pattern to copy");
        std::size_t endLine = doc.lines.size() + 1;
        auto consider = [&](int line) {
            if (line > pat->line && static_cast<std::size_t>(line) < endLine) endLine = static_cast<std::size_t>(line);
        };
        for (const auto& p : doc.patterns) consider(p.line);
        for (const auto& s : doc.sections) consider(s.line);
        for (const auto& l : doc.layers) consider(l.line);
        for (std::size_t k = 0; k < doc.lines.size(); ++k)
            if (chart::py::strip(chart::py::cutComment(doc.lines[k])) == "END OF SONG") consider(static_cast<int>(k + 1));
        std::vector<std::string> newBlock;
        for (const auto& l : body)
            if (!trimmed(l).empty() || !newBlock.empty()) newBlock.push_back(l);
        while (!newBlock.empty() && trimmed(newBlock.back()).empty()) newBlock.pop_back();
        if (newBlock.empty()) return refuse("ai.verb.unknown_target", "the edit of " + id + " holds no PAT definition");
        auto fields = [](const std::string& line) {  // whitespace fields, lower case (pattern names keep '_')
            std::vector<std::string> f;
            std::istringstream in(detail::lowerAscii(line));
            for (std::string w; in >> w;) f.push_back(w);
            return f;
        };
        const auto head = fields(newBlock.front());
        const auto old = fields(doc.lines[static_cast<std::size_t>(pat->line - 1)]);
        if (head.size() < 3 || head[0] != "pat") return refuse("ai.verb.unknown_target", "the edit of " + id + " does not start with a PAT line");
        if (old.size() < 3 || head[2] != old[2])
            return refuse("ai.verb.unknown_target", "the edit of " + id + " plays part " + head[2] + ", the placement plays " + (old.size() > 2 ? old[2] : "?"));
        {  // keep the copy's name: PAT <copy name> <the reply's rest>
            const std::string& l = newBlock.front();
            std::size_t p = l.find("PAT");
            if (p == std::string::npos) p = 0;
            p += 3;
            while (p < l.size() && (l[p] == ' ' || l[p] == '\t')) ++p;
            std::size_t q = p;
            while (q < l.size() && l[q] != ' ' && l[q] != '\t') ++q;
            newBlock.front() = l.substr(0, p) + copy.value().name + l.substr(q);
        }
        auto lines = splitLines(copy.value().text);
        std::vector<std::string> out(lines.begin(), lines.begin() + (pat->line - 1));
        out.insert(out.end(), newBlock.begin(), newBlock.end());
        out.insert(out.end(), lines.begin() + static_cast<std::ptrdiff_t>(std::min(endLine - 1, lines.size())), lines.end());
        text.clear();
        for (const auto& l : out) text += l + "\n";
    }
    // MG-4260: new errors refuse, new remarks are shown. The errors are compared with the song of the request; the remarks
    // with the same pattern copies without the reply's rows, so that an old remark in a copied pattern is not a new one.
    const auto before = findingsOf(req.chartText, d);
    const auto after = findingsOf(text, d);
    chk.diagnostics = newFindings(before, after, true);
    chk.warnings = newFindings(findingsOf(copiesOnly, d), after, false);
    if (!chk.diagnostics.empty() || (!after.fatal.empty() && before.fatal.empty())) {
        if (!after.fatal.empty()) chk.diagnostics.push_back(after.fatal);
        chk.resultChart = text;
        return R(std::move(chk));
    }
    auto rebuilt = expandText(text, d, &base);
    if (!rebuilt.ok()) {
        chk.diagnostics.push_back(rebuilt.error().code + ": " + rebuilt.error().message);
        return R(std::move(chk));
    }
    const Composition& nx = rebuilt.value();
    if (!b.before || !b.after || *b.before != req.contextBefore || *b.after != req.contextAfter)
        return refuse("ai.verb.context_mismatch", "the reply's context bars differ from the song's bars around the selection (or are missing)");
    // scope tracks
    edit::RegenScope scope;
    scope.begin = req.scope.begin;
    scope.end = req.scope.end;
    for (const auto& lane : req.scope.lanes)
        if (const Track* t = trackOfLane(base, d, lane)) scope.tracks.push_back(t->id);
    std::sort(scope.tracks.begin(), scope.tracks.end());
    auto inScope = [&](StableId tid, Tick t) {
        return std::binary_search(scope.tracks.begin(), scope.tracks.end(), tid) && t >= scope.begin && t < scope.end;
    };
    const OwnedBars bars = ownedBars(base, scope.begin, scope.end);  // MG-5404: notes go by the bar they belong to, controllers by the tick
    auto noteInScope = [&](StableId tid, const Note& n) {
        return std::binary_search(scope.tracks.begin(), scope.tracks.end(), tid) && bars.contains(n);
    };
    if (nx.tracks.size() != base.tracks.size() || !sameTempos(base, nx) || !sameMetres(base, nx) || nx.sections != base.sections)
        return refuse("regen.outside_scope", "the reply changes lanes, tempo, metre or sections");
    Composition result = base;
    std::vector<StableId> protectedIds;
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        const Track& bt = base.tracks[i];
        const Track& nt = nx.tracks[i];
        const Tol tol = tolOf(d, bt.name);
        std::vector<Note> bo, no, bi, ni;  // outside / inside the scope
        for (const auto& n : bt.notes) (noteInScope(bt.id, n) ? bi : bo).push_back(n);
        for (const auto& n : nt.notes) (noteInScope(bt.id, n) ? ni : no).push_back(n);
        auto m = matchNotes(bo, no, tol);
        for (std::size_t k = 0; k < bo.size(); ++k)
            if (m[k] < 0) return refuse("regen.outside_scope", "the reply changes a note outside the scope at " + where(base, bt, bo[k].start));
        if (no.size() != bo.size()) {
            std::vector<bool> used(no.size(), false);
            for (int j : m) used[static_cast<std::size_t>(j)] = true;
            for (std::size_t j = 0; j < no.size(); ++j)
                if (!used[j]) return refuse("regen.outside_scope", "the reply adds a note outside the scope at " + where(base, bt, no[j].start));
        }
        // controllers and bends
        std::vector<ControlEvent> bc, nc, ncIn;
        for (const auto& e : bt.controls)
            if (!inScope(bt.id, e.tick)) bc.push_back(e);
        for (const auto& e : nt.controls) (inScope(bt.id, e.tick) ? ncIn : nc).push_back(e);
        if (bc.size() != nc.size()) return refuse("regen.outside_scope", "the reply changes a controller or bend outside the scope on lane " + bt.name);
        for (std::size_t k = 0; k < bc.size(); ++k)
            if (bc[k].type != nc[k].type || bc[k].a != nc[k].a || bc[k].b != nc[k].b || std::llabs(bc[k].tick - nc[k].tick) > tol.start)
                return refuse("regen.outside_scope", "the reply changes a controller or bend outside the scope at " + where(base, bt, bc[k].tick));
        if (!std::binary_search(scope.tracks.begin(), scope.tracks.end(), bt.id)) continue;
        // inside: a base note the rebuilt chart still plays (same pitch, within the lane's humanization) stays exactly as
        // it was; a protected note must be among them; the rebuilt chart's other notes are the reply's new notes.
        auto im = matchNotes(bi, ni, tol);
        std::vector<bool> usedIn(ni.size(), false);
        Track& rt = result.tracks[i];
        rt.notes = bo;
        for (std::size_t k = 0; k < bi.size(); ++k) {
            const bool prot = bi[k].locked || bt.locked || sectionLocked(base, bi[k].start);
            if (im[k] < 0) {
                if (prot) return refuse("regen.lock_violation", "the reply changes a locked note at " + where(base, bt, bi[k].start));
                continue;
            }
            usedIn[static_cast<std::size_t>(im[k])] = true;
            rt.notes.push_back(bi[k]);
            if (prot) protectedIds.push_back(bi[k].id);
        }
        for (std::size_t j = 0; j < ni.size(); ++j) {
            if (usedIn[j]) continue;
            if (bt.locked || sectionLocked(base, ni[j].start))
                return refuse("regen.lock_violation", "the reply adds a note in a locked range at " + where(base, bt, ni[j].start));
            Note n = ni[j];
            n.id = result.allocateId();
            n.locked = false;
            rt.notes.push_back(n);
        }
        rt.controls.clear();
        for (const auto& e : bt.controls)
            if (!inScope(bt.id, e.tick)) rt.controls.push_back(e);
        rt.controls.insert(rt.controls.end(), ncIn.begin(), ncIn.end());
        rt.sortEvents();
    }
    recordChart(result, nx);
    if (chartEventsText(result) == chartEventsText(base)) return refuse("ai.verb.no_op", "the reply changes no note of the song");
    {  // the MG-1059 scope and lock check on the notes (region locks included); chart text and controllers checked above
        Composition norm = result;
        norm.metadata = base.metadata;
        for (std::size_t i = 0; i < norm.tracks.size(); ++i) norm.tracks[i].controls = base.tracks[i].controls;
        if (auto st = edit::checkScopedResult(base, norm, scope, protectedIds); !st.ok()) return st.error();
    }
    if (wholeScoreEventDiff(base, result, scope) != 0) return refuse("regen.outside_scope", "events outside the scope differ");
    // preview facts
    std::set<std::string> baseIds, keptEvents;
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        const Track& bt = base.tracks[i];
        if (!std::binary_search(scope.tracks.begin(), scope.tracks.end(), bt.id)) continue;
        LaneChange lc{bt.name, 0, 0, 0};
        std::multiset<std::tuple<Tick, Tick, int, int>> x, y;
        for (const auto& n : bt.notes)
            if (noteInScope(bt.id, n)) x.insert({n.start, n.duration, n.pitch, n.velocity});
        for (const auto& n : result.tracks[i].notes)
            if (noteInScope(bt.id, n)) y.insert({n.start, n.duration, n.pitch, n.velocity});
        std::vector<std::tuple<Tick, Tick, int, int>> rem, add;
        std::set_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(rem));
        std::set_difference(y.begin(), y.end(), x.begin(), x.end(), std::back_inserter(add));
        lc.removed = static_cast<int>(rem.size());
        lc.added = static_cast<int>(add.size());
        chk.changes.push_back(lc);
        if (lc.added == 0 && lc.removed == 0) chk.unmet.push_back("lane " + bt.name + ": no note changed in the selection");
        for (const auto& n : result.tracks[i].notes)
            if (noteInScope(bt.id, n) && n.end() > scope.end)
                chk.conflicts.push_back("boundary: " + bt.name + " pitch " + std::to_string(n.pitch) + " still sounds at the end of the selection (bar " +
                                        std::to_string(barOf(base, scope.end)) + ")");
        // event ids the reply removed: base notes in the scope with no equal note in the result
        const Tol tol = tolOf(d, bt.name);
        std::vector<Note> bi, ri;
        for (const auto& n : bt.notes)
            if (noteInScope(bt.id, n)) bi.push_back(n);
        for (const auto& n : result.tracks[i].notes)
            if (noteInScope(bt.id, n)) ri.push_back(n);
        auto m = matchNotes(bi, ri, Tol{});
        (void)tol;
        for (std::size_t k = 0; k < bi.size(); ++k)
            if (m[k] < 0 && !eventIdOf(bi[k]).empty()) baseIds.insert(eventIdOf(bi[k]));
    }
    chk.removedEvents.assign(baseIds.begin(), baseIds.end());
    if (b.removed) {
        const std::set<std::string> listed(b.removed->begin(), b.removed->end());
        chk.removedListed.assign(listed.begin(), listed.end());
        if (listed != baseIds) chk.conflicts.push_back("the reply's REMOVED list does not name exactly the events it removed");
    } else {
        chk.conflicts.push_back("the reply has no REMOVED line");
    }
    chk.atBegin = boundary(result, scope.tracks, scope.begin);
    chk.atEnd = boundary(result, scope.tracks, scope.end);
    chk.notChecked.push_back("the sentence's musical intent (\"" + req.sentence + "\")");
    chk.kind = ReplyKind::Fragment;
    chk.scope = scope;
    chk.extraProtected = protectedIds;
    chk.resultChart = text;
    chk.result = std::move(result);
    return R(std::move(chk));
}

// ---------------- global change ----------------

Result<VerbCheck> checkGlobal(const VerbRequest& req, const Composition& base, const std::string& chartText, VerbCheck chk) {
    using R = Result<VerbCheck>;
    const auto d = req.dialect;
    const auto before = findingsOf(req.chartText, d);
    const auto after = findingsOf(chartText, d);
    chk.diagnostics = newFindings(before, after, true);  // MG-4260: only new errors refuse
    chk.warnings = newFindings(before, after, false);
    if (!chk.diagnostics.empty() || !after.fatal.empty() || !after.finished) {
        if (!after.fatal.empty()) chk.diagnostics.push_back(after.fatal);
        if (!after.finished) chk.diagnostics.push_back("no END OF SONG line: the chart is cut off");
        chk.resultChart = chartText;
        return R(std::move(chk));
    }
    auto rebuilt = expandText(chartText, d, &base);
    if (!rebuilt.ok()) {
        chk.diagnostics.push_back(rebuilt.error().code + ": " + rebuilt.error().message);
        return R(std::move(chk));
    }
    const Composition& nx = rebuilt.value();
    const std::set<Field> allowed(req.scope.permittedFields.begin(), req.scope.permittedFields.end());
    auto notPermitted = [](const std::string& what) { return refuse("ai.verb.field_not_permitted", what); };
    if (nx.tracks.size() != base.tracks.size()) return notPermitted("the reply adds or removes a lane");
    if (!sameTempos(base, nx)) return notPermitted("the reply changes the tempo, which is not a permitted field");
    if (!sameMetres(base, nx) || nx.sections != base.sections) return notPermitted("the reply changes the metre or the sections");
    Composition result = base;
    std::map<std::string, std::set<int>> rangesByOcc;  // "<occurrence> <lane>" -> bars
    const NamedPart part = namedPart(req.sentence, base);  // MG-3795
    std::set<std::string> outside;                         // keys of rangesByOcc outside the named part
    std::size_t changedTotal = 0;
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        const Track& bt = base.tracks[i];
        const Track& nt = nx.tracks[i];
        if (bt.name != nt.name) return notPermitted("the reply reorders lanes");
        std::map<std::string, std::vector<std::size_t>> bg, ng;
        for (std::size_t k = 0; k < bt.notes.size(); ++k) bg[bt.notes[k].motifId].push_back(k);
        for (std::size_t k = 0; k < nt.notes.size(); ++k) ng[nt.notes[k].motifId].push_back(k);
        auto groupsDiffer = [&] {
            if (bg.size() != ng.size()) return true;
            for (const auto& [id, v] : bg) {
                auto it = ng.find(id);
                if (it == ng.end() || it->second.size() != v.size()) return true;
            }
            return false;
        };
        if (groupsDiffer()) return notPermitted("the reply adds or removes notes on lane " + bt.name + " (only existing notes' fields may change)");
        LaneChange lc{bt.name, 0, 0, 0};
        Track& rt = result.tracks[i];
        for (const auto& [id, v] : bg) {
            const auto& w = ng[id];
            for (std::size_t k = 0; k < v.size(); ++k) {
                const Note& a = bt.notes[v[k]];
                const Note& b = nt.notes[w[k]];
                std::vector<Field> touched;
                if (a.pitch != b.pitch) touched.push_back(Field::Pitch);
                if (a.velocity != b.velocity) touched.push_back(Field::Velocity);
                if (a.duration != b.duration) touched.push_back(Field::Length);
                if (a.start != b.start) touched.push_back(Field::Timing);
                if (touched.empty()) continue;
                for (Field f : touched)
                    if (!allowed.count(f))
                        return notPermitted("the reply changes the " + std::string(fieldName(f)) + " of a note at " + where(base, bt, a.start) +
                                            ", which is not a permitted field");
                if (a.locked || bt.locked || sectionLocked(base, a.start))
                    return refuse("regen.lock_violation", "the reply changes a locked note at " + where(base, bt, a.start));
                Note& r = rt.notes[v[k]];
                r.pitch = b.pitch;
                r.velocity = b.velocity;
                r.duration = b.duration;
                r.start = b.start;
                ++lc.changed;
                const int bar = barOf(base, a.start);
                std::string occ = "song";
                std::optional<std::size_t> section;
                for (std::size_t s = 0; s < base.sections.size(); ++s)
                    if (bar - 1 >= base.sections[s].startBar && bar - 1 < base.sections[s].startBar + base.sections[s].bars) {
                        occ = "s" + std::to_string(s + 1) + " \"" + base.sections[s].label + "\"";
                        section = s;
                    }
                rangesByOcc[occ + " " + bt.name].insert(bar);
                if (!part.contains(section, i)) outside.insert(occ + " " + bt.name);
            }
        }
        if (bt.controls != nt.controls) {
            if (!allowed.count(Field::Controllers)) return notPermitted("the reply changes controllers or bends on lane " + bt.name + ", which is not a permitted field");
            if (bt.locked) return refuse("regen.lock_violation", "the reply changes controllers on the locked lane " + bt.name);
            rt.controls = nt.controls;
            ++lc.changed;
            rangesByOcc["song " + bt.name + " controllers"].insert(0);
            if (!part.contains(std::nullopt, i)) outside.insert("song " + bt.name + " controllers");
        }
        rt.sortEvents();
        changedTotal += static_cast<std::size_t>(lc.changed);
        if (lc.changed) chk.changes.push_back(lc);
    }
    if (changedTotal == 0) return refuse("ai.verb.no_op", "the reply changes no note of the song");
    for (const auto& [k, bars] : rangesByOcc) {
        chk.affectedRanges.push_back(bars.count(0) ? k : k + " bars " + std::to_string(*bars.begin()) + "-" + std::to_string(*bars.rbegin()));
        if (outside.count(k)) chk.outsidePart.push_back(chk.affectedRanges.back());
    }
    chk.requestedPart = part.text;
    recordChart(result, nx);
    if (allowed.count(Field::Program)) chk.notChecked.push_back("program changes (MG Chart SOUND lines are not compared)");
    chk.notChecked.push_back("the sentence's musical intent (\"" + req.sentence + "\")");
    chk.kind = ReplyKind::ChartFull;
    chk.scope.tracks.clear();
    for (const auto& t : base.tracks) chk.scope.tracks.push_back(t.id);
    std::sort(chk.scope.tracks.begin(), chk.scope.tracks.end());
    chk.scope.begin = 0;
    chk.scope.end = std::max(base.endTick(), result.endTick()) + 1;
    chk.resultChart = chartText;
    chk.result = std::move(result);
    return R(std::move(chk));
}

}  // namespace

edit::ScopedProposal VerbCheck::proposal(const VerbRequest& request, const Composition& base) const {
    edit::ScopedProposal p;
    p.baseToken = request.baseToken;
    p.base = base;
    p.result = result ? *result : base;
    p.scope = scope;
    p.report.scope = scope;
    p.report.eventHash = edit::canonicalEventHash(p.result, scope.tracks);
    p.extraProtected = extraProtected;
    p.earlyNotes = kEarlyNotesRule;  // MG-5404: the reply was checked by it
    return p;
}

bool holdsChartText(std::string_view text) {
    for (const auto& line : splitLines(text)) {
        if (trimmed(line).rfind("SONG ", 0) == 0) return true;
    }
    return false;
}

Result<VerbCheck> checkVerbReply(const VerbRequest& req, const Composition* base, std::string_view reply, chart::Dialect createDialect) {
    using R = Result<VerbCheck>;
    VerbCheck chk;
    chk.rawSha256 = sha256Hex(std::string(reply));
    chk.dialect = req.dialect;
    if (req.verb == Verb::Ask) {
        chk.kind = ReplyKind::Text;
        chk.text = std::string(reply);
        chk.barRefs = barRefsIn(chk.text, base ? base->totalBars() : 0);
        return R(std::move(chk));
    }
    const Blocks b = parseBlocks(reply);
    if (req.verb == Verb::Create) {
        std::optional<std::string> text = b.chart;
        if (!text && std::string(reply).find("END OF SONG") != std::string::npos && std::string(reply).find("SONG ") != std::string::npos)
            text = std::string(reply);
        // MG-4260: a song that stops before its end line, without markers, is a cut-off song and not a decline.
        if (!text && !b.decline && holdsChartText(reply)) text = std::string(reply);
        if (!text) {
            chk.kind = ReplyKind::Decline;
            chk.text = std::string(reply);
            return R(std::move(chk));
        }
        const chart::Dialect d = dialectNamedIn(req.sentence).value_or(createDialect);
        chk.dialect = d;
        chk.kind = ReplyKind::ChartSong;
        chk.resultChart = *text;
        const auto doc = findingsOf(*text, d);
        chk.cutOff = !doc.finished || !doc.fatal.empty();  // MG-4619
        chk.diagnostics = refusingFindings(doc);
        chk.warnings = newFindings({}, doc, false);  // MG-4260: shown before Apply, never a refusal
        if (!chk.diagnostics.empty()) return R(std::move(chk));
        auto song = expandText(*text, d, nullptr);
        if (!song.ok()) {
            chk.diagnostics.push_back(song.error().code + ": " + song.error().message);
            return R(std::move(chk));
        }
        Composition r = std::move(song).take();
        r.metadata[kEventsShaKey] = sha256Hex(chartEventsText(r));
        for (const auto& t : r.tracks) chk.scope.tracks.push_back(t.id);
        std::sort(chk.scope.tracks.begin(), chk.scope.tracks.end());
        chk.scope.end = r.endTick() + 1;
        chk.notChecked.push_back("the sentence's musical intent (\"" + req.sentence + "\")");
        chk.result = std::move(r);
        return R(std::move(chk));
    }
    if (!base) return refuse("ai.verb.no_song", "the request names no song");
    if (req.songForm != "chart") return refuse("ai.verb.no_chart_source", "the request was not built from chart text");
    if (req.verb == Verb::SectionEdit) {
        if (b.edits.empty()) {
            chk.kind = ReplyKind::Decline;
            chk.text = std::string(reply);
            return R(std::move(chk));
        }
        chk.kind = ReplyKind::Fragment;  // also when it cannot be read: only Ask is answered with a text
        return checkSectionEdit(req, *base, b, std::move(chk));
    }
    if (!b.chart) {
        chk.kind = ReplyKind::Decline;
        chk.text = std::string(reply);
        return R(std::move(chk));
    }
    chk.kind = ReplyKind::ChartFull;
    return checkGlobal(req, *base, *b.chart, std::move(chk));
}

}  // namespace mg::ai::verbs
