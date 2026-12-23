// MG-2708: the preview of an offered fix.
#include "midigenesis/orchestration/fix_preview.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <utility>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/orchestration/lock_check.h"

namespace mg::orch {

namespace {

bool isJsonPlan(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    return first != std::string_view::npos && text[first] == '{';
}

std::vector<std::string> linesOf(std::string_view text) {
    std::vector<std::string> out;
    std::size_t from = 0;
    while (from <= text.size()) {
        const std::size_t stop = std::min(text.find('\n', from), text.size());
        std::string line(text.substr(from, stop - from));
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(mgl::sanitizeText(line));
        from = stop + 1;
    }
    return out;
}

// The changed lines: edits that share a line are one change.
std::vector<PreviewChange> textChanges(std::string_view plan, const mgl::Fix& fix) {
    std::vector<mgl::FixEdit> edits = fix.edits;
    std::sort(edits.begin(), edits.end(), [](const mgl::FixEdit& a, const mgl::FixEdit& b) { return a.start < b.start; });
    std::vector<PreviewChange> out;
    for (std::size_t i = 0; i < edits.size();) {
        const std::size_t lineBreak = edits[i].start == 0 ? std::string_view::npos : plan.rfind('\n', edits[i].start - 1);
        const std::size_t from = lineBreak == std::string_view::npos ? 0 : lineBreak + 1;
        std::size_t to = std::min(plan.find('\n', edits[i].end), plan.size());
        std::string after(plan.substr(from, edits[i].start - from));
        std::size_t copied = edits[i].start;
        for (; i < edits.size() && edits[i].start <= to; ++i) {
            after += std::string(plan.substr(copied, edits[i].start - copied)) + edits[i].replacement;
            copied = edits[i].end;
            to = std::max(to, std::min(plan.find('\n', copied), plan.size()));
        }
        after += plan.substr(copied, to - copied);
        PreviewChange c;
        c.line = 1 + static_cast<int>(std::count(plan.begin(), plan.begin() + static_cast<std::ptrdiff_t>(from), '\n'));
        c.before = linesOf(plan.substr(from, to - from));
        c.after = linesOf(after);
        out.push_back(std::move(c));
    }
    return out;
}

std::string valueAt(const Json& doc, const std::string& pointer) {
    const Json* at = &doc;
    std::size_t from = 1;
    while (from <= pointer.size()) {
        const std::size_t stop = std::min(pointer.find('/', from), pointer.size());
        const std::string key = pointer.substr(from, stop - from);
        if (at->isObject() && at->contains(key)) {
            at = &(*at)[key];
        } else if (at->isArray() && !key.empty() && key.size() < 7 && key.find_first_not_of("0123456789") == std::string::npos &&
                   static_cast<std::size_t>(std::stoi(key)) < at->size()) {
            at = &at->asArray()[static_cast<std::size_t>(std::stoi(key))];
        } else {
            return {};
        }
        from = stop + 1;
    }
    return at->isString() ? mgl::sanitizeText(at->asString()) : at->dump();
}

std::string metreOf(const mgl::Document& doc) {
    std::map<int, std::string> byBar = {{1, "4/4"}};
    for (const mgl::MeterStmt& m : doc.meters) byBar[m.bar.value_or(1)] = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
    std::string out;
    for (const auto& [bar, metre] : byBar) out += (out.empty() ? "bar " : ", bar ") + std::to_string(bar) + ": " + metre;
    return out;
}

bool hasLocks(const Composition& song) {
    if (mgl::compositionHasLocks(song)) return true;
    const auto regions = regionLocksOf(song);
    return !regions.ok() || !regions.value().empty();
}

int barOf(const Composition& song, Tick tick) { return song.timeMap.tickToBar(std::max<Tick>(tick, 0)).bar + 1; }

bool inPassage(const FixPreviewOptions& o, int bar) { return o.firstBar == 0 || (bar >= o.firstBar && bar <= o.lastBar); }

PreviewNotes notesOf(const Composition& song, const char* source, const FixPreviewOptions& options) {
    PreviewNotes out;
    out.available = true;
    out.source = source;
    using Row = std::pair<std::tuple<Tick, std::size_t, int>, PreviewNote>;
    std::vector<Row> rows;
    for (std::size_t t = 0; t < song.tracks.size(); ++t) {
        for (const Note& n : song.tracks[t].notes) {
            const BarPosition at = song.timeMap.tickToBar(std::max<Tick>(n.start, 0));
            if (!inPassage(options, at.bar + 1)) continue;
            PreviewNote row;
            row.track = song.tracks[t].name;
            row.bar = at.bar + 1;
            row.beat = 1.0 + static_cast<double>(at.tickInBar) / static_cast<double>(song.timeMap.ticksPerBeat(at.bar));
            row.pitch = n.pitch;
            row.length = static_cast<double>(n.duration) / static_cast<double>(song.timeMap.ppq());
            row.velocity = n.velocity;
            rows.push_back({{n.start, t, n.pitch}, std::move(row)});
        }
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.first < b.first; });
    out.total = rows.size();
    for (std::size_t i = 0; i < rows.size() && i < kMaxPreviewNotes; ++i) out.notes.push_back(std::move(rows[i].second));
    return out;
}

// Counts of equal notes, so that two equal notes at one place are two. Ticks are scaled by the other song's resolution.
using NoteCounts = std::map<std::tuple<std::string, Tick, Tick, int, int>, std::pair<int, int>>;  // -> count, bar
NoteCounts countNotes(const Composition& song, int scale) {
    NoteCounts out;
    for (const Track& t : song.tracks)
        for (const Note& n : t.notes) {
            auto& entry = out[{t.name, n.start * scale, n.duration * scale, n.pitch, n.velocity}];
            ++entry.first;
            entry.second = barOf(song, n.start);
        }
    return out;
}

// Notes of `from` that `other` does not have: inside the passage, outside it.
std::pair<std::size_t, std::size_t> missing(const NoteCounts& from, const NoteCounts& other, const FixPreviewOptions& options) {
    std::size_t inside = 0, outside = 0;
    for (const auto& [key, entry] : from) {
        const auto same = other.find(key);
        const int gone = entry.first - (same == other.end() ? 0 : same->second.first);
        if (gone > 0) (inPassage(options, entry.second) ? inside : outside) += static_cast<std::size_t>(gone);
    }
    return {inside, outside};
}

std::string plainNumber(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.3f", value);
    std::string s = text;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

}  // namespace

Result<FixPreview> previewFixOf(std::string_view plan, const mgl::Diagnostic& problem, const mgl::Fix& fix, const FixPreviewOptions& options) {
    using R = Result<FixPreview>;
    if ((options.firstBar != 0 || options.lastBar != 0) && (options.firstBar < 1 || options.lastBar < options.firstBar))
        return R::fail("mgl.fix.bad_passage", "the passage must start at bar 1 or later and must not end before it starts");
    FixPreview p;
    p.problem = problem;
    p.rationale = fix.rationale;
    p.firstBar = options.firstBar;
    p.lastBar = options.lastBar;
    if (isJsonPlan(plan)) {
        const auto doc = Json::parse(plan);
        if (!doc.ok()) return R(doc.error());
        const auto fixed = mgl::applyFixJson(doc.value(), fix);
        if (!fixed.ok()) return R(fixed.error());
        p.corrected = fixed.value().dump(2) + "\n";
        for (const mgl::FixEdit& e : fix.edits)
            p.changes.push_back({0, {valueAt(doc.value(), e.pointer)}, {valueAt(fixed.value(), e.pointer)}, e.pointer});
    } else {
        const auto fixed = mgl::applyFix(plan, fix);
        if (!fixed.ok()) return R(fixed.error());
        p.corrected = fixed.value();
        p.changes = textChanges(plan, fix);
    }

    const mgl::PlanCheck before = mgl::checkPlan(plan, options.base);
    const mgl::PlanCheck after = mgl::checkPlan(p.corrected, options.base);
    std::vector<mgl::Diagnostic> found = after.diagnostics;

    std::optional<Composition> songAfter;
    if (after.ok()) {
        mgl::CompileOptions compile;
        compile.seed = options.seed;
        compile.base = options.base;
        mgl::CompileResult made = mgl::compile(*after.document, compile);
        if (made.ok()) p.engineSwaps = mgl::engineSwaps(made);
        songAfter = std::move(made.composition);
        // The check compiles with its own seed, so an error of this seed is still to be told.
        for (mgl::Diagnostic& d : made.diagnostics)
            if (d.severity == mgl::Severity::Error) found.push_back(std::move(d));
    }
    std::optional<Composition> planBefore;
    if (!options.base && before.ok()) {
        mgl::CompileOptions compile;
        compile.seed = options.seed;
        planBefore = mgl::compile(*before.document, compile).composition;
    }
    const Composition* songBefore = options.base ? options.base : planBefore ? &*planBefore : nullptr;

    if (options.firstBar != 0 && (songBefore || songAfter)) {
        const int bars = std::max(songBefore ? songBefore->totalBars() : 0, songAfter ? songAfter->totalBars() : 0);
        if (options.lastBar > bars)
            return R::fail("mgl.fix.bad_passage", "the passage ends at bar " + std::to_string(options.lastBar) + ", but the song has " +
                                                      std::to_string(bars) + " bars");
    }

    // Problems
    if (mgl::countCode(found, problem.code) >= std::max<std::size_t>(mgl::countCode(before.diagnostics, problem.code), 1))
        p.reasons.push_back({"mgl.fix.problem_remains", "the corrected plan still has the problem " + problem.code});
    std::set<std::string> known, fresh;
    for (const mgl::Diagnostic& d : before.diagnostics)
        if (d.severity == mgl::Severity::Error) known.insert(d.code);
    for (const mgl::Diagnostic& d : found) {
        if (d.severity == mgl::Severity::Error && !known.count(d.code) && fresh.insert(d.code).second)
            p.reasons.push_back({"mgl.fix.new_error", "an error that was not reported before: " + d.code + ": " + d.message});
        if (d.severity != mgl::Severity::Note) p.left.push_back(d);
    }

    // Metre
    if (before.document) p.metreBefore = metreOf(*before.document);
    if (after.document) p.metreAfter = metreOf(*after.document);
    p.metreState = p.metreBefore.empty() || p.metreAfter.empty() ? "not_known" : p.metreBefore == p.metreAfter ? "equal" : "changed";
    if (p.metreState == "changed")
        p.reasons.push_back({"mgl.fix.metre_changed", "the metre changes from " + p.metreBefore + " to " + p.metreAfter});

    // Locked music
    if (!options.base || !hasLocks(*options.base)) {
        p.lockState = "none";
    } else if (!songAfter) {
        p.lockState = "not_known";
    } else {
        const Status kept = checkLocksBeforeSaving(*options.base, *songAfter, ControllerSource::PlanOnly);
        p.lockState = kept.ok() ? "kept" : "changed";
        if (!kept.ok()) p.reasons.push_back({"mgl.fix.locked_changed", kept.error().message});
    }

    // Notes
    if (songBefore) p.before = notesOf(*songBefore, options.base ? "song" : "plan", options);
    else p.before.source = "no song was given, and the plan before the fix cannot be played";
    if (songAfter) p.after = notesOf(*songAfter, "plan", options);
    else p.after.source = "the corrected plan still has errors, so it cannot be played yet";
    if (songBefore && songAfter) {
        p.compared = true;
        const NoteCounts a = countNotes(*songBefore, songAfter->timeMap.ppq()), b = countNotes(*songAfter, songBefore->timeMap.ppq());
        std::tie(p.removed, p.removedOutside) = missing(a, b, options);
        std::tie(p.added, p.addedOutside) = missing(b, a, options);
    }
    return p;
}

Result<FixPreview> previewFix(std::string_view plan, std::size_t number, const FixPreviewOptions& options) {
    using R = Result<FixPreview>;
    // Without the song, so that the numbers are those of `mgl validate`.
    const std::vector<mgl::Diagnostic> problems = mgl::checkPlan(plan).diagnostics;
    if (number > problems.size() || (number == 0 && problems.empty()))
        return problems.empty() ? R::fail("mgl.fix.none", "the plan has no problem, so there is nothing to fix")
                                : R::fail("mgl.fix.no_such_problem", "problem " + std::to_string(number) + " does not exist: the plan has problems 1 to " +
                                                                         std::to_string(problems.size()));
    if (number == 0) {
        const auto first = std::find_if(problems.begin(), problems.end(), [](const mgl::Diagnostic& d) { return !d.fixes.empty(); });
        if (first == problems.end()) return R::fail("mgl.fix.none", "no problem of this plan offers a fix");
        number = static_cast<std::size_t>(first - problems.begin()) + 1;
    }
    const mgl::Diagnostic& problem = problems[number - 1];
    if (problem.fixes.empty())
        return R::fail("mgl.fix.none", "problem " + std::to_string(number) + " (" + problem.code + ") offers no fix");
    R made = previewFixOf(plan, problem, problem.fixes.front(), options);
    if (made.ok()) made.value().number = number;
    return made;
}

std::string fixPreviewText(const FixPreview& p) {
    std::string out = p.number > 0 ? "problem " + std::to_string(p.number) + ": " : std::string("problem: ");
    out += mgl::formatDiagnostic(p.problem) + "\nfix: " + mgl::sanitizeText(p.rationale) + "\n";
    for (const PreviewChange& c : p.changes) {
        out += c.pointer.empty() ? "line " + std::to_string(c.line) + "\n" : "at " + mgl::sanitizeText(c.pointer) + "\n";
        for (const std::string& line : c.before) out += "- " + line + "\n";
        for (const std::string& line : c.after) out += "+ " + line + "\n";
    }
    if (p.metreState == "equal") out += "metre: unchanged (" + p.metreAfter + ")\n";
    else if (p.metreState == "changed") out += "metre: changed from " + p.metreBefore + " to " + p.metreAfter + "\n";
    else out += "metre: not known before the fix" + (p.metreAfter.empty() ? std::string(" nor after it\n") : "; after it " + p.metreAfter + "\n");
    if (p.lockState == "none") out += "locks: nothing is locked\n";
    else if (p.lockState == "kept") out += "locks: everything locked stays as it is\n";
    else if (p.lockState == "changed") out += "locks: locked music would change\n";
    else out += "locks: not known, because the corrected plan cannot be played yet\n";
    const std::string passage = p.firstBar == 0 ? std::string("whole song") : "bars " + std::to_string(p.firstBar) + "-" + std::to_string(p.lastBar);
    for (const bool first : {true, false}) {
        const PreviewNotes& n = first ? p.before : p.after;
        out += std::string("notes ") + (first ? "before" : "after") + " (" + passage + "): ";
        if (!n.available) {
            out += "not available: " + n.source + "\n";
            continue;
        }
        out += std::to_string(n.total) + ", from the " + n.source + "\n";
        for (const PreviewNote& x : n.notes)
            out += "  " + mgl::sanitizeText(x.track, 64) + ": bar " + std::to_string(x.bar) + " beat " + plainNumber(x.beat) + " " +
                   midi::live::noteName(x.pitch) + " length " + plainNumber(x.length) + " velocity " + std::to_string(x.velocity) + "\n";
        if (n.total > n.notes.size()) out += "  ... " + std::to_string(n.total - n.notes.size()) + " more\n";
    }
    if (p.compared) {
        out += "difference: " + std::to_string(p.added) + " notes added, " + std::to_string(p.removed) + " removed";
        if (p.firstBar != 0)
            out += "; outside the passage " + std::to_string(p.addedOutside) + " added, " + std::to_string(p.removedOutside) + " removed";
        out += "\n";
    }
    if (p.engineSwaps) out += gen::engineSwapLines(*p.engineSwaps);
    out += "problems left: " + std::to_string(p.left.size()) + "\n";
    for (const mgl::Diagnostic& d : p.left) out += "  " + mgl::formatDiagnostic(d) + "\n";
    for (const PreviewReason& r : p.reasons) out += r.code + ": " + r.text + "\n";
    if (p.safe()) return out + "safe to apply\n";
    out += "not safe:";
    std::set<std::string> named;
    for (const PreviewReason& r : p.reasons)
        if (named.insert(r.code).second) out += " " + r.code;
    return out + "\n";
}

Json fixPreviewJson(const FixPreview& p) {
    const auto count = [](std::size_t n) { return Json(static_cast<std::uint64_t>(n)); };
    const auto problemJson = [](const mgl::Diagnostic& d) {
        Json o = Json::object();
        o["severity"] = mgl::severityName(d.severity);
        o["code"] = d.code;
        o["message"] = d.message;
        if (d.location.known()) {
            o["line"] = Json(d.location.line);
            o["column"] = Json(d.location.column);
        }
        if (!d.path.empty()) o["path"] = d.path;
        return o;
    };
    const auto notesJson = [&count](const PreviewNotes& n) {
        Json o = Json::object();
        o["state"] = n.available ? "listed" : "not_available";
        o[n.available ? "source" : "reason"] = n.source;
        if (!n.available) return o;
        o["total"] = count(n.total);
        Json rows = Json::array();
        for (const PreviewNote& x : n.notes) {
            Json r = Json::object();
            r["track"] = x.track;
            r["bar"] = Json(x.bar);
            r["beat"] = Json(x.beat);
            r["pitch"] = Json(x.pitch);
            r["length"] = Json(x.length);
            r["velocity"] = Json(x.velocity);
            rows.push(std::move(r));
        }
        o["notes"] = std::move(rows);
        return o;
    };
    Json j = Json::object();
    j["schema"] = kFixPreviewSchema;
    if (p.engineSwaps) gen::addEngineSwaps(j, *p.engineSwaps);
    j["safe"] = Json(p.safe());
    Json problem = problemJson(p.problem);
    if (p.number > 0) problem["number"] = count(p.number);
    j["problem"] = std::move(problem);
    j["rationale"] = p.rationale;
    Json changes = Json::array();
    for (const PreviewChange& c : p.changes) {
        Json o = Json::object();
        if (c.pointer.empty()) {
            o["line"] = Json(c.line);
            Json before = Json::array(), after = Json::array();
            for (const std::string& line : c.before) before.push(Json(line));
            for (const std::string& line : c.after) after.push(Json(line));
            o["before"] = std::move(before);
            o["after"] = std::move(after);
        } else {
            o["pointer"] = c.pointer;
            o["before"] = c.before.front();
            o["after"] = c.after.front();
        }
        changes.push(std::move(o));
    }
    j["changes"] = std::move(changes);
    Json left = Json::array();
    for (const mgl::Diagnostic& d : p.left) left.push(problemJson(d));
    j["problems_left"] = std::move(left);
    Json metre = Json::object();
    metre["state"] = p.metreState;
    if (!p.metreBefore.empty()) metre["before"] = p.metreBefore;
    if (!p.metreAfter.empty()) metre["after"] = p.metreAfter;
    j["metre"] = std::move(metre);
    j["locks"] = p.lockState;
    Json passage = Json::object();
    passage["whole_song"] = Json(p.firstBar == 0);
    if (p.firstBar != 0) {
        passage["first_bar"] = Json(p.firstBar);
        passage["last_bar"] = Json(p.lastBar);
    }
    j["passage"] = std::move(passage);
    j["notes_before"] = notesJson(p.before);
    j["notes_after"] = notesJson(p.after);
    if (p.compared) {
        Json d = Json::object();
        d["added"] = count(p.added);
        d["removed"] = count(p.removed);
        d["added_outside"] = count(p.addedOutside);
        d["removed_outside"] = count(p.removedOutside);
        j["difference"] = std::move(d);
    }
    Json reasons = Json::array();
    for (const PreviewReason& r : p.reasons) {
        Json o = Json::object();
        o["code"] = r.code;
        o["text"] = r.text;
        reasons.push(std::move(o));
    }
    j["reasons"] = std::move(reasons);
    return j;
}

}  // namespace mg::orch
