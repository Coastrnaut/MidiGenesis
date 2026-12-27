// MG-973 (Round 7 HB): governance.r6_drift_<mode> (clean|planted|unmarked), converted from
// tests/r6/paper/drift/test_drift.py (MG-824): `mg_evidence tables drift` on fixture manuscripts (never of record).
// A fixture manuscript is the real docs/lab/paper/manuscript.md (read only) with a marked results section inserted
// after the `## 5. Results` heading: prose without numerals, the two synthetic fragments of fixtures/tables/ and one
// sentence per inline number. The planted case is the former E27 study: 8 edit classes and 4 benign classes at 40
// seeded positions each (CPython's generator re-implemented in tests/r6/hb/pyrandom.h, checked first), one edit per
// manuscript; the numeral-spot, column-cell, plant and benign routines are ported line by line. The old file called
// the drift check in-process; here every manuscript goes to `mg_evidence tables drift` as a subprocess (at most four
// at once). Assertion ids: specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_drift.md.
#include "decimal_text.h"
#include "files.h"
#include "hb_claims_root.h"
#include "hb_evidence.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "pyrandom.h"
#include "report.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <optional>
#include <regex>
#include <set>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <utility>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using Lines = std::vector<std::string>;

constexpr int kPositions = 40;
const char* const kEdits[] = {"digit_change", "extra_digit", "interval_bound", "sign_flip", "outcome_word", "row_swap",
                              "n_change", "unmarked_number"};
const char* const kBenign[] = {"whitespace", "reflow", "prose_outside_markers", "identical_repaste"};
const char* const kProse = "The planted results below are synthetic and labelled as such; they are not results of record.";

struct Ctx {
    mgh::Report* rep;
    hb::Bins bins;
    fs::path tmp;
    fs::path manuscript, tables, golden;
    std::map<std::string, Lines> frags;        // table id -> LF lines
    std::map<std::string, std::string> nums;   // E-NN/field -> value
    std::atomic<int> serial{0};
    // DRF-012: CPU seconds of the finished mg_evidence children (each its job's total), and whether one was unknown.
    std::mutex cpuMutex;
    double childCpu = 0.0;
    bool childCpuUnknown = false;
    double drf012Limit = 60.0;  // test-only --drf012-limit S lowers it (governance.r6_drift_planted_slow)
};

void crash(const Ctx& c, const std::string& what) { c.rep->check(false, "DRF-024", "crash: " + what); }

Lines splitLines(const std::string& text) {
    Lines out(1);
    for (char ch : text) {
        if (ch == '\n') out.emplace_back();
        else out.back() += ch;
    }
    return out;
}

std::string lf(std::string s) {
    for (auto p = s.find("\r\n"); p != std::string::npos; p = s.find("\r\n", p)) s.erase(p, 1);
    return s;
}

std::string rstrip(const std::string& s) {
    const auto e = s.find_last_not_of(" \t\r\n\f\v");
    return e == std::string::npos ? std::string() : s.substr(0, e + 1);
}

std::string joinLines(const Lines& v, const std::string& sep = "\n") {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}

bool isDigit(char ch) { return ch >= '0' && ch <= '9'; }
bool isWord(char ch) {
    const auto u = static_cast<unsigned char>(ch);
    return isDigit(ch) || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' || u >= 0x80;
}

// `-?\d+(?:\.\d+)?` anchored at p: the end of the match, or npos.
std::size_t numberAt(const std::string& s, std::size_t p) {
    std::size_t q = p;
    if (q < s.size() && s[q] == '-') ++q;
    const std::size_t d0 = q;
    while (q < s.size() && isDigit(s[q])) ++q;
    if (q == d0) return std::string::npos;
    if (q + 1 < s.size() && s[q] == '.' && isDigit(s[q + 1])) {
        ++q;
        while (q < s.size() && isDigit(s[q])) ++q;
    }
    return q;
}

using Span = std::pair<std::size_t, std::size_t>;

// NUMERAL.finditer (`(?<![\w.\-])-?\d+(?:\.\d+)?`) over s[from, to).
std::vector<Span> numerals(const std::string& s, std::size_t from = 0, std::size_t to = std::string::npos) {
    const std::string sub = s.substr(0, std::min(to, s.size()));
    std::vector<Span> out;
    for (std::size_t p = from; p < sub.size();) {
        const bool behind = p > 0 && (isWord(sub[p - 1]) || sub[p - 1] == '.' || sub[p - 1] == '-');
        const std::size_t q = behind ? std::string::npos : numberAt(sub, p);
        if (q != std::string::npos) {
            out.push_back({p, q});
            p = q;
        } else {
            ++p;
        }
    }
    return out;
}

