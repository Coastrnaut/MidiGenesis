// MG-3572: MG Chart parity rows from a manifest. Never reads the delivered file before the rebuild is finished, and
// never passes it to the build.
#include "midigenesis/mgl/chart_parity.h"

#include <map>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"

namespace mg::chart {

namespace {

std::vector<std::string> splitTabs(const std::string& s) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == '\t') out.emplace_back();
        else out.back() += c;
    }
    return out;
}

std::string cell(std::string s) {
    std::string out;
    for (char c : s) {
        if (c == '\t') out += "\\t";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

std::string resolve(const std::filesystem::path& base, const std::string& p) {
    const auto path = pathFromUtf8(p);
    return pathToUtf8(path.is_absolute() ? path : base / path);
}

}  // namespace

Result<std::vector<ManifestRow>> readManifest(const std::string& path) {
    using R = Result<std::vector<ManifestRow>>;
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text.ok()) return R::fail("chart.parity.manifest_io", "cannot read the manifest: " + text.error().message);
    const auto base = pathFromUtf8(path).parent_path();
    std::istringstream in(text.value());
    std::string ln;
    int lineNo = 0;
    std::map<std::string, std::size_t> col;
    std::size_t width = 0;
    std::vector<ManifestRow> rows;
    while (std::getline(in, ln)) {
        ++lineNo;
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (lineNo == 1 && ln.size() >= 3 && ln.compare(0, 3, "\xEF\xBB\xBF") == 0) ln.erase(0, 3);
        if (ln.empty() || ln[0] == '#') continue;
        const auto f = splitTabs(ln);
        if (col.empty()) {
            for (std::size_t i = 0; i < f.size(); ++i) col[f[i]] = i;
            for (const char* need : {"id", "dialect", "raw_reply", "effective_source", "delivered_midi"})
                if (!col.count(need)) return R::fail("chart.parity.manifest", "line " + std::to_string(lineNo) + ": the header has no column " + need);
            width = f.size();
            continue;
        }
        if (f.size() != width)
            return R::fail("chart.parity.manifest", "line " + std::to_string(lineNo) + ": " + std::to_string(f.size()) + " columns, the header has " + std::to_string(width));
        ManifestRow r;
        r.line = lineNo;
        r.id = f[col["id"]];
        r.dialect = f[col["dialect"]];
        if (!dialectFromName(r.dialect))
            return R::fail("chart.parity.manifest", "line " + std::to_string(lineNo) + ": dialect must be industrial or funk, not '" + r.dialect + "'");
        r.rawReply = resolve(base, f[col["raw_reply"]]);
        r.effectiveSource = resolve(base, f[col["effective_source"]]);
        r.deliveredMidi = resolve(base, f[col["delivered_midi"]]);
        if (col.count("build_date")) r.buildDate = f[col["build_date"]];
        rows.push_back(std::move(r));
    }
    if (col.empty()) return R::fail("chart.parity.manifest", "the manifest has no header line");
    return rows;
}

ParityRow paritySong(const ManifestRow& m) {
    ParityRow r;
    r.id = m.id;
    r.dialect = m.dialect;
    auto raw = readText(m.rawReply);
    if (raw.ok()) r.rawReplySha256 = sha256Hex(raw.value());
    auto src = readText(m.effectiveSource);
    if (src.ok()) r.effectiveSourceSha256 = sha256Hex(src.value());
    // 1. Rebuild from the effective source alone.
    std::vector<std::uint8_t> rebuilt;
    if (!raw.ok()) r.cause = "missing_file:raw_reply";
    if (!src.ok()) {
        r.cause = "missing_file:effective_source";
    } else {
        ExpandOptions opt;
        opt.legacyKeylessSmf = true;  // parity replays the historical Python writer
        if (!m.buildDate.empty()) opt.buildDate = m.buildDate;
        if (auto delivered = readText(m.deliveredMidi); delivered.ok()) opt.model = creditModel(delivered.value());  // its writer
        auto built = compileChart(src.value(), *dialectFromName(m.dialect), opt);
        if (!built.ok()) {
            if (r.cause.empty()) r.cause = "build_stopped:" + built.error().code;
            r.firstDifference = built.error().message;
        } else {
            rebuilt = std::move(built).take().smf;
            if (rebuilt.empty() && r.cause.empty()) r.cause = "rebuilt_empty";
        }
    }
    midi::canon::CanonListing a;
    if (!rebuilt.empty()) {
        a = midi::canon::decodeCanonical(rebuilt);
        r.rebuiltCanonicalSha256 = a.sha256();
    }
    // 2. Only now read the delivered file, for the comparison.
    auto del = readText(m.deliveredMidi);
    if (!del.ok()) {
        if (r.cause.empty()) r.cause = "missing_file:delivered_midi";
        return r;
    }
    const std::vector<std::uint8_t> delivered(del.value().begin(), del.value().end());
    r.deliveredMidiSha256 = sha256Hex(delivered);
    const auto b = midi::canon::decodeCanonical(delivered);
    if (!b.ok) {
        if (r.cause.empty()) r.cause = "delivered_unreadable";
        if (r.firstDifference.empty()) r.firstDifference = b.reason;
        return r;
    }
    r.deliveredCanonicalSha256 = b.sha256();
    if (rebuilt.empty()) return r;
    r.rawBytesEqual = rebuilt == delivered ? "yes" : "no";
    const std::string diff = midi::canon::compareCanonical(a, b);
    if (diff.empty() && r.rebuiltCanonicalSha256 == r.deliveredCanonicalSha256) {
        r.match = r.cause.empty();  // a missing raw reply still fails the row (FR-010)
    } else {
        if (r.cause.empty()) r.cause = "canonical_differs";
        r.firstDifference = diff.empty() ? "canonical texts differ" : diff;
    }
    return r;
}

bool parityAllMatched(const ParityRun& run) { return !run.rows.empty() && run.matched == static_cast<int>(run.rows.size()); }

ParityRun runParity(const std::vector<ManifestRow>& rows) {
    ParityRun run;
    for (const auto& m : rows) {
        run.rows.push_back(paritySong(m));
        const auto& r = run.rows.back();
        if (r.match) ++run.matched;
        else if (r.cause == "canonical_differs") ++run.mismatched;
        else ++run.failed;
    }
    return run;
}

std::string tableText(const ParityRun& run) {
    std::string out = std::string(kParityHeader) + "\n";
    for (const auto& r : run.rows) {
        out += cell(r.id) + "\t" + cell(r.dialect) + "\t" + r.rawReplySha256 + "\t" + r.effectiveSourceSha256 + "\t" + r.deliveredMidiSha256 + "\t" +
               r.rebuiltCanonicalSha256 + "\t" + r.deliveredCanonicalSha256 + "\t" + r.rawBytesEqual + "\t" + (r.match ? "yes" : "no") + "\t" +
               cell(r.firstDifference) + "\t" + r.cause + "\n";
    }
    return out;
}

}  // namespace mg::chart
