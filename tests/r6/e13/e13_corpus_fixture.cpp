// MG-974 (the platform plan HC): test-only port of e13_fixture.py and the EntryRoot planter; see e13_corpus_fixture.h.
#include "e13_corpus_fixture.h"
#include "files.h"

#include <sstream>
#include <stdexcept>

namespace e13 {

const char* const kRun = "ev/MG-286/real-claude-fixture";
const char* const kTree = "ev/MG-375/real-local-fixture";
const char* const kSong = "ev/MG-642/real-song-fixture";
const char* const kAudit = "tests/fixtures/r6/e13/mock-session-audit.json";
const char* const kSourcesFile = "scripts/experiments/corpus_sources.json";
const std::string Root::kCopy = std::string("\x01" "copy");

namespace {

const char* const kExperiments = "docs/lab/round6/experiments-r6.md";
const char* const kPlanA = "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n";
const char* const kPlanB = "MGL 1\nTEMPO 120\nSECTION B 2 BARS { TYPE chorus }\n";

// json.dumps(..., indent=1) of the sources list, in the insertion order e13_fixture.py writes it.
const char* const kSourcesJson =
    "{\n \"schema\": \"midigenesis.r6.corpus_sources.v1\",\n \"sources\": [\n  {\n   \"id\": \"fx-claude\",\n   \"kind\": "
    "\"mg286_run\",\n   \"path\": \"ev/MG-286/real-claude-fixture\",\n   \"provider\": \"claude\",\n   \"date\": "
    "\"2026-12-01\"\n  },\n  {\n   \"id\": \"fx-local\",\n   \"kind\": \"wire_tree\",\n   \"path\": "
    "\"ev/MG-375/real-local-fixture\",\n   \"provider\": \"local\",\n   \"date\": \"2026-12-02\"\n  },\n  {\n   \"id\": "
    "\"fx-song\",\n   \"kind\": \"mg642_song\",\n   \"path\": \"ev/MG-642/real-song-fixture\",\n   \"date\": "
    "\"2026-12-03\"\n  }\n ],\n \"scan_roots\": [\n  \"ev/MG-286\"\n ],\n \"default_output_caps\": {\n  \"claude\": {\n   "
    "\"tokens\": 8192,\n   \"source\": \"fixture\"\n  },\n  \"local\": {\n   \"tokens\": 16384,\n   \"source\": "
    "\"fixture\"\n  }\n }\n}";

std::string line(const JsonValue& v) { return r6t::pyDumps(v) + "\n"; }  // json.dumps(r, sort_keys=True) + "\n"

std::string cell(const std::string& arm, const std::string& prompt, const std::string& status, const std::string& stops,
                 const std::string& mglSha, const std::string& inputTokens) {
    std::string midi;
    for (int i = 0; i < 32; ++i) {
        midi += "ab";
    }
    return line(r6t::J("{\"model\": \"claude-fixture-model\", \"requests\": 1, \"repairs\": 0, \"input_tokens\": " + inputTokens +
                       ", \"output_tokens\": 50, \"reasoning_tokens\": 0, \"millis\": 1000.0, \"usd\": 0.01, \"midi_sha256\": \"" +
                       midi + "\", \"arm\": \"" + arm + "\", \"prompt\": \"" + prompt + "\", \"seed\": 2026, \"status\": \"" +
                       status + "\", \"stop_reasons\": " + stops + ", \"mgl_sha256\": " + mglSha + "}"));
}

}  // namespace

const std::map<std::pair<std::string, std::string>, Row>& expected() {
    static const std::map<std::pair<std::string, std::string>, Row> m = {
        {{"claude", "call:-"}, Row{5, 4, 2, 1, 0, 1}},
        {{"claude", "cell:claude-direct-mgl"}, Row{2, 2, 0, 0, 1, 1}},
        {{"claude", "cell:claude-tools"}, Row{2, 2, 1, 1, 0, 0}},
        {{"local", "call:sub"}, Row{3, 3, 1, 0, 0, 0}},
        {{"claude", "stage:claude"}, Row{1, 1, 0, 0, 1, 1}},
        {{"local", "stage:qwen"}, Row{1, 1, 0, 0, 0, 1}},
    };
    return m;
}

const std::map<std::string, std::map<std::string, long long>>& sources() {
    static const std::map<std::string, std::map<std::string, long long>> m = {
        {"fx-claude", {{"cell", 4}, {"call", 5}}}, {"fx-local", {{"call", 3}}}, {"fx-song", {{"stage", 2}}}};
    return m;
}

std::map<std::string, std::string> corpusFiles(bool withResults) {
    std::map<std::string, std::string> files;
    const std::string run = kRun, tree = kTree, song = kSong;
    files[run + "/mgl/claude-direct-mgl_P001_2026.mgl"] = kPlanA;
    files[run + "/mgl/claude-tools_P001_2026.mgl"] = kPlanB;
    const std::string shaA = "\"" + mgh::sha256Hex(kPlanA) + "\"", shaB = "\"" + mgh::sha256Hex(kPlanB) + "\"";
    files[run + "/cells.jsonl"] = cell("claude-direct-mgl", "P001", "ok", "[\"end_turn\"]", shaA, "100") +
                                  cell("claude-direct-mgl", "P002", "invalid_mgl", "[\"end_turn\"]", "null", "null") +
                                  cell("claude-tools", "P001", "ok", "[\"max_tokens\", \"end_turn\"]", shaB, "100") +
                                  cell("claude-tools", "P002", "failed", "[\"refusal\"]", "null", "100");
    std::string wire;
    const char* const stops[] = {"max_tokens", "end_turn", "refusal", nullptr, "max_tokens"};  // nullptr: no result
    for (int i = 1; i <= 5; ++i) {
        const std::string n = std::to_string(i);
        const std::string utc = "2026-12-01T21:0" + n + ":00.000Z";
        const std::string cid = "T/claude#" + n + "@" + utc;
        wire += line(r6t::J("{\"event\": \"dispatch\", \"id\": \"" + cid +
                            "\", \"max_tokens\": 8192, \"model\": \"claude-fixture-model\", \"provider\": \"claude\", \"utc\": \"" +
                            utc + "\"}"));
        const char* stop = stops[i - 1];
        if (stop != nullptr && withResults) {
            const std::string out = std::string(stop) == "max_tokens" ? "8192" : "300";
            wire += line(r6t::J("{\"event\": \"result\", \"id\": \"" + cid + "\", \"ok\": true, \"input_tokens\": 10, \"output_tokens\": " +
                                out + ", \"reasoning_tokens\": 0, \"response_model\": \"claude-fixture-model\", \"stop_reason\": \"" +
                                stop + "\", \"wall_ms\": " + std::to_string(900 + i) +
                                ", \"charged_usd\": 0.02, \"utc\": \"2026-12-01T21:0" + n + ":09.000Z\"}"));
        }
    }
    files[run + "/wire.jsonl"] = wire;
    std::string lw;
    const char* const lstops[] = {"length", "stop", "stop"};
    for (int i = 1; i <= 3; ++i) {
        const std::string n = std::to_string(i);
        const std::string utc = "2026-12-02T02:0" + n + ":00.000Z";
        const std::string cid = "T/local#" + n + "@" + utc;
        lw += line(r6t::J("{\"event\": \"dispatch\", \"id\": \"" + cid +
                          "\", \"max_tokens\": 16384, \"model\": \"local-fixture-model\", \"provider\": \"local\", \"utc\": \"" + utc +
                          "\"}"));
        if (withResults) {
            const std::string stop = lstops[i - 1];
            lw += line(r6t::J("{\"event\": \"result\", \"id\": \"" + cid + "\", \"ok\": true, \"input_tokens\": 20, \"output_tokens\": " +
                              (stop == "length" ? "16384" : "400") +
                              ", \"reasoning_tokens\": 0, \"response_model\": \"local-fixture-model\", \"stop_reason\": \"" + stop +
                              "\", \"wall_ms\": " + std::to_string(2000 + i) + ", \"charged_usd\": 0.0, \"utc\": \"2026-12-02T02:0" +
                              n + ":30.000Z\"}"));
        }
    }
    files[tree + "/sub/wire.jsonl"] = lw;
    files[song + "/preflight.json"] =
        "{\"stages\": [{\"key\": \"plan\", \"lane\": \"claude\"}, {\"key\": \"melody\", \"lane\": \"qwen\"}], \"claude_model\": "
        "\"claude-fixture-model\", \"qwen_model\": \"local-fixture-model\"}";
    files[song + "/summary.json"] = "{\"campaign_id\": \"fixture-campaign\"}";
    files[song + "/stages/plan.json"] = "{\"usable\": false}";
    files[song + "/stages/melody.json"] = "{\"usable\": true}";
    files[kSourcesFile] = kSourcesJson;
    return files;
}

std::map<std::string, std::string> plantFiles(bool withCorpus, bool withResults, const std::string& figuresPy) {
    std::map<std::string, std::string> files = {{kAudit, Root::kCopy}};
    if (withCorpus) {
        for (auto& [k, v] : corpusFiles(withResults)) {
            files[k] = v;
        }
    } else {  // the sources list without the recorded folders (a checkout without local evidence)
        files[kSourcesFile] = kSourcesJson;
    }
    if (!figuresPy.empty()) {
        files["scripts/experiments/e13/paper_figures.py"] = figuresPy;
    }
    return files;
}

Root::Root(const Tools& tools, const fs::path& tmp, const std::map<std::string, std::string>& files)
    : tools_(tools), tmp_(tmp), root_(tmp / "root") {
    r6t::removeTree(tmp_);
    const std::string text = r6t::lf(r6t::readFile(tools_.repo / kExperiments));
    // freeze.entry_texts: from the `## E13` line up to the next `## ` line, trailing newlines removed.
    std::vector<std::string> lines;
    {
        std::size_t start = 0;
        for (;;) {
            const std::size_t nl = text.find('\n', start);
            lines.push_back(text.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
            if (nl == std::string::npos) {
                break;
            }
            start = nl + 1;
        }
    }
    std::string body, row;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (row.empty() && lines[i].rfind("| [E13](#", 0) == 0) {
            row = lines[i];
        }
        const std::string& l = lines[i];
        bool head = l.rfind("## E13", 0) == 0 && l.find_first_not_of(" \t\r\f\v", 6) == std::string::npos;
        if (head) {
            std::size_t j = i + 1;
            while (j < lines.size() && lines[j].rfind("## ", 0) != 0) {
                ++j;
            }
            body.clear();
            for (std::size_t k = i; k < j; ++k) {
                body += lines[k] + (k + 1 < j ? "\n" : "");
            }
            while (!body.empty() && body.back() == '\n') {
                body.pop_back();
            }
        }
    }
    if (body.empty() || row.empty()) {
        throw std::runtime_error("the E13 entry or its Index row is not in " + std::string(kExperiments));
    }
    const std::string head =
        "# Planted experiments file\n\n## Index\n\n| Entry | Title | Weight | Family | Moves | Features | Cost | sha256 |\n"
        "|---|---|---|---|---|---|---|---|\n";
    r6t::writeFile(root_ / kExperiments, head + row + "\n\n" + body + "\n");
    const auto copy = [&](const std::string& rel) { r6t::writeFile(root_ / r6t::u8path(rel), r6t::readFile(tools_.repo / r6t::u8path(rel))); };
    copy("docs/lab/engineering/rounds/round6/claim-table-rules.md");
    copy("docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json");  // MG-2084: the guard fails closed without it
    copy("tests/fixtures/r6/manifest.json");
    for (const auto& rel : r6t::filesUnder(tools_.repo / "scripts/experiments/e13")) {
        if (rel.size() > 3 && rel.compare(rel.size() - 3, 3, ".py") == 0 && rel.find('/') == std::string::npos) {
            copy("scripts/experiments/e13/" + rel);
        }
    }
    for (const auto& [rel, data] : files) {
        if (data == kCopy) {
            copy(rel);
        } else {
            r6t::writeFile(root_ / r6t::u8path(rel), data);
        }
    }
    const r6t::Proc p = r6t::run(tools_.python, {"-I", r6t::text(tools_.repo / "scripts/experiments/freeze.py"), "--write", "--root",
                                                 r6t::text(root_)},
                                 tmp_);
    frozen_ = p.code == 0;
    freezeMsg_ = p.out + p.err;
}

r6t::Proc Root::run(bool withBinaries, std::optional<JsonValue>& result) const {
    std::vector<std::string> args = {"-I", r6t::text(tools_.repo / "scripts/experiments/run_experiment.py"), "E13", "--root",
                                     r6t::text(root_)};
    if (withBinaries && !tools_.devBin.empty()) {
        args.push_back("--dev-bin");
        args.push_back(r6t::text(tools_.devBin));
    }
    r6t::Proc p = r6t::run(tools_.python, args, tmp_, 900.0);
    result = r6t::isFile(out() / "result.json") ? r6t::parse(r6t::readFile(out() / "result.json")) : std::nullopt;
    return p;
}

std::vector<JsonValue> Root::attempts() const {
    std::vector<JsonValue> out;
    std::istringstream in(r6t::readFile(this->out() / "attempts.jsonl"));
    std::string l;
    while (std::getline(in, l)) {
        if (l.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }
        if (auto v = r6t::parse(l)) {
            out.push_back(*v);
        }
    }
    return out;
}

}  // namespace e13