// CELL_NUM.finditer (`(?<=\| )-?\d+(?:\.\d+)?(?= \|)`).
std::vector<Span> cellNumbers(const std::string& s) {
    std::vector<Span> out;
    for (std::size_t p = 2; p < s.size();) {
        if (s.compare(p - 2, 2, "| ") == 0) {
            const std::size_t q = numberAt(s, p);
            if (q != std::string::npos && s.compare(q, 2, " |") == 0) {
                out.push_back({p, q});
                p = q;
                continue;
            }
        }
        ++p;
    }
    return out;
}

// `\[[^\]]*\]` anchored at p: the end, or npos.
std::size_t bracketAt(const std::string& s, std::size_t p) {
    if (p >= s.size() || s[p] != '[') return std::string::npos;
    const auto e = s.find(']', p + 1);
    return e == std::string::npos ? std::string::npos : e + 1;
}

const std::regex& driftOpen() {
    static const std::regex r(R"(^<!-- r6:table (\S+)(?: [^>]*)? -->$)");
    return r;
}
const std::regex& driftNum() {
    static const std::regex r(R"(<!-- r6:num (E-\d\d/\w+) -->)");
    return r;
}
bool isHeading(const std::string& ln) {
    static const std::regex r(R"(^#{1,6}\s)");
    return std::regex_search(ln, r);
}

