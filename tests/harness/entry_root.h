// MG-976/977 (Round 7 HD): C++ port of the EntryRoot planter of tests/r6/runner/entry_plant.py for the bounded dry runs
// of the converted entry tests (research.r6_eNN_dry_run). A temporary tree laid out like the repository holds ONE real
// preregistered entry verbatim (its `## Exx` section of docs/lab/round6/experiments-r6.md and its Index row), the
// claim-table rules, the fixture manifest, the entry's step list scripts/experiments/eNN/*.py, any extra files and,
// optionally, the entry's recorded frozen.json row; it is frozen with the retained
// `python -I scripts/experiments/freeze.py --write --root ROOT` and run by the repository's runner
// `python -I scripts/experiments/run_experiment.py Exx --root ROOT --dev-bin DIR` in dry mode (T4), never of record.
// Product-free: standard library and tests/harness headers only. Never names the sealed holdout.
#pragma once

#include "entry_run.h"

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgh::entry {

class EntryRoot {
public:
    struct Tools {
        std::string python;
        fs::path repo;
        fs::path devBin;  // folder of midigenesis_studio_core and mg_evidence
    };
    static constexpr const char* kExperiments = "docs/lab/round6/experiments-r6.md";
    static constexpr const char* kRules = "docs/lab/engineering/rounds/round6/claim-table-rules.md";
    static constexpr const char* kFrozen = "scripts/experiments/frozen.json";
    static constexpr const char* kSealedList = "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json";

    // files: repository-relative path -> bytes; a value equal to kCopy copies the file from the repository.
    EntryRoot(Tools tools, const fs::path& tmp, const std::string& eid, const std::map<std::string, std::string>& files,
              bool recordedFrozen)
        : tools_(std::move(tools)), tmp_(tmp), root_(tmp / "root"), eid_(eid) {
        std::error_code ec;
        fs::remove_all(tmp_, ec);
        nn_ = eid.substr(1);
        if (nn_.size() < 2) nn_ = "0" + nn_;
        std::string text = readBytes(tools_.repo / kExperiments);
        std::string lf;
        for (const char ch : text)
            if (ch != '\r') lf += ch;
        std::vector<std::string> lines;
        std::size_t s = 0;
        for (;;) {
            const std::size_t nl = lf.find('\n', s);
            lines.push_back(lf.substr(s, nl == std::string::npos ? std::string::npos : nl - s));
            if (nl == std::string::npos) break;
            s = nl + 1;
        }
        std::string body, row;
        const std::string head = "## " + eid;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (row.empty() && lines[i].rfind("| [" + eid + "](#", 0) == 0) row = lines[i];
            const std::string& l = lines[i];
            if (l.rfind(head, 0) == 0 && l.find_first_not_of(" \t\r\f\v", head.size()) == std::string::npos) {
                std::size_t j = i + 1;
                while (j < lines.size() && lines[j].rfind("## ", 0) != 0) ++j;
                body.clear();
                for (std::size_t k = i; k < j; ++k) body += lines[k] + (k + 1 < j ? "\n" : "");
                while (!body.empty() && body.back() == '\n') body.pop_back();
            }
        }
        if (body.empty() || row.empty()) throw std::runtime_error("the " + eid + " entry or its Index row is not in " + kExperiments);
        write(kExperiments,
              "# Planted experiments file\n\n## Index\n\n| Entry | Title | Weight | Family | Moves | Features | Cost | sha256 |\n"
              "|---|---|---|---|---|---|---|---|\n" + row + "\n\n" + body + "\n");
        copy(kRules);
        copy(kSealedList);  // MG-2084: the guard fails closed without it
        copy("tests/fixtures/r6/manifest.json");
        for (const auto& de : fs::directory_iterator(tools_.repo / "scripts" / "experiments" / ("e" + nn_))) {
            if (de.is_regular_file() && de.path().extension() == ".py")
                copy("scripts/experiments/e" + nn_ + "/" + de.path().filename().string());
        }
        for (const auto& [rel, data] : files) {
            if (data == kCopy) copy(rel);
            else write(rel, data);
        }
        if (recordedFrozen) {  // the entry's hash as the repository recorded it (freeze never re-judges it, MG-809)
            const JsonValue rec = parseJson(readBytes(tools_.repo / kFrozen));
            const JsonValue* row2 = at(rec, "entries");
            row2 = member(row2, eid);
            write(kFrozen, obj({{"schema", canonical(*rec.find("schema"))}, {"runner_version", canonical(*rec.find("runner_version"))},
                                {"entries", obj({{eid, row2 ? canonical(*row2) : "null"}})},
                                {"claim_table_rules", obj({{"path", q(kRules)}, {"sha256", "null"}})}}));
        }
        const RunResult fr = runPy({(tools_.repo / "scripts/experiments/freeze.py").string(), "--write", "--root", root_.string()}, 300);
        frozen_ = fr.exitCode == 0;
        freezeMessage_ = fr.out + fr.err;
    }
    static inline const std::string kCopy = "\x01copy";

    bool frozen() const { return frozen_; }
    const std::string& freezeMessage() const { return freezeMessage_; }
    const fs::path& root() const { return root_; }
    fs::path out() const { return root_ / "out" / "r6-dry" / ("E-" + nn_); }

    // Dry run through the repository's runner; result is the parsed result.json when written.
    RunResult run(std::optional<JsonValue>& result, double timeout = 900.0) const {
        std::vector<std::string> a = {(tools_.repo / "scripts/experiments/run_experiment.py").string(), eid_, "--root", root_.string()};
        if (!tools_.devBin.empty()) {
            a.push_back("--dev-bin");
            a.push_back(tools_.devBin.string());
        }
        RunResult r = runPy(a, timeout);
        result.reset();
        const fs::path res = out() / "result.json";
        if (fs::is_regular_file(res)) {
            try {
                result = parseJson(readBytes(res));
            } catch (const std::exception&) {
            }
        }
        return r;
    }
    // `eid` in this root through the repository's runner, answered as JSON (`--json` passes through to mg_evidence run).
    Evidence answer(const std::string& eid, double timeout = 300.0) const {
        Evidence e;
        e.r = runPy({(tools_.repo / "scripts/experiments/run_experiment.py").string(), eid, "--root", root_.string(), "--dev-bin",
                     tools_.devBin.string(), "--json"}, timeout);
        try {
            if (e.r.out.find_first_not_of(" \t\r\n") != std::string::npos) {
                e.doc = parseJson(e.r.out);
                e.parsed = true;
            }
        } catch (const JsonError&) {
        }
        return e;
    }
    // The exact refusal of a sealed entry (MG-2084): exit 7 and evidence.refused.sealed, not just any failure.
    static bool refusedAsSealed(const Evidence& e) { return e.code() == 7 && e.errorCode() == "evidence.refused.sealed"; }
    // The sealed list in this root is the repository's committed one, byte for byte.
    bool holdsCommittedSealedList() const {
        return readBytes(root_ / kSealedList) == readBytes(tools_.repo / kSealedList);
    }
    // attempts.jsonl lines.
    std::vector<JsonValue> attempts() const {
        std::vector<JsonValue> v;
        const fs::path p = out() / "attempts.jsonl";
        if (!fs::is_regular_file(p)) return v;
        std::istringstream in(readBytes(p));
        std::string l;
        while (std::getline(in, l))
            if (l.find_first_not_of(" \t\r") != std::string::npos) {
                try {
                    v.push_back(parseJson(l));
                } catch (const std::exception&) {
                }
            }
        return v;
    }
    // The studio argv (after `studio`, short form) of every recorded call line of attempts.jsonl.
    std::vector<std::vector<std::string>> callArgs() const {
        std::vector<std::vector<std::string>> out;
        for (const auto& a : attempts()) {
            if (str(a.find("kind")) != "call") continue;
            std::vector<std::string> args;
            if (const JsonValue* x = a.find("args"))
                for (const auto& i : x->items) args.push_back(i.text);
            out.push_back(args);
        }
        return out;
    }

private:
    void write(const std::string& rel, const std::string& data) { writeBytes(root_ / rel, data); }
    void copy(const std::string& rel) { writeBytes(root_ / rel, readBytes(tools_.repo / rel)); }
    RunResult runPy(std::vector<std::string> args, double timeout) const {
        RunSpec s;
        s.program = tools_.python;
        args.insert(args.begin(), "-I");
        s.args = args;
        s.workingDir = tmp_.string();
        s.timeoutSeconds = timeout;
        fs::create_directories(tmp_);
        return mgh::run(s);
    }
    Tools tools_;
    fs::path tmp_, root_;
    std::string eid_, nn_;
    bool frozen_ = false;
    std::string freezeMessage_;
};

}  // namespace mgh::entry
