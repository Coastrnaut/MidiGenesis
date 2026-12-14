// MG-3574: corpus manifest from the delivered folders, and the corpus run with the raw first pass.
#include "midigenesis/mgl/chart_corpus.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <sstream>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"

namespace mg::chart {

namespace fs = std::filesystem;

namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// "<title> - version N.mid" -> "source - version N.txt"; anything else -> "source.txt"
std::string sourceNameFor(const std::string& midiName) {
    const std::string stem = midiName.substr(0, midiName.size() - 4);
    const auto at = stem.rfind(" - version ");
    if (at != std::string::npos) {
        const std::string n = stem.substr(at + 11);
        bool digits = !n.empty();
        for (char c : n) digits = digits && isDigit(c);
        if (digits) return "source - version " + n + ".txt";
    }
    return "source.txt";
}

// The YYYY-MM-DD the funk builder wrote right after its credit text.
std::string creditDate(const std::string& bytes, const std::string& credit) {
    if (credit.empty()) return {};
    const auto at = bytes.find(credit);
    if (at == std::string::npos || at + credit.size() + 10 > bytes.size()) return {};
    const std::string d = bytes.substr(at + credit.size(), 10);
    for (std::size_t i = 0; i < 10; ++i)
        if ((i == 4 || i == 7) ? d[i] != '-' : !isDigit(d[i])) return {};
    return d;
}

std::vector<std::string> splitTabs(const std::string& s) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == '\t') out.emplace_back();
        else out.back() += c;
    }
    return out;
}

void count(CorpusTotals& t, const CorpusRow& r) {
    ++t.songs;
    if (r.parity.match) ++t.matched;
    else if (r.parity.cause == "canonical_differs") ++t.mismatched;
    else ++t.failed;
    if (r.rawFirstPass == "yes") ++t.rawFirstPassYes;
    if (r.buildDateFrom == "status") ++t.dateFromStatus;
    else if (r.buildDateFrom == "delivered") ++t.dateFromDelivered;
    else ++t.dateFromNone;
}

}  // namespace

Result<CorpusScan> scanCorpus(const std::string& dialect, const std::string& deliveredDir, const std::string& repliesDir) {
    using R = Result<CorpusScan>;
    const auto d = dialectFromName(dialect);
    if (!d) return R::fail("chart.corpus.dialect", "the dialect is industrial or funk, not '" + dialect + "'");
    const fs::path delivered = pathFromUtf8(deliveredDir), replies = pathFromUtf8(repliesDir);
    std::error_code ec;
    if (!fs::is_directory(delivered, ec)) return R::fail("chart.corpus.folder", "no delivered songs folder: " + deliveredDir);
    if (!fs::is_directory(replies, ec)) return R::fail("chart.corpus.folder", "no replies folder: " + repliesDir);
    std::map<std::pair<int, std::string>, CorpusManifestRow> rows;  // ordered by (number, folder name)
    std::map<std::string, std::string> skipped;
    fs::directory_iterator it(delivered, ec), end;
    if (ec) return R::fail("chart.corpus.folder", "cannot list " + deliveredDir + ": " + ec.message());
    for (; it != end; it.increment(ec)) {
        if (ec) return R::fail("chart.corpus.folder", "cannot list " + deliveredDir + ": " + ec.message());
        std::error_code e2;
        if (!it->is_directory(e2)) continue;
        const std::string name = pathToUtf8(it->path().filename());
        if (name.size() < 5 || !isDigit(name[0]) || !isDigit(name[1]) || !isDigit(name[2]) || name[3] != ' ') continue;
        const std::string nnn = name.substr(0, 3);
        std::vector<std::string> mids;
        for (fs::directory_iterator f(it->path(), e2); !e2 && f != end; f.increment(e2)) {
            const std::string fn = pathToUtf8(f->path().filename());
            std::error_code e3;
            if (f->is_regular_file(e3) && endsWith(lower(fn), ".mid")) mids.push_back(fn);
        }
        if (e2) {
            skipped[name] = "cannot list the folder: " + e2.message();
            continue;
        }
        if (mids.size() != 1) {
            skipped[name] = mids.empty() ? "no MIDI file" : std::to_string(mids.size()) + " MIDI files";
            continue;
        }
        CorpusManifestRow r;
        r.row.id = dialect + "-" + nnn;
        r.row.dialect = dialect;
        r.row.deliveredMidi = pathToUtf8(it->path() / pathFromUtf8(mids[0]));
        r.row.effectiveSource = pathToUtf8(it->path() / pathFromUtf8(sourceNameFor(mids[0])));
        fs::path raw = replies / pathFromUtf8(nnn) / "reply.txt";
        if (!isFile(raw) && nnn[0] == '0') raw = replies / pathFromUtf8(nnn.substr(1)) / "reply.txt";
        if (isFile(raw)) {
            r.rawFrom = "replies";
        } else if (isFile(it->path() / "reply-original.txt")) {
            raw = it->path() / "reply-original.txt";
            r.rawFrom = "reply-original";
        } else {
            raw = pathFromUtf8(r.row.effectiveSource);
            r.rawFrom = "source";
        }
        r.row.rawReply = pathToUtf8(raw);
        rows[{std::stoi(nnn), name}] = std::move(r);
    }
    CorpusScan scan;
    for (auto& [k, r] : rows) scan.rows.push_back(std::move(r));
    for (auto& [f, why] : skipped) scan.skipped.push_back({f, why});
    return scan;
}