// drift_fragments(): the test's own reading of the rendered folder.
void loadFragments(Ctx& c) {
    std::vector<fs::path> files;
    std::error_code ec;
    for (auto it = fs::directory_iterator(c.tables, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        if (it->path().extension() == ".md") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    static const std::regex num(R"(^- (E-\d\d/\w+): <!-- r6:num \1 -->(.*)$)");
    for (const auto& f : files) {
        Lines lines;
        for (const auto& ln : splitLines(lf(mgh::readBytes(f)))) lines.push_back(rstrip(ln));
        if (f.filename() == "numbers.md") {
            std::smatch m;
            for (const auto& ln : lines)
                if (std::regex_match(ln, m, num)) c.nums[m[1]] = m[2];
        } else {
            if (!lines.empty() && lines.back().empty()) lines.pop_back();
            c.frags[f.stem().string()] = lines;
        }
    }
}

// fixture_lines(): the fixture manuscript as LF lines (the real manuscript is only read).
Lines fixtureLines(const Ctx& c) {
    const Lines real = splitLines(lf(mgh::readBytes(c.manuscript)));
    const auto h = std::find(real.begin(), real.end(), "## 5. Results");
    if (h == real.end()) throw std::runtime_error("'## 5. Results' is not in the manuscript");
    const auto at = h + 1;
    Lines block = {"", "<!-- r6:results-section -->", kProse, ""};
    for (const auto& [tid, fr] : c.frags) {
        block.insert(block.end(), fr.begin(), fr.end());
        block.push_back("");
    }
    for (const auto& [nid, v] : c.nums)
        block.push_back("The value of " + nid.substr(nid.find('/') + 1) + " is <!-- r6:num " + nid + " -->" + v +
                        " in this planted row.");
    block.push_back("<!-- /r6:results-section -->");
    block.push_back("");
    Lines out(real.begin(), at);
    out.insert(out.end(), block.begin(), block.end());
    out.insert(out.end(), at, real.end());
    return out;
}

std::size_t indexOf(const Lines& lines, const std::string& v, std::size_t from = 0) {
    for (std::size_t i = from; i < lines.size(); ++i)
        if (lines[i] == v) return i;
    throw std::runtime_error("'" + v + "' is not in list");
}

struct Region {
    std::size_t s, e;
    std::string tid;
};
struct Regions {
    std::vector<Region> regs;
    std::pair<std::size_t, std::size_t> rs;
    std::vector<std::size_t> inl;
};

Regions regions(const Lines& lines) {
    Regions r;
    std::smatch m;
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (std::regex_match(lines[i], m, driftOpen()))
            r.regs.push_back({i, indexOf(lines, "<!-- /r6:table " + m[1].str() + " -->", i), m[1].str()});
    r.rs = {indexOf(lines, "<!-- r6:results-section -->"), indexOf(lines, "<!-- /r6:results-section -->")};
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (std::regex_search(lines[i], driftNum())) r.inl.push_back(i);
    return r;
}

std::optional<std::string> regionOf(const std::vector<Region>& regs, std::size_t i) {
    for (const auto& g : regs)
        if (g.s <= i && i <= g.e) return g.tid;
    return std::nullopt;
}

using Spot = std::tuple<std::size_t, std::size_t, std::size_t, std::string>;  // line, start, end, marker

std::vector<Spot> numeralSpots(const Lines& lines, const Regions& R) {
    std::vector<Spot> spots;
    for (const auto& g : R.regs)
        for (std::size_t i = g.s + 1; i < g.e; ++i)
            for (const auto& [a, b] : cellNumbers(lines[i])) spots.emplace_back(i, a, b, g.tid);
    for (std::size_t i : R.inl) {
        std::smatch m;
        std::regex_search(lines[i], m, driftNum());
        const std::size_t end = static_cast<std::size_t>(m.position(0) + m.length(0));
        const std::size_t t = numberAt(lines[i], end);
        if (t != std::string::npos) spots.emplace_back(i, end, t, m[1].str());
        const std::size_t b = bracketAt(lines[i], end);
        if (b != std::string::npos) {
            const std::string inner = lines[i].substr(end, b - end);
            for (const auto& [x0, x1] : numerals(inner)) spots.emplace_back(i, end + x0, end + x1, m[1].str());
        }
    }
    return spots;
}

std::vector<std::size_t> bars(const std::string& ln) {
    std::vector<std::size_t> out;
    for (std::size_t j = 0; j < ln.size(); ++j) {
        const char prev = j == 0 ? ln.back() : ln[j - 1];  // Python's lines[i][-1] for j == 0
        if (ln[j] == '|' && prev != '\\') out.push_back(j);
    }
    return out;
}

std::string strip(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n\f\v");
    return a == std::string::npos ? std::string() : s.substr(a, s.find_last_not_of(" \t\r\n\f\v") - a + 1);
}

std::vector<Spot> columnCells(const Lines& lines, const Regions& R, const std::string& heading) {
    std::vector<Spot> cells;
    for (const auto& g : R.regs) {
        std::size_t head = g.e;
        for (std::size_t i = g.s; i < g.e; ++i)
            if (lines[i].rfind("| ", 0) == 0) {
                head = i;
                break;
            }
        if (head == g.e) throw std::runtime_error("no table header in " + g.tid);
        std::string h = lines[head];
        const auto a0 = h.find_first_not_of('|');
        h = a0 == std::string::npos ? std::string() : h.substr(a0, h.find_last_not_of('|') - a0 + 1);
        std::vector<std::string> names(1);
        for (char ch : h) {
            if (ch == '|') names.emplace_back();
            else names.back() += ch;
        }
        for (auto& n : names) n = strip(n);
        const auto at = std::find(names.begin(), names.end(), heading);
        if (at == names.end()) continue;
        const std::size_t k = static_cast<std::size_t>(at - names.begin());
        for (std::size_t i = head + 2; i < g.e; ++i) {
            const auto bs = bars(lines[i]);
            if (k + 1 >= bs.size()) throw std::runtime_error("short table row " + std::to_string(i));
            const std::size_t a = bs[k] + 2, b = bs[k + 1] - 1;
            if (lines[i].substr(a, b - a) != "-") cells.emplace_back(i, a, b, g.tid);
        }
    }
    return cells;
}

struct Planted {
    Lines lines;
    std::size_t line;    // 1-based
    std::string marker;  // "" for None
};

std::string formatFixed(double v, int places) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

Planted plantEdit(const Ctx& c, const Lines& lines, const std::string& cls, hb::PyRandom& rng) {
    (void)c;
    const Regions R = regions(lines);
    Lines nw = lines;
    auto put = [&](std::size_t i, std::size_t a, std::size_t b, const std::string& text) {
        nw[i] = nw[i].substr(0, a) + text + nw[i].substr(b);
    };
    if (cls == "digit_change" || cls == "extra_digit" || cls == "sign_flip") {
        const auto spots = numeralSpots(lines, R);
        const auto& [i, a, b, mk] = rng.choice(spots);
        std::string tok = lines[i].substr(a, b - a);
        if (cls == "digit_change") {
            std::vector<std::size_t> ds;
            for (std::size_t k = 0; k < tok.size(); ++k)
                if (isDigit(tok[k])) ds.push_back(k);
            const std::size_t k = rng.choice(ds);
            const auto plus = rng.randint(1, 9);
            tok[k] = static_cast<char>('0' + ((tok[k] - '0') + plus) % 10);
        } else if (cls == "extra_digit") {
            tok += (tok.find('.') != std::string::npos ? "" : ".") + std::to_string(rng.randint(1, 9));
        } else {
            tok = tok.rfind("-", 0) == 0 ? tok.substr(1) : "-" + tok;
        }
        put(i, a, b, tok);
        return {nw, i + 1, mk};
    }
    if (cls == "interval_bound") {
        std::set<Spot> uniq;
        for (const auto& sp : numeralSpots(lines, R)) {
            const std::string before = lines[std::get<0>(sp)].substr(0, std::get<1>(sp));
            const auto open = before.rfind('[');
            if (open != std::string::npos && before.find(']', open) == std::string::npos) uniq.insert(sp);
        }
        for (const auto& g : R.regs)
            for (std::size_t i = g.s + 1; i < g.e; ++i) {
                const std::string& ln = lines[i];
                for (std::size_t p = 0; p < ln.size();) {
                    const std::size_t q = bracketAt(ln, p);
                    if (q == std::string::npos) {
                        ++p;
                        continue;
                    }
                    for (const auto& [x0, x1] : numerals(ln, p, q)) uniq.insert({i, x0, x1, g.tid});
                    p = q;
                }
            }
        const std::vector<Spot> spots(uniq.begin(), uniq.end());
        const auto& [i, a, b, mk] = rng.choice(spots);
        const std::string tok = lines[i].substr(a, b - a);
        const std::vector<int> signs = {-1, 1};
        const int sign = rng.choice(signs);
        const auto step = rng.randint(1, 50);
        const int places = static_cast<int>(tok.size() - tok.find('.') - 1);
        put(i, a, b, formatFixed(std::stod(tok) + sign * static_cast<double>(step) / 100, places));
        return {nw, i + 1, mk};
    }
    if (cls == "outcome_word") {
        const auto cells = columnCells(lines, R, "Outcome");
        const auto& [i, a, b, mk] = rng.choice(cells);
        const std::string word = lines[i].substr(a, b - a);
        std::vector<std::string> words;
        for (const char* w : {"support", "null", "contrary", "not_run", "not_estimable"})
            if (word != w) words.push_back(w);
        put(i, a, b, rng.choice(words));
        return {nw, i + 1, mk};
    }
    if (cls == "row_swap") {
        std::vector<std::pair<std::size_t, std::string>> pairs;
        for (const auto& g : R.regs)
            for (std::size_t i = g.s + 1; i + 1 < g.e; ++i)
                if (lines[i].rfind("| E", 0) == 0 && lines[i + 1].rfind("| E", 0) == 0 && lines[i] != lines[i + 1])
                    pairs.emplace_back(i, g.tid);
        const auto& [i, mk] = rng.choice(pairs);
        std::swap(nw[i], nw[i + 1]);
        return {nw, i + 1, mk};
    }
    if (cls == "n_change") {
        auto spots = columnCells(lines, R, "n");
        for (const auto& sp : numeralSpots(lines, R)) {
            const std::string& mk = std::get<3>(sp);
            if (mk.size() >= 2 && mk.compare(mk.size() - 2, 2, "/n") == 0) spots.push_back(sp);
        }
        const auto& [i, a, b, mk] = rng.choice(spots);
        const std::vector<int> signs = {-1, 1};
        const int sign = rng.choice(signs);
        const auto step = rng.randint(1, 9);
        put(i, a, b, std::to_string(std::stoll(lines[i].substr(a, b - a)) + sign * step));
        return {nw, i + 1, mk};
    }
    if (cls == "unmarked_number") {
        std::vector<std::size_t> spots;
        for (std::size_t i = R.rs.first + 1; i < R.rs.second + 1; ++i)
            if (!regionOf(R.regs, i)) spots.push_back(i);
        const std::size_t i = rng.choice(spots);
        nw.insert(nw.begin() + static_cast<std::ptrdiff_t>(i),
                  "We also counted " + std::to_string(rng.randint(2, 99)) + " cases by hand.");
        return {nw, i + 1, ""};
    }
    throw std::runtime_error("unknown edit class " + cls);
}

Lines plantBenign(const Ctx& c, const Lines& lines, const std::string& cls, hb::PyRandom& rng) {
    const Regions R = regions(lines);
    std::vector<std::size_t> outside;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        bool after = false;
        for (const auto& g : R.regs) after = after || i == g.e + 1;
        if ((!regionOf(R.regs, i) && !regionOf(R.regs, i - 1)) || after) outside.push_back(i);
    }
    Lines nw = lines;
    auto insertAt = [&](std::size_t at, const Lines& add) {
        nw.insert(nw.begin() + static_cast<std::ptrdiff_t>(at), add.begin(), add.end());
    };
    if (cls == "whitespace") {
        if (rng.random() < 0.5) {
            const std::size_t i = static_cast<std::size_t>(rng.randrange(lines.size()));
            nw[i] += std::string(static_cast<std::size_t>(rng.randint(1, 4)), ' ');
        } else {
            insertAt(rng.choice(outside), {""});
        }
    } else if (cls == "reflow") {
        std::vector<std::pair<std::size_t, std::size_t>> cands;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const std::string& ln = lines[i];
            if (regionOf(R.regs, i) || ln.find("<!--") != std::string::npos || isHeading(ln) || ln.rfind("|", 0) == 0) continue;
            for (std::size_t k = 1; k + 1 < ln.size(); ++k)
                if (ln[k] == ' ' && ((ln[k + 1] >= 'A' && ln[k + 1] <= 'Z') || (ln[k + 1] >= 'a' && ln[k + 1] <= 'z')))
                    cands.emplace_back(i, k);
        }
        const auto& [i, k] = rng.choice(cands);
        const Lines two = {lines[i].substr(0, k), lines[i].substr(k + 1)};
        nw.erase(nw.begin() + static_cast<std::ptrdiff_t>(i));
        insertAt(i, two);
    } else if (cls == "prose_outside_markers") {
        insertAt(rng.choice(outside), {"A sentence added during editing, with no numerals in it."});
    } else if (cls == "identical_repaste") {
        const std::size_t at = rng.choice(outside);
        std::vector<std::string> ids;
        for (const auto& kv : c.frags) ids.push_back(kv.first);
        Lines add = {""};
        const auto& fr = c.frags.at(rng.choice(ids));
        add.insert(add.end(), fr.begin(), fr.end());
        add.push_back("");
        insertAt(at, add);
    }
    return nw;
}

