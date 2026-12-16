// MG-3609: title memory and 9A rotation acceptance (a)-(f) on synthetic digests, plus the read-only MCP tool
// memory.check. Qt-free, offline. Usage: title_memory_check WORK_DIR
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/workspace/title_memory.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

int failures = 0;  // NOLINT
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

std::string h(const std::string& seed) { return sha256Hex(seed); }
memory::Pair pr(const std::string& seed) { return {h(seed + ".src"), h(seed + ".mid")}; }

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
void spit(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary);
    f << text;
}

memory::CheckRequest ask(const std::string& title, const std::string& q, const memory::Pair& parent) {
    memory::CheckRequest r;
    r.title = title;
    r.question = q;
    r.parent = parent;
    return r;
}

// One fixed scenario; the same calls give the same journal and index.
void scenario(memory::Store& st, bool crashLast) {
    const auto O = pr("O1"), S1 = pr("S1"), S2 = pr("S2");
    expect(st.setOriginal("001", O, "installed", "").ok(), "set O");
    memory::Step s1;
    s1.digests = S1;
    s1.parent = O;
    s1.status = "valid";
    s1.attempt = "001-s001";
    expect(st.addStep("001", s1).ok(), "add S1");
    auto d = st.openRoute(ask("001", "Is the backing too long?", O));
    expect(d.ok() && d.value().decision == "allowed" && d.value().as == "primary", "primary allowed");
    expect(st.close("001", d.value().route, "zero_gain", "no crossing").ok(), "close primary");
    memory::Step s2;
    s2.digests = S2;
    s2.parent = S1;
    s2.status = "candidate";
    s2.attempt = "renamed-branch";
    if (crashLast) {
        memory::Store crashing(st.root(), memory::Options{"2026-12-16T00:00:00.000Z", true});
        expect(crashing.addStep("001", s2).ok(), "append S2 then crash before the index");
    } else {
        expect(st.addStep("001", s2).ok(), "add S2");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(title_memory_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path work = pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    const memory::Options fixed{"2026-12-16T00:00:00.000Z", false};
    const auto O = pr("O1"), S1 = pr("S1"), S2 = pr("S2");

    // ---- (d) crash between journal append and index update: a rebuild gives a byte-identical index -------------
    {
        memory::Store a(work / "a", fixed), b(work / "b", fixed);
        scenario(a, false);
        scenario(b, true);
        expect(slurp(a.journalPath()) == slurp(b.journalPath()), "(d) same journal");
        expect(slurp(a.indexPath()) != slurp(b.indexPath()), "(d) the crashed index is stale");
        expect(b.rebuild().ok(), "(d) rebuild");
        expect(slurp(a.indexPath()) == slurp(b.indexPath()), "(d) rebuilt index byte-identical");
        // A torn last line (crash inside an append) is skipped, counted and kept; the next append starts a new line.
        { std::ofstream f(b.journalPath(), std::ios::binary | std::ios::app); f << "{\"kind\":\"ste"; }
        auto s = b.load();
        expect(s.ok() && s.value().torn == 1 && s.value().events == 5, "(d) torn tail counted");
        memory::Step s3;
        s3.digests = pr("S3");
        s3.parent = O;
        s3.status = "invalid";
        expect(b.addStep("001", s3).ok(), "(d) append after a torn tail");
        s = b.load();
        expect(s.ok() && s.value().torn == 1 && s.value().events == 6, "(d) torn line stays separate");
    }

    memory::Store st(work / "main", fixed);
    scenario(st, false);
    auto state = [&] { return st.load().value(); };

    // ---- (a) rename and branch map to the same record ----------------------------------------------------------
    {
        auto d = memory::check(state(), ask("", "Is it too strong?", S2));
        expect(d.title == "001" && d.resolvedBy == "digest", "(a) no name: the branch digests find title 001");
        d = memory::check(state(), ask("first-call-v2", "Is it too strong?", S1));
        expect(d.title == "001" && d.renamedFrom == "first-call-v2", "(a) a new name maps to the owner and is reported");
        memory::Store other(work / "main", memory::Options{"2026-12-17T00:00:00.000Z", false});
        expect(other.setOriginal("002", pr("O2"), "", "").ok(), "(a) second title");
        d = memory::check(state(), ask("002", "Is it too strong?", S1));
        expect(d.decision == "refused" && d.code == "memory.digest_owned", "(a) another title's name is refused");
    }

    // ---- (b) a repeated closed question without new evidence is refused, naming the prior route -----------------
    std::string prior;
    {
        auto d = memory::check(state(), ask("renamed", "  is the BACKING   too long? ", S2));
        expect(d.decision == "refused" && d.code == "memory.repeat_closed", "(b) repeat below a private step refused");
        expect(!d.route.empty() && d.message.find(d.route) != std::string::npos && d.prior["reason"].asString() == "no crossing",
               "(b) the refusal names the prior route and its reason");
        prior = d.route;
        // 9A: the one follow-up needs an observation; then the title rotates.
        d = memory::check(state(), ask("001", "Is it too strong?", O));
        expect(d.decision == "refused" && d.code == "memory.follow_up_needs_observation", "9A follow-up needs an observation");
        auto r = ask("001", "Is it too strong?", O);
        r.followUp = true;
        r.observation = "the softer attack lost 0.4 on velocity_arc";
        auto o = st.openRoute(r);
        expect(o.ok() && o.value().as == "follow_up", "9A follow-up allowed once");
        d = memory::check(state(), ask("001", "Is it too strong?", O));
        expect(d.decision == "resume" && d.route == o.value().route, "9A the open question resumes");
        expect(st.complete("001", o.value().route, "independent reproof").ok(), "10A completion work recorded");
        expect(st.close("001", o.value().route, "ceiling", "conditional ceiling 89.9").ok(), "close follow-up");
        r = ask("001", "Do they interact?", O);
        r.followUp = true;
        r.observation = "x";
        d = memory::check(state(), r);
        expect(d.decision == "refused" && d.code == "memory.rotate", "9A rotate after the follow-up");
        const Json t = memory::titleJson(state().titles.at("001"));
        expect(t["state"].asString() == "open" && t["rotation"].asString() == "rotate", "a closed route never retires the title");
        expect(t["routes"].asArray()[1]["completions"].asInt() == 1, "10A completion is not a new route");
    }

    // ---- (c) a new input digest reopens it ---------------------------------------------------------------------
    {
        auto r = ask("001", "Is the backing too long?", S1);
        r.evidence = h("new-kit-receipt");
        auto o = st.openRoute(r);
        expect(o.ok() && o.value().decision == "allowed" && o.value().as == "reopen" && o.value().route != prior, "(c) new evidence reopens");
        expect(st.close("001", o.value().route, "zero_gain", "still short").ok(), "close reopened");
        auto d = memory::check(state(), r);
        expect(d.decision == "refused" && d.code == "memory.evidence_seen", "(c) the same evidence cannot reopen twice");
        expect(state().titles.at("001").epoch == 2, "(c) epoch 2");
    }

    // ---- (e) a private step can never be marked as the trusted original ------------------------------------------
    {
        auto r = st.setOriginal("001", S1, "", "owner change");
        expect(!r.ok() && r.error().code == "memory.step_not_original", "(e) step digests refused as O (even with supersede)");
        r = st.setOriginal("003", S2, "", "");
        expect(!r.ok() && r.error().code == "memory.step_not_original", "(e) step digests refused as another title's O");
        memory::Step x;
        x.digests = pr("S9");
        x.parent = O;
        x.status = "original";
        r = st.addStep("001", x);
        expect(!r.ok() && r.error().code == "memory.step_not_original", "(e) status original refused");
        x.status = "valid";
        x.digests = O;
        r = st.addStep("001", x);
        expect(!r.ok() && r.error().code == "memory.step_is_original", "(e) O is not a step");
        expect(*state().titles.at("001").original == O, "(e) O unchanged");
        r = st.setOriginal("001", pr("O1b"), "", "");
        expect(!r.ok() && r.error().code == "memory.original_exists", "O changes only with a supersede reason");
    }

    // ---- (f) import of a stepreg-shaped store, counts, idempotence ---------------------------------------------
    {
        const fs::path reg = work / "stepreg";
        auto P = [&](const std::string& seed) { return std::make_pair(sha256Hex(seed + "-source"), sha256Hex(seed + "-midi")); };
        auto file = [&](const std::string& rel, const std::string& seed) {
            spit(reg / rel / "source.txt", seed + "-source");
            spit(reg / rel / "song.mid", seed + "-midi");
        };
        const auto o = P("o"), a = P("a"), b = P("b"), c = P("c");
        std::string tsv = "step\tid\tparent\tkind\tauthor\tutc\tsource_sha256\tmidi_sha256\tparent_source_sha256\tparent_midi_sha256\tvalid\tstrict_candidate\tnote\tstore\n";
        auto row = [&](const std::string& step, const std::string& parent, std::pair<std::string, std::string> d, std::pair<std::string, std::string> p,
                       const std::string& valid, const std::string& note) {
            tsv += step + "\t010\t" + parent + "\tvelocity\tmusic\t2026-12-16T22:00:00Z\t" + d.first + "\t" + d.second + "\t" + p.first + "\t" +
                   p.second + "\t" + valid + "\tFalse\t" + note + "\tstore/010/" + step + "\n";
        };
        row("010-s001", "O", o, o, "False", "O itself");
        row("010-s002", "O", a, o, "True", "\"\"\"quoted\"\" note\"");
        row("010-s003", "010-s002", b, a, "True", "child");
        row("010-s004", "O", c, o, "False", "files differ");
        spit(reg / "steps.tsv", tsv);
        file("store/010/010-s001", "o");
        file("store/010/010-s002", "a");
        file("store/010/010-s003", "b");
        file("store/010/010-s004", "zzz");
        spit(reg / "revoked.tsv", "step\tutc\treason\n010-s003\t2026-12-16T22:10:00Z\tbreaks hook rule\n");
        const std::string before = slurp(reg / "steps.tsv");
        memory::Store im(work / "import", fixed);
        auto c1 = im.importSteps(reg);
        expect(c1.ok(), "(f) import");
        if (c1.ok()) {
            const auto& n = c1.value();
            std::cout << "import: " << n.json().dump() << "\n";
            expect(n.rows == 4 && n.titles == 1 && n.originals == 1 && n.stepsAdded == 3 && n.baselineAliases == 1 && n.revoked == 1 &&
                   n.storeVerified == 3 && n.storeMismatched == 1 && n.conflicts == 0, "(f) counts");
        }
        auto c2 = im.importSteps(reg);
        expect(c2.ok() && c2.value().stepsAdded == 0 && c2.value().originals == 0 && c2.value().alreadyPresent == 3 &&
               c2.value().revokedAlready == 1, "(f) re-import adds nothing");
        expect(slurp(reg / "steps.tsv") == before, "(f) the step ledger is not written");
        const memory::State loaded = im.load().value();
        const auto& t = loaded.titles.at("010");
        expect(t.steps.size() == 3 && t.steps[0].note == "\"quoted\" note" && t.steps[1].revoked, "(f) note unquoted, revocation kept");
        auto d = memory::check(im.load().value(), ask("", "Is the backing too long?", memory::Pair{b.first, b.second}));
        expect(d.title == "010" && d.decision == "allowed", "(f) imported steps resolve their title");
    }

    // ---- MCP memory.check: same decision, server-owned root, no root = unavailable -------------------------------
    {
        const auto reg = mcp::builtinRegistry();
        mcp::ToolContext ctx;
        platform::unsetEnv("MG_ROOT");
        Json args = Json::object();
        args["question"] = "Is the backing too long?";
        args["parent_source_sha256"] = S2.source;
        args["parent_midi_sha256"] = S2.midi;
        auto none = reg.call("memory.check", args, ctx);
        expect(none && none->isError, "MCP: no root is an error");
        platform::setEnv("MG_ROOT", pathToUtf8(work / "main"));
        auto out = reg.call("memory.check", args, ctx);
        const auto cli = memory::decisionJson(memory::check(state(), ask("", "Is the backing too long?", S2)));
        expect(out && !out->isError && out->structured == cli, "MCP: the same decision as the CLI core");
        expect(out && out->structured["code"].asString() == "memory.repeat_closed", "MCP: repeat refused");
        args["root"] = "C:/elsewhere";
        auto bad = reg.call("memory.check", args, ctx);
        expect(bad && bad->isError, "MCP: the client cannot choose a root");
    }

    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "title_memory_check: OK\n";
    return 0;
}