Status fillBuildDates(CorpusScan& scan, const std::string& statusFile) {
    std::map<std::string, std::string> statusDate;  // song number -> YYYY-MM-DD
    if (!statusFile.empty()) {
        auto text = readText(statusFile, 64u * 1024u * 1024u);
        if (!text.ok()) return Status::fail("chart.corpus.status", "cannot read the status file: " + text.error().message);
        std::istringstream in(text.value());
        std::string ln;
        long numCol = -1, timeCol = -1;
        bool header = true;
        while (std::getline(in, ln)) {
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            if (ln.empty()) continue;
            const auto f = splitTabs(ln);
            if (header) {
                for (std::size_t i = 0; i < f.size(); ++i) {
                    if (f[i] == "number") numCol = static_cast<long>(i);
                    if (f[i] == "time") timeCol = static_cast<long>(i);
                }
                if (numCol < 0 || timeCol < 0) return Status::fail("chart.corpus.status", "the status file has no number and time columns");
                header = false;
                continue;
            }
            if (static_cast<std::size_t>(std::max(numCol, timeCol)) >= f.size()) continue;
            const std::string& t = f[static_cast<std::size_t>(timeCol)];
            if (t.size() >= 10) {
                const std::string d = t.substr(0, 10);
                bool ok = true;
                for (std::size_t i = 0; i < 10; ++i) ok = ok && ((i == 4 || i == 7) ? d[i] == '-' : isDigit(d[i]));
                if (ok) statusDate[f[static_cast<std::size_t>(numCol)]] = d;
            }
        }
    }
    for (auto& r : scan.rows) {
        r.buildDateFrom = "none";
        r.row.buildDate.clear();
        const auto d = dialectFromName(r.row.dialect);
        if (!d || *d != Dialect::Funk) continue;
        const std::string nnn = r.row.id.size() >= 3 ? r.row.id.substr(r.row.id.size() - 3) : std::string();
        if (auto it = statusDate.find(nnn); it != statusDate.end()) {
            r.row.buildDate = it->second;
            r.buildDateFrom = "status";
            continue;
        }
        auto bytes = readText(r.row.deliveredMidi);
        if (bytes.ok()) r.row.buildDate = creditDate(bytes.value(), dialectInfo(*d).credit);
        if (!r.row.buildDate.empty()) r.buildDateFrom = "delivered";
    }
    return okStatus();
}

std::string manifestText(const CorpusScan& scan) {
    std::string s = std::string(kCorpusManifestHeader) + "\n";
    for (const auto& r : scan.rows)
        s += r.row.id + "\t" + r.row.dialect + "\t" + r.row.rawReply + "\t" + r.row.effectiveSource + "\t" + r.row.deliveredMidi + "\t" +
             r.rawFrom + "\t" + r.row.buildDate + "\t" + (r.buildDateFrom.empty() ? std::string("none") : r.buildDateFrom) + "\n";
    return s;
}

