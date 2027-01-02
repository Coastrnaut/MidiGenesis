// Registrations of the MG-910 commands: bundle write|verify|compare and lineage write|query|check.
#include "bundle.h"
#include "canonjson.h"
#include "cli.h"
#include "lineage.h"

namespace mgevidence {

namespace {

fs::path absPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }

// json.dumps(doc, indent=2, sort_keys=True, ensure_ascii=False) and a newline, as cleanroom and lineage print.
Outcome unicode(mg::Json r) {
    Outcome o = Outcome::ok(r);
    o.text = dumps(o.result, Form::PrettyUnicode) + std::string(1, 10);
    return o;
}

Command make(const char* name, const char* summary, const char* schema, const char* usage, std::size_t minPos,
             std::size_t maxPos) {
    Command c;
    c.name = name;
    c.summary = summary;
    c.schema = schema;
    c.usage = usage;
    c.minPositional = minPos;
    c.maxPositional = maxPos;
    return c;
}

Command bundleWriteCommand() {
    Command c = make("bundle write", "write the deterministic bundle of a run folder (evidence.py bundle)",
                     "mg.evidence.bundle.write/1", "RUN [--out FILE]", 1, 1);
    c.valueOptions = {"out"};
    c.run = [](const Args& a) {
        const fs::path run = absPath(a.positional[0]);
        const fs::path out = a.value("out") ? absPath(*a.value("out")) : run / "bundle.zip";
        return Outcome::ok(bundleWrite(run, out));
    };
    return c;
}

Command bundleVerifyCommand() {
    Command c = make("bundle verify", "recompute every hash and both roots of a bundle (evidence.py verify)",
                     "mg.evidence.bundle.verify/1", "BUNDLE", 1, 1);
    c.run = [](const Args& a) {
        Outcome o = Outcome::ok(bundleVerify(absPath(a.positional[0])));
        if (o.result["outcome"].asString() != "verified") o.exit = kExitValidation;  // MG-5170: the record is printed as before
        return o;
    };
    return c;
}

Command bundleCompareCommand() {
    Command c = make("bundle compare", "compare two bundles and write the clean-room report (evidence.py cleanroom --candidate)",
                     "mg.evidence.bundle.compare/1", "--reference A --candidate B [--report-dir DIR] [--root DIR]", 0, 0);
    c.valueOptions = {"reference", "candidate", "report-dir", "root"};
    c.run = [](const Args& a) {
        if (!a.value("reference") || !a.value("candidate"))
            throw EvidenceError(kExitUsage, "evidence.usage.compare",
                                "cleanroom needs --reference and exactly one of --candidate and --commit "
                                "(--dev-bin only with --commit)");
        for (const auto& p : {*a.value("reference"), *a.value("candidate")}) {
            std::error_code ec;
            if (!fs::is_regular_file(pathFromUtf8(p), ec))
                throw EvidenceError(kExitIo, "evidence.io.bundle", "bundle " + pathToUtf8(pathFromUtf8(p).filename()) + " missing");
        }
        const fs::path root = absPath(a.value("root").value_or("."));
        const mg::Json doc = compareReport(absPath(*a.value("reference")), absPath(*a.value("candidate")));
        const fs::path report = a.value("report-dir") ? absPath(*a.value("report-dir")) : root / "out" / "cleanroom" / "compare-report";
        std::error_code ec;
        fs::create_directories(report, ec);
        if (!atomicWrite(report / "cleanroom-report.json", dumps(doc, Form::PrettyUnicode) + "\n") ||
            !atomicWrite(report / "cleanroom-report.md", cleanroomMd(doc)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the clean-room report");
        return unicode(doc);
    };
    return c;
}

Command lineageWriteCommand() {
    Command c = make("lineage write", "write one PROV-JSON lineage record per table and number (evidence.py lineage write)",
                     "mg.evidence.lineage.write/1", "BUNDLE --tables LIST [--out DIR]", 1, 1);
    c.valueOptions = {"tables", "out"};
    c.run = [](const Args& a) {
        const fs::path z = absPath(a.positional[0]);
        if (!a.value("tables")) throw EvidenceError(kExitUsage, "evidence.usage.tables", "lineage write needs --tables");
        const fs::path out = a.value("out") ? absPath(*a.value("out")) : z.parent_path() / "lineage";
        return unicode(lineageWrite(z, absPath(*a.value("tables")), out));
    };
    return c;
}

Command lineageQueryCommand() {
    Command c = make("lineage query", "the lineage chain of one table or number (evidence.py lineage query)",
                     "mg.evidence.lineage.query/1", "ID [--lineage DIR]", 1, 1);
    c.valueOptions = {"lineage"};
    c.run = [](const Args& a) {
        return unicode(lineageQuery(absPath(a.value("lineage").value_or("lineage")), a.positional[0]));
    };
    return c;
}

Command lineageCheckCommand() {
    Command c = make("lineage check", "check every lineage record against its bundle (evidence.py lineage check)",
                     "mg.evidence.lineage.check/1", "BUNDLE [--lineage DIR]", 1, 1);
    c.valueOptions = {"lineage"};
    c.run = [](const Args& a) {
        const fs::path z = absPath(a.positional[0]);
        std::error_code ec;
        if (!fs::is_regular_file(z, ec))
            throw EvidenceError(kExitIo, "evidence.io.bundle", "bundle " + pathToUtf8(z.filename()) + " missing");
        return unicode(lineageCheck(z, a.value("lineage") ? absPath(*a.value("lineage")) : z.parent_path() / "lineage"));
    };
    return c;
}

}  // namespace

std::vector<Command> bundleCommands() {
    return {bundleWriteCommand(), bundleVerifyCommand(), bundleCompareCommand(),
            lineageWriteCommand(), lineageQueryCommand(), lineageCheckCommand()};
}

}  // namespace mgevidence
