// MG-3620 step 1 (owner decisions 122 and 126): diagnostics for MG Chart lines that the reader silently drops or reads
// differently from the format sheets. Read only: the document, the expansion and the SMF bytes never change.
// Spec: specs/3620-mg-3620-reader-diagnostics/.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"

namespace mg::chart {

namespace {

Diagnostic make(const ChartDocument& doc, int line, Severity severity, Phase phase, const char* code, const std::string& message) {
    Diagnostic d;
    d.phase = phase;
    d.code = code;
    d.severity = severity;
    d.message = "line " + std::to_string(line) + ": " + message;
    d.span = statementSpan(doc, line);
    if (line > 0 && static_cast<std::size_t>(line) <= doc.lines.size())
        d.excerpt = py::firstChars(py::strip(doc.lines[static_cast<std::size_t>(line - 1)]), 90);
    return d;
}

std::string num(double v) { return py::formatG(v); }

bool isMark(char c) { return c == '!' || c == '~' || c == '/' || c == '\\' || c == '\''; }

bool isRest(const std::string& tok) {
    const std::string head = py::partition(tok, "*").head;
    return head == "." || head == "r";
}

// "name=+N": a leading + on an option number.
bool plusOption(const std::string& tok, std::string& name, std::string& value) {
    const auto eq = tok.find("=+");
    if (eq == std::string::npos || eq == 0 || eq + 2 >= tok.size()) return false;
    for (std::size_t i = 0; i < eq; ++i)
        if (!(tok[i] >= 'a' && tok[i] <= 'z')) return false;
    const char c = tok[eq + 2];
    if (!(c >= '0' && c <= '9') && c != '.') return false;
    name = tok.substr(0, eq);
    value = tok.substr(eq + 2);
    return true;
}

// A length token with a mark written after it ("4\").
bool markAfterLength(const std::string& tok) {
    if (tok.empty() || !(tok[0] >= '0' && tok[0] <= '9')) return false;
    std::size_t t = tok.size();
    while (t > 0 && isMark(tok[t - 1])) --t;
    if (t == tok.size()) return false;
    for (std::size_t i = 0; i < t; ++i)
        if (!((tok[i] >= '0' && tok[i] <= '9') || tok[i] == '.' || tok[i] == '/')) return false;
    return true;
}

struct LineView {
    int n = 0;
    std::string word, rest;
    const Pattern* pattern = nullptr;  // the pattern the line belongs to (nullptr outside a pattern)
    bool section = false;              // a section statement
};

// The reader's line walk (chart_reader.cpp Reader::read and Reader::line): which pattern or section each line is in.
std::vector<LineView> walk(const ChartDocument& doc) {
    std::vector<LineView> out;
    const bool funk = doc.dialect == Dialect::Funk;
    static const std::set<std::string> headInd = {"SONG", "TEMPO", "METRE", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    static const std::set<std::string> headFunk = {"SONG", "TEMPO", "METRE", "SWING", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    const auto& head = funk ? headFunk : headInd;
    const Pattern* pat = nullptr;
    bool sec = false;
    for (std::size_t i = 0; i < doc.lines.size(); ++i) {
        const int n = static_cast<int>(i) + 1;
        const std::string ln = py::strip(py::cutComment(doc.lines[i]));
        if (ln.empty() || ln.rfind("```", 0) == 0 || ln[0] == '#') continue;
        std::string up = ln;
        for (auto& c : up)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (up == "END OF SONG") break;
        const auto p = py::partition(ln, " ");
        LineView v{n, p.head, py::strip(p.tail), nullptr, false};
        if (v.word == "CHART" && n > 0) {
            bool before = true;
            for (const auto& q : doc.patterns) before = before && q.line > n;
            for (const auto& s : doc.sections) before = before && s.line > n;
            if (before) continue;
        }
        const bool sectionWord = v.word == "TEMPO" || v.word == "METRE" || (funk && v.word == "SWING");
        if (head.count(v.word) && !(sec && sectionWord)) {
            if (v.word == "PAT" || v.word == "SECTION") {
                pat = nullptr;
                sec = false;
                if (v.word == "PAT")
                    for (const auto& q : doc.patterns)
                        if (q.line == n) pat = &q;
                if (v.word == "SECTION")
                    for (const auto& s : doc.sections)
                        if (s.line == n) sec = true;
            }
            out.push_back(v);
            continue;
        }
        v.section = sec;
        v.pattern = sec ? nullptr : pat;
        out.push_back(v);
    }
    return out;
}

struct Problems {
    std::set<int> errorLines;                            // lines with any reading error
    std::map<int, std::set<std::string>> errorCodes;     // line -> codes of its reading errors
    std::map<int, std::vector<std::string>> messages;    // line -> messages of its reading errors
};

Problems problemsOf(const ChartDocument& doc) {
    Problems p;
    for (const auto& d : doc.problems) {
        if (d.songLevel || d.severity != Severity::Error || d.phase != Phase::Read) continue;
        p.errorLines.insert(d.span.line);
        p.errorCodes[d.span.line].insert(d.code);
        p.messages[d.span.line].push_back(d.message);
    }
    return p;
}

void controls(const ChartDocument& doc, std::vector<Diagnostic>& out) {
    std::set<int> seen;
    for (const auto& p : doc.patterns) {
        const double size = p.size();
        const double steps = size / p.unit;  // written steps in a bar
        for (const auto& c : p.controls) {
            if (c.line <= p.line || !seen.insert(c.line).second) continue;  // copies report nothing of their base
            if (c.bar >= p.bars) {
                out.push_back(make(doc, c.line, Severity::Warning, Phase::Check, "chart.control.outside",
                                   c.kind + " is never played: it comes after the last notes of pattern '" + p.name + "' (it would start in bar " +
                                       std::to_string(c.bar + 1) + ", the pattern has " + std::to_string(p.bars) +
                                       " bar(s)). A control acts on the bar where the next G, M or S line starts. Move this line above the notes it "
                                       "shapes, or write BAR " + std::to_string(p.bars) + " before it."));
                continue;
            }
            if (c.step >= size - 1e-9) {
                const double written = c.step / p.unit;  // from 0
                const int barAdd = static_cast<int>(std::floor(written / steps + 1e-9));
                const double stepIn = written - barAdd * steps + 1;
                out.push_back(make(doc, c.line, Severity::Warning, Phase::Check, "chart.control.outside",
                                   c.kind + " starts at step " + num(written + 1) + ", but a bar of pattern '" + p.name + "' has " + num(steps) +
                                       " steps, so it is never played. Steps count inside one bar. Write BAR " + std::to_string(c.bar + barAdd + 1) +
                                       " before it and step " + num(stepIn) + " instead."));
                continue;
            }
            if (c.values.empty() || doc.version >= 3) continue;  // CHART 3 cuts ramps at the pattern end
            const double start = c.bar * size + c.step, end = start + c.values.back(), total = p.bars * size;
            if (end > total + 1e-6) {
                const int need = static_cast<int>(std::ceil(end / size - 1e-9));
                out.push_back(make(doc, c.line, Severity::Warning, Phase::Check, "chart.control.ramp_past_end",
                                   c.kind + " runs " + num((end - total) / p.unit) + " steps past the end of pattern '" + p.name + "' (" +
                                       std::to_string(p.bars) + " bar(s), " + num(total / p.unit) +
                                       " steps). When the pattern repeats, the next ramp starts on top of this one, and the last one runs past the "
                                       "music. Shorten the ramp to " + num((total - start) / p.unit) + " steps or make the pattern " +
                                       std::to_string(need) + " bars long."));
            }
        }
    }
}

// MG-4187: an N line's notes with their marks; bracket chords ([C4 E4]) are joined as the reader joins them.
std::string joinedBrackets(const std::string& s) {
    std::string out;
    int depth = 0;
    for (char c : s) {
        if (c == '[' || c == ']') {
            depth += c == '[' ? 1 : -1;
            continue;
        }
        out += depth > 0 && c == ' ' ? ',' : c;
    }
    return out;
}

bool compound(const Metre& m) { return m.den == 8 && m.num % 3 == 0; }  // 6/8, 9/8, 12/8: the expander plays no swing

std::string metreName(const Metre& m) { return std::to_string(m.num) + "/" + std::to_string(m.den); }

// An option word ("len=0.5") written on a PAT line, "" when there is none.
std::string patOption(const ChartDocument& doc, const Pattern& p, const char* name) {
    if (p.line < 1 || static_cast<std::size_t>(p.line) > doc.lines.size()) return {};
    const std::string key = std::string(name) + "=";
    for (const auto& w : py::split(py::cutComment(doc.lines[static_cast<std::size_t>(p.line - 1)])))
        if (w.rfind(key, 0) == 0) return w;
    return {};
}

// MG-4187: marks and options the format teaches that change nothing where they are written. Notes in every version (the
// reader and the expander treat these the same in CHART 3): they describe the chart and change nothing in it, and no count of
// errors or warnings, exit code or --strict-warnings result (lead's decision of 23 December after research's MG-4221 ruling).
void markEffects(const ChartDocument& doc, const Problems& probs, const std::vector<LineView>& lines, std::vector<Diagnostic>& out) {
    const DialectInfo& info = dialectInfo(doc.dialect);
    const auto clean = [&](int n) { return !probs.errorLines.count(n); };
    struct NoteLines {
        bool any = false;    // an M, G, S, N or A line or a drum row
        bool reach = false;  // a line that len= may reach: an S or a G line (research R30; guitar G hits are left for a later entry)
    };
    std::map<const Pattern*, NoteLines> noteLines;
    for (const auto& v : lines) {
        const Pattern* p = v.pattern;
        if (!p) continue;
        const bool drumRow = p->kind == "drums" && info.drum(v.word).has_value();
        if (!(v.word == "M" || v.word == "G" || v.word == "S" || v.word == "N" || v.word == "A" || drumRow)) continue;
        NoteLines& l = noteLines[p];
        l.any = true;
        l.reach = l.reach || v.word == "S" || v.word == "G";
        if (v.word != "N" || p->kind == "drums" || !clean(v.n)) continue;
        bool loud = false, shortMark = false;
        for (const auto& tok : py::split(joinedBrackets(v.rest))) {
            const auto f = py::splitOn(tok, ":");
            if (f.size() != 4) continue;
            loud = loud || f[2].find('!') != std::string::npos;
            shortMark = shortMark || f[2].find('\'') != std::string::npos;
        }
        if (!loud && !shortMark) continue;
        const std::string marks = loud && shortMark ? "! (louder) and ' (short) have" : loud ? "! (louder) has" : "' (short) has";
        out.push_back(make(doc, v.n, Severity::Note, Phase::Check, "chart.mark.exact_ignored",
                           marks + " no effect on an N line: an N line plays the length and the loudness written in its own fields "
                                   "(step:length:notes:loudness). Write a higher loudness in the last field or a shorter length in the "
                                   "second instead."));
    }
    for (const auto& p : doc.patterns) {
        if (!clean(p.line)) continue;
        const auto found = noteLines.find(&p);
        const NoteLines l = found == noteLines.end() ? NoteLines{} : found->second;
        const std::string len = patOption(doc, p, "len"), vel = patOption(doc, p, "vel");
        if (!p.copiedFrom.empty()) {
            if (l.any || (len.empty() && vel.empty())) continue;
            const std::string opts = vel + (!vel.empty() && !len.empty() ? " and " : "") + len;
            out.push_back(make(doc, p.line, Severity::Note, Phase::Check, "chart.option.copy_unused",
                               opts + " on the copy " + p.name + " = " + p.copiedFrom + (!vel.empty() && !len.empty() ? " have" : " has") +
                                   " no effect: the copied notes keep the loudness and the length they have in " + p.copiedFrom +
                                   ", and the copy has no lines of its own. Write vel= on the section's use instead (as in 1 " + p.name +
                                   " vel=-8), or write new lines in the copy."));
            continue;
        }
        if (!len.empty() && l.any && !l.reach)
            out.push_back(make(doc, p.line, Severity::Note, Phase::Check, "chart.option.len_unused",
                               len + " on pattern " + p.name + " has no effect: len= sets the length of G hits and S lines only, and this " +
                                   "pattern has none (M and N lines carry their own lengths, drum rows theirs). Write the lengths on its " +
                                   "lines instead, or leave len= out."));
    }
    // swing is read in funk and in CHART 3; the expander plays none in 6/8, 9/8 or 12/8
    if (doc.dialect != Dialect::Funk && doc.version < 3) return;
    const auto swingWarning = [&](int n, const std::string& what, const std::set<std::string>& metres) {
        std::string list;
        for (const auto& m : metres) list += (list.empty() ? "" : ", ") + m;
        out.push_back(make(doc, n, Severity::Note, Phase::Check, "chart.swing.compound_metre",
                           what + " has no effect: swing is not played in 6/8, 9/8 or 12/8, and the music it reaches here is in " + list +
                               ". Leave it out, or write the music in a metre that swings, such as 3/4 or 4/4."));
    };
    const auto reached = [&](const Section& s, std::set<std::string>& metres) {  // false when a pattern it reaches swings
        bool all = true;
        for (const auto& u : s.uses) {
            const Pattern* q = doc.pattern(u.pattern);
            if (!q || q->swing) continue;  // a pattern's own swing= decides for it
            metres.insert(metreName(q->metre));
            all = all && compound(q->metre);
        }
        return all;
    };
    for (const auto& v : lines) {
        if (v.word != "SWING" || !clean(v.n)) continue;
        std::set<std::string> metres;
        bool all = true;
        if (v.section) {
            const Section* s = nullptr;
            for (const auto& x : doc.sections)
                if (x.line < v.n) s = &x;
            if (!s || !s->swing || *s->swing == 50) continue;
            all = reached(*s, metres);
        } else {
            if (doc.swing == 50) continue;
            for (const auto& s : doc.sections)
                if (!s.swing) all = reached(s, metres) && all;
        }
        if (all && !metres.empty()) swingWarning(v.n, "SWING " + v.rest, metres);
    }
    for (const auto& p : doc.patterns) {
        const std::string sw = patOption(doc, p, "swing");
        if (sw.empty() || !p.swing || *p.swing == 50 || !compound(p.metre) || !clean(p.line)) continue;
        swingWarning(p.line, sw + " on pattern " + p.name, {metreName(p.metre)});
    }
}

}  // namespace

std::vector<Diagnostic> readerDiagnostics(const ChartDocument& doc, bool marks) {
    std::vector<Diagnostic> out;
    if (!doc.fatal.empty()) return out;
    const Problems probs = problemsOf(doc);
    controls(doc, out);
    struct Carry {
        int at = 0, line = 0;
        std::vector<int> lines;
        int lateAt = 0, lateLine = 0;  // MG-4187: the last @ before the first line whose own @ comes after its first note
        std::vector<int> late;
    };
    std::map<const Pattern*, Carry> carry;
    std::vector<const Pattern*> carryOrder;
    const bool v3 = doc.version >= 3;  // MG-3620 step 2: CHART 3 gives these lines their written meaning
    const auto lines = walk(doc);
    if (marks) markEffects(doc, probs, lines, out);  // MG-4187
    for (const auto& v : lines) {
        const bool clean = !probs.errorLines.count(v.n);
        if (v3) {
            // FR-15: CLEAR a:s without an end step still clears to the end of the bar
            if (clean && v.pattern && v.word == "CLEAR") {
                const auto colon = v.rest.find(':');
                if (colon != std::string::npos && v.rest.find('-', colon) == std::string::npos) {
                    const std::string a = v.rest.substr(0, colon), st = py::strip(v.rest.substr(colon + 1));
                    out.push_back(make(doc, v.n, Severity::Warning, Phase::Check, "chart.clear.open_end",
                                       "CLEAR " + v.rest + " removes everything in pattern '" + v.pattern->name + "' from bar " + a + " step " + st +
                                           " to the end of the bar. To clear one step write CLEAR " + a + ":" + st + "-" + st +
                                           "; to clear to the bar end write CLEAR " + a + ":" + st + "-" + num(v.pattern->size() / v.pattern->unit) + "."));
                }
            }
            continue;
        }
        // FR-6: name=+N
        {
            const auto words = py::split(v.rest);
            for (const auto& tok : words) {
                std::string name, value;
                if (!plusOption(tok, name, value)) continue;
                bool refused = false;
                if (auto it = probs.messages.find(v.n); it != probs.messages.end())
                    for (const auto& m : it->second) refused = refused || (m.rfind("not a number: +", 0) == 0);
                if (refused)
                    out.push_back(make(doc, v.n, Severity::Error, Phase::Read, "chart.number.plus_sign",
                                       name + "=+" + value + " is refused here: a leading + is not read in from and LAYER options. Write " + name + "=" +
                                           value + " instead."));
                else if (clean)
                    out.push_back(make(doc, v.n, Severity::Warning, Phase::Check, "chart.number.plus_sign",
                                       "write " + name + "=" + value + ", not " + name + "=+" + value +
                                           ": a leading + is refused in from and LAYER options, so write option numbers without +."));
                break;
            }
        }
        const Pattern* p = v.pattern;
        if (!p) continue;
        // FR-7: funk-only forms in industrial charts, where the reader already refuses the line
        if (doc.dialect == Dialect::Industrial) {
            const auto codes = probs.errorCodes.find(v.n);
            const auto has = [&](const char* code) { return codes != probs.errorCodes.end() && codes->second.count(code); };
            if (p->kind == "drums" && dialectInfo(doc.dialect).drum(v.word) && v.rest.find('O') != std::string::npos && has("chart.syntax.grid_char")) {
                out.push_back(make(doc, v.n, Severity::Error, Phase::Read, "chart.dialect.funk_only",
                                   "'O' in a drum row is funk-only and is not read in industrial charts. Write X or x instead (industrial drum letters "
                                   "are X x o g .)."));
                continue;
            }
            if (v.word == "N" && v.rest.find('[') != std::string::npos && has("chart.syntax.note")) {
                out.push_back(make(doc, v.n, Severity::Error, Phase::Read, "chart.dialect.funk_only",
                                   "a bracket chord inside N is funk-only and is not read in industrial charts. Write the notes with commas instead, as "
                                   "in N 1:4:C4,E4,G4:80."));
                continue;
            }
            if (v.word == "M" && has("chart.syntax.number")) {
                bool found = false;
                for (const auto& tok : py::split(py::replaceAll(v.rest, "|", " "))) found = found || markAfterLength(tok);
                if (found) {
                    out.push_back(make(doc, v.n, Severity::Error, Phase::Read, "chart.dialect.funk_only",
                                       "a mark after a length (as in C5 4\\) is funk-only and is not read in industrial charts. Write the mark on "
                                       "the note instead, as in C5\\ 4."));
                    continue;
                }
            }
        }
        if (!clean) continue;
        // FR-5: ' on G and S lines
        if (v.word == "G" || v.word == "S") {
            const std::string notes = v.word == "G" ? py::partition(v.rest, ":").tail : v.rest;
            bool mark = false;
            for (const auto& tok : py::tokens(py::expandRepeats(py::replaceAll(notes, "|", " ")))) mark = mark || tok.find('\'') != std::string::npos;
            if (mark) {
                const std::string keep = p->kind == "guitar" ? "these hits keep their grid length"
                                                             : "these notes keep the pattern's length (len=" + num(p->length) + ")";
                out.push_back(make(doc, v.n, Severity::Warning, Phase::Check, "chart.mark.short_ignored",
                                   "' (short) has no effect on a " + v.word + " line; " + keep +
                                       ". For short notes here, set len= on the PAT, or write them on an M line where ' works."));
            }
            continue;
        }
        // FR-3 and FR-4: @ on M lines
        if (v.word != "M") continue;
        std::vector<std::string> w;
        try {
            w = py::tokens(py::expandRepeats(py::replaceAll(v.rest, "|", " ")));
        } catch (const py::PyError&) {
            continue;
        }
        std::optional<int> at;
        bool notes = false, lead = false;  // MG-4187: lead = the line's @ stands before its first note
        try {
            for (std::size_t k = 0; k < w.size();) {
                if (w[k][0] == '@') {
                    if (!at) {
                        at = static_cast<int>(py::toInt(w[k].substr(1)));
                        lead = !notes;
                    }
                    ++k;
                    continue;
                }
                if (!isRest(w[k])) notes = true;
                k += 2;
            }
        } catch (const py::PyError&) {
            continue;
        }
        Carry& c = carry[p];
        if (std::find(carryOrder.begin(), carryOrder.end(), p) == carryOrder.end()) carryOrder.push_back(p);
        if (at && !notes) {
            out.push_back(make(doc, v.n, Severity::Warning, Phase::Check, "chart.velocity.rest_only",
                               "@" + std::to_string(*at) + " is on a line with only rests, so it does nothing; the next M line starts again at 100. Put @" +
                                   std::to_string(*at) + " at the start of the next line that has notes."));
            continue;
        }
        if (!notes) continue;
        if (at) {
            // MG-4187: a line whose own @ comes after its first note plays those first notes at 100 (a note of its own)
            if (marks && !lead && c.line > 0 && std::abs(c.at - 100) >= 10) {
                if (c.late.empty()) {
                    c.lateAt = c.at;
                    c.lateLine = c.line;
                }
                c.late.push_back(v.n);
            }
            c.at = *at;
            c.line = v.n;
        } else if (c.line > 0 && std::abs(c.at - 100) >= 10) {
            c.lines.push_back(v.n);
        }
    }
    const auto joined = [](const std::vector<int>& v) {
        std::string list;
        for (std::size_t i = 0; i < v.size(); ++i) list += (i ? ", " : "") + std::to_string(v[i]);
        return list;
    };
    for (const Pattern* p : carryOrder) {
        const Carry& c = carry[p];
        if (!c.lines.empty())
            out.push_back(make(doc, c.lines.front(), Severity::Warning, Phase::Check, "chart.velocity.not_carried",
                               "pattern '" + p->name + "': line(s) " + joined(c.lines) + " play at 100 because they have no @ of their own; an @ on an earlier M line (last @" +
                                   std::to_string(c.at) + " on line " + std::to_string(c.line) +
                                   ") lasts only to the end of that line. If they should play at that loudness, start each of them with its @, for example @" +
                                   std::to_string(c.at) + "."));
        if (!c.late.empty())  // MG-4187: a note, so the warning above counts exactly the lines it counted before
            out.push_back(make(doc, c.late.front(), Severity::Note, Phase::Check, "chart.velocity.late_at",
                               "pattern '" + p->name + "': line(s) " + joined(c.late) + " have their @ after their first note, so the notes before it play at 100; an @ on an earlier M line (last @" +
                                   std::to_string(c.lateAt) + " on line " + std::to_string(c.lateLine) +
                                   ") lasts only to the end of that line. If they should play at that loudness, put the @ at the start of each of them, for example @" +
                                   std::to_string(c.lateAt) + "."));
    }
    std::stable_sort(out.begin(), out.end(), [](const Diagnostic& a, const Diagnostic& b) { return a.span.line < b.span.line; });
    return out;
}

void mergeReaderDiagnostics(const std::vector<Diagnostic>& diags, std::vector<Diagnostic>& findings) {
    static const std::set<std::string> generic = {"chart.syntax.grid_char", "chart.syntax.note", "chart.syntax.number"};
    std::vector<Diagnostic> warnings;
    for (const auto& d : diags) {
        if (d.severity != Severity::Error) {
            warnings.push_back(d);
            continue;
        }
        auto first = findings.end();
        for (auto it = findings.begin(); it != findings.end();) {
            if (!it->songLevel && it->phase == Phase::Read && it->severity == Severity::Error && it->span.line == d.span.line && generic.count(it->code)) {
                if (first == findings.end()) {
                    *it = d;
                    first = it;
                    ++it;
                } else {
                    const auto off = first - findings.begin();
                    it = findings.erase(it);
                    first = findings.begin() + off;
                }
            } else {
                ++it;
            }
        }
    }
    findings.insert(findings.end(), warnings.begin(), warnings.end());
}

std::string diagnosticLine(const Diagnostic& d) { return std::string(severityName(d.severity)) + " " + d.code + ": " + d.message; }

const std::vector<std::string>& unplayedControlCodes() {  // MG-3742
    static const std::vector<std::string> codes = {"chart.control.outside", "chart.control.ramp_past_end", "chart.velocity.not_carried",
                                                   "chart.velocity.rest_only", "chart.mark.short_ignored"};
    return codes;
}

bool isMarksNoteCode(std::string_view code) {  // MG-4187, and the last one MG-4221
    for (const char* c : {"chart.note.over_kit", "chart.note.layer_skipped", "chart.mark.exact_ignored", "chart.option.len_unused",
                          "chart.option.copy_unused", "chart.swing.compound_metre", "chart.velocity.late_at", "chart.note.louder_hit_lost"})
        if (code == c) return true;
    return false;
}

bool isUnplayedControlCode(std::string_view code) {
    for (const auto& c : unplayedControlCodes())
        if (c == code) return true;
    return false;
}

std::string unplayedControlSentence(std::string_view code) {
    if (code == "chart.control.outside")
        return "The control starts after the last notes of its pattern or outside its bar, so it is never played. Move its line above the notes it shapes.";
    if (code == "chart.control.ramp_past_end") return "The ramp runs past the end of its pattern. Make the ramp shorter or the pattern longer.";
    if (code == "chart.velocity.not_carried")
        return "These notes play at 100, because an @ on an earlier line lasts only to the end of that line. Start each line with its own @.";
    if (code == "chart.velocity.rest_only") return "The @ is on a line with only rests. Put it at the start of the next line that has notes.";
    if (code == "chart.mark.short_ignored")
        return "The mark ' for a short note does nothing on a G or S line. Set len= on the PAT, or write the notes on an M line.";
    return {};
}

std::vector<Diagnostic> unplayedControls(const std::vector<Diagnostic>& diags) {
    const auto rank = [](const std::string& code) {
        const auto& codes = unplayedControlCodes();
        return static_cast<std::size_t>(std::find(codes.begin(), codes.end(), code) - codes.begin());
    };
    std::vector<Diagnostic> out;
    for (const auto& d : diags)
        if (d.severity == Severity::Warning && isUnplayedControlCode(d.code)) out.push_back(d);
    std::stable_sort(out.begin(), out.end(), [&](const Diagnostic& a, const Diagnostic& b) {
        if (a.span.line != b.span.line) return a.span.line < b.span.line;
        return rank(a.code) < rank(b.code);
    });
    return out;
}

}  // namespace mg::chart