hb::EvidenceRun cli(const Ctx& c, const std::vector<std::string>& args) {
    std::vector<std::string> all = {"tables", "drift", "--root", c.bins.source.string()};
    all.insert(all.end(), args.begin(), args.end());
    return hb::runEvidence(c.bins, all, {}, {}, 120.0);
}

// The drift report of one manuscript (the old in-process drift_check), through the CLI.
hb::EvidenceRun check(Ctx& c, const Lines& lines) {
    const fs::path ms = c.tmp / "check" / ("m" + std::to_string(c.serial++) + ".md");
    mgh::writeBytes(ms, joinLines(lines));
    auto r = cli(c, {"--manuscript", ms.string(), "--tables", c.tables.string()});
    {
        std::lock_guard<std::mutex> lock(c.cpuMutex);
        if (r.r.cpuSeconds < 0) c.childCpuUnknown = true;
        else c.childCpu += r.r.cpuSeconds;
    }
    std::error_code ec;
    fs::remove(ms, ec);
    if (r.code() != 0 || !r.hasDoc) throw std::runtime_error("drift check failed: " + r.brief());
    return r;
}

// check() of many manuscripts, at most four subprocesses at once.
std::vector<hb::EvidenceRun> checkMany(Ctx& c, const std::vector<Lines>& all) {
    std::vector<hb::EvidenceRun> out(all.size());
    std::vector<std::string> errors(all.size());
    std::atomic<std::size_t> next{0};
    auto work = [&]() {
        for (std::size_t k = next++; k < all.size(); k = next++) {
            try {
                out[k] = check(c, all[k]);
            } catch (const std::exception& e) {
                errors[k] = e.what();
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < 4; ++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    for (const auto& e : errors)
        if (!e.empty()) throw std::runtime_error(e);
    return out;
}

const JsonValue* items(const hb::EvidenceRun& r) { return r.doc.find("items"); }

JsonValue counts(std::initializer_list<std::pair<const char*, int>> kv) {
    JsonValue o = hb::jobject();
    for (const auto& [k, v] : kv) o.members[k] = hb::jnumber(std::to_string(v));
    return o;
}

JsonValue study(Ctx& c) {
    const Lines base = fixtureLines(c);
    JsonValue report = hb::jobject(), edits = hb::jobject(), benign = hb::jobject();
    report.members["positions"] = hb::jnumber(std::to_string(kPositions));
    int k = 0;
    for (const char* cls : kEdits) {
        hb::PyRandom rng(static_cast<std::uint64_t>(20261203 + k++));
        std::vector<Planted> planted;
        std::vector<Lines> texts;
        for (int n = 0; n < kPositions; ++n) {
            planted.push_back(plantEdit(c, base, cls, rng));
            texts.push_back(planted.back().lines);
        }
        const auto reps = checkMany(c, texts);
        int det = 0, mis = 0;
        for (std::size_t n = 0; n < reps.size(); ++n) {
            bool hit = false;
            if (const auto* it = items(reps[n]))
                for (const auto& x : it->items)
                    hit = hit || (hb::text(x.find("line")) == std::to_string(planted[n].line) &&
                                  hb::text(x.find("marker")) == planted[n].marker);
            const bool drift = reps[n].str("outcome") == "drift";
            det += drift && hit;
            mis += drift && !hit;
        }
        edits.members[cls] = counts({{"planted", kPositions}, {"detected", det}, {"misplaced", mis}});
    }
    k = 0;
    for (const char* cls : kBenign) {
        hb::PyRandom rng(static_cast<std::uint64_t>(20261203 + 8 + k++));
        std::vector<Lines> texts;
        for (int n = 0; n < kPositions; ++n) texts.push_back(plantBenign(c, base, cls, rng));
        int alarms = 0;
        for (const auto& r : checkMany(c, texts)) alarms += r.str("outcome") != "clean";
        benign.members[cls] = counts({{"planted", kPositions}, {"alarms", alarms}});
    }
    report.members["edits"] = edits;
    report.members["benign"] = benign;
    return report;
}

// ---- clean (7 sites) -------------------------------------------------------------------------------------------
void caseClean(Ctx& c) {
    mgh::Report& rep = *c.rep;
    const std::string before = mgh::readBytes(c.manuscript);
    const fs::path ms = c.tmp / "manuscript.md";
    const Lines fx = fixtureLines(c);
    mgh::writeBytes(ms, joinLines(fx));
    const std::string copy = mgh::readBytes(ms);
    auto r = cli(c, {"--manuscript", ms.string(), "--tables", c.tables.string()});
    rep.check(r.code() == 0 && r.str("outcome") == "clean", "DRF-001",
              "clean: exit " + std::to_string(r.code()) + " " + (items(r) ? mgh::canonical(*items(r)) : "") + " " +
                  hb::tail(r.r.err, 300));
    const JsonValue* cov = r.doc.find("coverage");
    const double ratio = hb::claims::num(cov ? cov->find("ratio") : nullptr);
    const double total = hb::claims::num(cov ? cov->find("total") : nullptr);
    rep.check(ratio == 1.0 && total > 0, "DRF-002", "coverage " + (cov ? mgh::canonical(*cov) : std::string("None")));
    rep.check(hb::claims::same(r.doc.find("regions"), "{\"numbers\": 19, \"tables\": 2}"), "DRF-003",
              "regions " + (r.doc.find("regions") ? mgh::canonical(*r.doc.find("regions")) : std::string("None")));
    rep.check(hb::claims::same(r.doc.find("warnings"), "[]"), "DRF-004", "warnings");
    const fs::path crlf = c.tmp / "manuscript-crlf.md";
    std::string bytes;
    for (std::size_t i = 0; i < fx.size(); ++i) bytes += (i ? "\r\n" : "") + fx[i] + "  ";
    mgh::writeBytes(crlf, bytes);
    r = cli(c, {"--manuscript", crlf.string(), "--tables", c.tables.string()});
    rep.check(r.code() == 0 && r.str("outcome") == "clean", "DRF-005",
              "CRLF: " + (items(r) ? mgh::canonical(*items(r)) : std::string("None")));
    rep.check(mgh::readBytes(ms) == copy, "DRF-006", "the fixture manuscript changed");
    rep.check(mgh::readBytes(c.manuscript) == before, "DRF-007", "the real manuscript changed");
}

// ---- planted (5 sites plus the generator self-checks) ----------------------------------------------------------
void casePlanted(Ctx& c) {
    mgh::Report& rep = *c.rep;
    // the test-only generator first: the study's positions are CPython's draws
    const bool gen = hb::pyrandomSelfCheck(rep, "DRF-SC") && hb::pyrandomFloatSelfCheck(rep, "DRF-013");
    if (!gen) return;
    // DRF-012 counts CPU time, not wall time, so a loaded machine does not fail it: this process's own CPU
    // (mg::platform::processCpuTimes) plus the CPU of every mg_evidence child the study started. When either is
    // unknown it falls back to wall time and says so.
    auto ownCpu = [] {
        const auto t = mg::platform::processCpuTimes();
        return std::make_pair(t.userSeconds + t.kernelSeconds, t.source.find("failed") == std::string::npos);
    };
    const auto cpu0 = ownCpu();
    {
        std::lock_guard<std::mutex> lock(c.cpuMutex);
        c.childCpu = 0.0;
        c.childCpuUnknown = false;
    }
    const auto t0 = std::chrono::steady_clock::now();
    const JsonValue r = study(c);
    const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    const auto cpu1 = ownCpu();
    bool cpuKnown = cpu0.second && cpu1.second;
    double spent = cpu1.first - cpu0.first;
    {
        std::lock_guard<std::mutex> lock(c.cpuMutex);
        cpuKnown = cpuKnown && !c.childCpuUnknown;
        spent += c.childCpu;
    }
    if (!cpuKnown) spent = wall;
    for (const auto& [cls, x] : r.find("edits")->members)
        rep.check(hb::text(x.find("detected")) == std::to_string(kPositions) && hb::text(x.find("misplaced")) == "0",
                  "DRF-008", cls + ": " + mgh::canonical(x));
    for (const auto& [cls, x] : r.find("benign")->members)
        rep.check(hb::text(x.find("alarms")) == "0", "DRF-009", "benign " + cls + ": " + mgh::canonical(x));
    const std::string text = hb::pyDumps(r) + "\n";
    rep.check(hb::pyDumps(study(c)) + "\n" == text, "DRF-010", "the study is not deterministic");
    std::error_code ec;
    rep.check(fs::is_regular_file(c.golden, ec) && lf(hb::readText(c.golden)) == text, "DRF-011",
              "report differs from report-golden.json:\n" + text);
    char buf[96];
    std::snprintf(buf, sizeof buf, "%.1f s of %s (limit %g s; wall %.1f s)", spent,
                  cpuKnown ? "CPU" : "wall time, CPU time unknown", c.drf012Limit, wall);
    rep.check(spent < c.drf012Limit, "DRF-012", std::string("study took ") + buf);
}

// ---- unmarked (12 sites) ---------------------------------------------------------------------------------------
void caseUnmarked(Ctx& c) {
    mgh::Report& rep = *c.rep;
    Lines lines = fixtureLines(c);
    const auto rs = regions(lines).rs;
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(rs.first + 2), "Hand-typed: 12 of 40 briefs, and -0.5 overall.");
    auto r = check(c, lines);
    std::vector<std::pair<std::string, std::string>> um;
    std::string shown;
    if (const auto* it = items(r))
        for (const auto& x : it->items)
            if (hb::text(x.find("kind")) == "unmarked") {
                um.emplace_back(hb::text(x.find("line")), hb::text(x.find("manuscript")));
                shown += mgh::canonical(x) + " ";
            }
    const std::string ln = std::to_string(rs.first + 3);
    rep.check(um == std::vector<std::pair<std::string, std::string>>{{ln, "12"}, {ln, "40"}, {ln, "-0.5"}}, "DRF-014",
              "unmarked " + shown);
    const JsonValue* cov = r.doc.find("coverage");
    const double marked = hb::claims::num(cov ? cov->find("marked") : nullptr);
    const double total = hb::claims::num(cov ? cov->find("total") : nullptr);
    const double ratio = hb::claims::num(cov ? cov->find("ratio") : nullptr);
    // round(marked / total, 4), Python's correctly rounded decimal rounding, via the 17-digit spelling
    char buf[40];
    std::snprintf(buf, sizeof buf, "%.17g", marked / total);
    const double rounded = std::stod(hb::dec::fixed(buf, 4));
    rep.check(total == marked + 3 && ratio == rounded && rounded < 1, "DRF-015",
              "coverage " + (cov ? mgh::canonical(*cov) : std::string("None")));
    // numerals outside the results section and in comments are ignored
    Lines outside = fixtureLines(c);
    outside.insert(outside.begin() + 2, "In 2015 see section 4 [12]. <!-- 99 -->");
    rep.check(check(c, outside).str("outcome") == "clean", "DRF-016", "numerals outside a results section were flagged");
    // the real manuscript: no marker, clean, coverage 0, a warning
    const std::string before = mgh::readBytes(c.manuscript);
    r = cli(c, {"--manuscript", c.manuscript.string(), "--tables", c.tables.string()});
    rep.check(r.code() == 0 && r.str("outcome") == "clean" &&
                  hb::claims::same(r.doc.find("coverage"), "{\"marked\": 0, \"ratio\": 0, \"total\": 0}") &&
                  hb::claims::same(r.doc.find("warnings"), "[\"no r6 marker in the manuscript\"]"),
              "DRF-017", "real manuscript: " + r.brief());
    rep.check(mgh::readBytes(c.manuscript) == before, "DRF-018", "the real manuscript changed");
    // unclosed region, unknown ids, missing files, bad arguments
    const Lines base = fixtureLines(c);
    const Region g = regions(base).regs.at(0);
    Lines cut = base;
    cut.erase(cut.begin() + static_cast<std::ptrdiff_t>(g.e));
    r = check(c, cut);
    bool unclosed = false;
    if (const auto* it = items(r))
        for (const auto& x : it->items)
            unclosed = unclosed || (hb::text(x.find("kind")) == "unclosed" && hb::text(x.find("line")) == std::to_string(g.s + 1) &&
                                    hb::text(x.find("marker")) == g.tid);
    rep.check(unclosed, "DRF-019", "unclosed " + (items(r) ? mgh::canonical(*items(r)) : std::string("None")));
    for (const char* bad : {"<!-- r6:table no-such-table -->", "Value <!-- r6:num E-99/estimate -->1.0 here."}) {
        const fs::path ms = c.tmp / "bad.md";
        Lines withBad = base;
        withBad.push_back(bad);
        mgh::writeBytes(ms, joinLines(withBad));
        const auto x = cli(c, {"--manuscript", ms.string(), "--tables", c.tables.string()});
        rep.check(x.code() == 3, "DRF-020", std::string("unknown id ") + bad + ": exit " + std::to_string(x.code()));
    }
    rep.check(cli(c, {"--manuscript", (c.tmp / "none.md").string(), "--tables", c.tables.string()}).code() == 3, "DRF-021",
              "missing manuscript");
    rep.check(cli(c, {"--manuscript", c.manuscript.string(), "--tables", (c.tmp / "none").string()}).code() == 3, "DRF-022",
              "missing tables folder");
    rep.check(cli(c, {"--no-such-option"}).code() == 2, "DRF-023", "bad arguments");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_drift, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::map<std::string, std::function<void(Ctx&)>> cases = {
        {"clean", caseClean}, {"planted", casePlanted}, {"unmarked", caseUnmarked}};
    if (!cases.count(mode)) {
        std::printf("usage: r6_drift clean|planted|unmarked --mg-evidence EXE --source DIR\n");
        return 2;
    }
    mgh::Report rep("r6_drift_" + mode);
    Ctx c;
    c.rep = &rep;
    c.bins = hb::parseBins(argc, argv);
    if (const auto limit = hb::option(argc, argv, "--drf012-limit")) c.drf012Limit = std::atof(limit->c_str());
    mgtest::ScopedTempDir dir("r6-drift-");
    c.tmp = dir.path();
    if (!c.bins.error.empty() || !dir.ok()) {
        rep.check(false, "DRF-000", "usage or scratch folder: " + c.bins.error);  // the old Checks collector
        return rep.finish();
    }
    c.manuscript = c.bins.source / "docs/lab/paper/manuscript.md";
    c.tables = c.bins.source / "tests/r6/paper/drift/fixtures/tables";
    c.golden = c.bins.source / "tests/r6/paper/drift/report-golden.json";
    try {
        std::error_code ec;
        fs::create_directories(c.tmp / "check", ec);
        loadFragments(c);
        // the preconditions the old helpers raised on (a crash there): the rendered folder, the heading, the section
        rep.check(c.frags.size() == 2 && c.nums.size() == 19, "DRF-025",
                  "fixtures/tables: " + std::to_string(c.frags.size()) + " fragments, " + std::to_string(c.nums.size()) + " numbers");
        const std::string ms = lf(hb::readText(c.manuscript));
        rep.check(ms.find("\n## 5. Results\n") != std::string::npos, "DRF-026", "'## 5. Results' is not in the manuscript");
        bool section = false;
        try {
            const Regions r = regions(fixtureLines(c));
            section = r.rs.first < r.rs.second && r.regs.size() == 2;
        } catch (const std::exception&) {
        }
        rep.check(section, "DRF-027", "the fixture manuscript has no results section with two closed table regions");
        cases.at(mode)(c);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        crash(c, e.what());
    }
    return rep.finish();
}
