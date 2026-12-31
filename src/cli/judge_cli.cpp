// midigenesis judge (MG-631): flip rate of pairwise LLM judges per provider on a fixed set. Offline only: the judges
// are deterministic mocks (labelled mock) run through the durable two-order judge over an in-memory workspace, or
// replies recorded earlier in a mg.judge.verdicts/1 file. This command never contacts a model.
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/option_number.h"
#include "midigenesis/orchestration/pairwise_judge.h"
#include "midigenesis/workspace/store.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;

void writeJudgeUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis judge flip --set SET.json (--mock KIND[,KIND...] | --verdicts FILE.jsonl) [--policy tie|escalate]\n"
                 "                         [--escalate-to NAME] [--threshold X] [--seed N] [--text]\n"
                 "  KIND: consistent | first_position | second_position | mixed | malformed | all\n"
                 "  Runs every pair in both orders (fresh labels); disagreement -> tie (or escalation, which only names the\n"
                 "  target). Mock judges are labelled mock and are not model results. Never contacts a model.\n";
}

namespace {

constexpr std::size_t kMaxJudgeFileBytes = 16u * 1024u * 1024u;

int judgeUsage() {
    writeJudgeUsage(std::cout);
    return 2;
}

int judgeFail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}

bool readAll(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size < 0 || static_cast<std::size_t>(size) > kMaxJudgeFileBytes) return false;
    in.seekg(0, std::ios::beg);
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

std::string rate(const std::optional<double>& v) {
    if (!v) return "unknown";
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", *v);
    return buf;
}

}  // namespace

int runJudgeCommand(int argc, char** argv) {
    if (argc < 3 || std::string(argv[2]) != "flip") return judgeUsage();
    std::map<std::string, std::string> opts;
    for (int i = 3; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--", 0) != 0) return judgeUsage();
        std::string k = s.substr(2);
        if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) opts[k] = argv[++i];
        else opts[k] = "true";
    }
    for (const auto& [k, v] : opts)
        if (k != "set" && k != "mock" && k != "verdicts" && k != "policy" && k != "escalate-to" && k != "threshold" && k != "seed" && k != "text")
            return judgeFail(2, "unknown option --" + cli::optionNameOnly(k) + cli::spaceHint(k));
    if (!opts.count("set") || (opts.count("mock") == opts.count("verdicts"))) return judgeUsage();

    orch::JudgePolicy policy;
    if (opts.count("policy")) {
        if (opts["policy"] == "tie") policy.onDisagreement = orch::DisagreementPolicy::Tie;
        else if (opts["policy"] == "escalate") policy.onDisagreement = orch::DisagreementPolicy::Escalate;
        else return judgeFail(2, "--policy must be tie or escalate");
    }
    if (opts.count("escalate-to")) policy.escalateTo = opts["escalate-to"];
    if (opts.count("seed")) {  // MG-4870: a number is read whole
        const auto n = readWhole("--seed", opts["seed"]);
        if (!n.ok()) return judgeFail(2, n.error().message);
        policy.labelSeed = n.value();
    }
    double threshold = orch::kDefaultFlipThreshold;
    if (opts.count("threshold")) {
        const auto t = readNumber("--threshold", opts["threshold"]);
        if (!t.ok()) return judgeFail(2, t.error().message);
        threshold = t.value();
        if (!(threshold >= 0.0 && threshold <= 1.0)) return judgeFail(2, "--threshold must be in [0, 1] (got '" + opts["threshold"] + "')");
    }

    std::string text;
    if (!readAll(opts["set"], text)) return judgeFail(3, "cannot read " + opts["set"]);
    auto set = orch::parseJudgeSet(text);
    if (!set.ok()) return judgeFail(set.error().code == "orch.judge.set.parse" ? 4 : 5, "[" + set.error().code + "] " + set.error().message);

    std::vector<orch::PairDecision> decisions;
    if (opts.count("mock")) {
        std::vector<orch::MockJudgeKind> kinds;
        std::stringstream ss(opts["mock"]);
        std::string item;
        while (std::getline(ss, item, ',')) {
            if (item == "all") {
                for (auto k : orch::allMockJudgeKinds()) kinds.push_back(k);
                continue;
            }
            auto k = orch::mockJudgeKindFromName(item);
            if (!k) return judgeFail(2, "unknown mock judge '" + item + "'");
            kinds.push_back(*k);
        }
        if (kinds.empty()) return judgeUsage();
        // The durable judge over an in-memory workspace: the same write-ahead path a studio judge uses.
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "judge-flip", ids);
        if (!song.ok()) return judgeFail(5, "[" + song.error().code + "] " + song.error().message);
        orch::PairwiseJudge judge(song.value(), ids);
        for (auto k : kinds) {
            auto mock = orch::makeMockJudge(k);
            auto r = judge.runSet(*mock, set.value(), policy);
            if (!r.ok()) return judgeFail(5, "[" + r.error().code + "] " + r.error().message);
            for (auto& d : r.value()) decisions.push_back(std::move(d));
        }
    } else {
        std::string lines;
        if (!readAll(opts["verdicts"], lines)) return judgeFail(3, "cannot read " + opts["verdicts"]);
        auto recs = orch::parseRecordedVerdicts(lines);
        if (!recs.ok()) return judgeFail(recs.error().code == "orch.judge.verdicts.parse" ? 4 : 5, "[" + recs.error().code + "] " + recs.error().message);
        auto ds = orch::decisionsFromRecorded(set.value(), recs.value(), policy);
        if (!ds.ok()) return judgeFail(5, "[" + ds.error().code + "] " + ds.error().message);
        decisions = std::move(ds).take();
    }

    const auto stats = orch::flipStatsByProvider(decisions, threshold);
    if (opts.count("text")) {
        char head[160];
        std::snprintf(head, sizeof head, "set %s synthetic=%s pairs=%zu policy=%s threshold=%.3f\n", set.value().name.c_str(),
                      set.value().synthetic ? "true" : "false", set.value().pairs.size(), std::string(orch::disagreementPolicyName(policy.onDisagreement)).c_str(),
                      threshold);
        std::cout << head;
        for (const auto& s : stats)
            std::cout << s.provider << " mock=" << (s.mock ? "true" : "false") << " pairs=" << s.pairs << " valid=" << s.valid << " flips=" << s.flips
                      << " ties=" << s.ties << " escalations=" << s.escalations << " winners=" << s.winners << " invalid=" << s.invalid
                      << " provider_failed=" << s.providerFailed << " uncertain=" << s.uncertain << " flip_rate=" << rate(s.flipRate)
                      << " first_position_rate=" << rate(s.firstPositionRate) << " usable=" << (s.usable ? "true" : "false") << "\n";
        std::cout << "note: mock rows are deterministic test judges, not model results; real flip rates need an owner-approved cap\n";
    } else {
        std::cout << orch::flipReportJson(set.value(), stats, decisions, threshold, policy).dump() << "\n";
    }
    return 0;
}