Result<std::vector<CorpusManifestRow>> readCorpusManifest(const std::string& path) {
    using R = Result<std::vector<CorpusManifestRow>>;
    auto rows = readManifest(path);
    if (!rows.ok()) return R::fail(rows.error().code, path + ": " + rows.error().message);
    // raw_from and build_date_from are extra columns the parity reader skips; take them by line number.
    std::map<int, std::string> rawFrom, dateFrom;
    auto text = readText(path, 64u * 1024u * 1024u);
    if (text.ok()) {
        std::istringstream in(text.value());
        std::string ln;
        int lineNo = 0;
        long col = -1, dcol = -1;
        while (std::getline(in, ln)) {
            ++lineNo;
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            if (lineNo == 1 && ln.compare(0, 3, "\xEF\xBB\xBF") == 0) ln.erase(0, 3);
            if (ln.empty() || ln[0] == '#') continue;
            const auto f = splitTabs(ln);
            if (col < 0) {
                col = -2;
                for (std::size_t i = 0; i < f.size(); ++i)
                    if (f[i] == "raw_from") col = static_cast<long>(i);
                    else if (f[i] == "build_date_from") dcol = static_cast<long>(i);
                continue;
            }
            if (col >= 0 && static_cast<std::size_t>(col) < f.size()) rawFrom[lineNo] = f[static_cast<std::size_t>(col)];
            if (dcol >= 0 && static_cast<std::size_t>(dcol) < f.size()) dateFrom[lineNo] = f[static_cast<std::size_t>(dcol)];
        }
    }
    std::vector<CorpusManifestRow> out;
    for (auto& m : rows.value()) {
        CorpusManifestRow r;
        auto it = rawFrom.find(m.line);
        r.rawFrom = it == rawFrom.end() ? std::string() : it->second;
        auto dt = dateFrom.find(m.line);
        r.buildDateFrom = dt == dateFrom.end() ? std::string("none") : dt->second;
        r.row = std::move(m);
        out.push_back(std::move(r));
    }
    return out;
}

CorpusRow corpusSong(const CorpusManifestRow& m) {
    CorpusRow r;
    r.parity = paritySong(m.row);
    r.rawFrom = m.rawFrom;
    r.buildDateFrom = m.buildDateFrom.empty() ? std::string("none") : m.buildDateFrom;
    auto raw = readText(m.row.rawReply);
    if (!raw.ok()) {
        r.rawFirstPassCause = "missing_file:raw_reply";
        return r;
    }
    auto src = readText(m.row.effectiveSource);
    if (src.ok() && src.value() == raw.value()) {  // the reply was used as it came: same build, same verdict
        r.rawFirstPass = r.parity.match ? "yes" : r.parity.cause.rfind("build_stopped:", 0) == 0 ? "stopped" : "no";
        r.rawFirstPassCause = r.parity.match ? "" : r.parity.cause;
        return r;
    }
    ExpandOptions opt;
    if (!m.row.buildDate.empty()) opt.buildDate = m.row.buildDate;
    auto built = compileChart(raw.value(), *dialectFromName(m.row.dialect), opt);
    if (!built.ok()) {
        r.rawFirstPass = "stopped";
        r.rawFirstPassCause = "build_stopped:" + built.error().code;
        return r;
    }
    const auto smf = std::move(built).take().smf;
    if (smf.empty()) {
        r.rawFirstPass = "no";
        r.rawFirstPassCause = "rebuilt_empty";
        return r;
    }
    auto del = readText(m.row.deliveredMidi);
    if (!del.ok()) {
        r.rawFirstPass = "no";
        r.rawFirstPassCause = "missing_file:delivered_midi";
        return r;
    }
    const auto a = midi::canon::decodeCanonical(smf);
    const auto b = midi::canon::decodeCanonical(std::vector<std::uint8_t>(del.value().begin(), del.value().end()));
    const bool same = a.ok && b.ok && midi::canon::compareCanonical(a, b).empty() && a.sha256() == b.sha256();
    r.rawFirstPass = same ? "yes" : "no";
    r.rawFirstPassCause = same ? "" : (b.ok ? "canonical_differs" : "delivered_unreadable");
    return r;
}

CorpusRun runCorpus(const std::vector<CorpusManifestRow>& rows) {
    CorpusRun run;
    for (const auto& m : rows) {
        run.rows.push_back(corpusSong(m));
        const auto& r = run.rows.back();
        count(run.all, r);
        count(m.row.dialect == "funk" ? run.funk : run.industrial, r);
    }
    return run;
}

bool corpusAllMatched(const CorpusRun& run) { return run.all.songs > 0 && run.all.matched == run.all.songs; }

std::string corpusTableText(const CorpusRun& run) {
    ParityRun pr;
    for (const auto& r : run.rows) pr.rows.push_back(r.parity);
    std::istringstream in(tableText(pr));
    std::string ln, out;
    std::size_t i = 0;
    bool header = true;
    while (std::getline(in, ln)) {
        if (header) {
            out += ln + "\traw_from\traw_first_pass\traw_first_pass_cause\tbuild_date_from\n";
            header = false;
            continue;
        }
        const auto& r = run.rows[i++];
        out += ln + "\t" + r.rawFrom + "\t" + r.rawFirstPass + "\t" + r.rawFirstPassCause + "\t" + r.buildDateFrom + "\n";
    }
    return out;
}

}  // namespace mg::chart
