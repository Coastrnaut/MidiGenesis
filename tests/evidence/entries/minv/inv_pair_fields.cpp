// evidence.r8_inv_pair_fields (Round 8 MG-1016, F31-B, R8F31-AC04): E42 pair inputs that do not match are refused by
// name, never paired by guessing. Fixture-fed: E42 recorded dev cases (tests/r6/e42/recorded.tar.gz), analysed by
// `mg_evidence entry analyze` as a subprocess. No studio, provider, registered run or out/. Hand-written expectations:
//   changed-set              the planted set file main-07.json changed: not_estimable, the reason names main-07.json,
//                            no call is listed;
//   perfect + planted steps  the run's steps.json lists one paraphrase fewer for the first brief (main-01) than the set:
//                            exit 5 entry.validation.steps, the message names main-01;
//   parse-failure-and-crash  pair main-03-p01 is kept with parse_failure "paraphrase" and agree false.
// --mutate keep-set analyses the unchanged `perfect` case in place of `changed-set` (the mutant test must fail).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <string>

namespace {

using r7e::Envelope;

bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

}  // namespace

MG_TEST_MAIN_ARGS(r8_inv_pair_fields, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e42");
    mgh::Report r("r8_inv_pair_fields");
    if (!r.check(a.error.empty(), "INV-PF.ARGS", a.error)) return r.finish();
    if (!r.check(a.mutate.empty() || a.mutate == "keep-set", "INV-PF.ARGS", "unknown --mutate " + a.mutate))
        return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E42");
    e.verifyFixtures(r, "INV-PF.F");

    {  // INV-PF1: a changed set file is named and nothing is called.
        const std::string name = a.mutate == "keep-set" ? "perfect" : "changed-set";
        const Envelope res = e.run(name, "pf1");
        r.check(res.exit == 0 && res.str("/result/result/outcome") == "not_estimable" &&
                    contains(res.str("/result/result/reason"), "main-07.json") && r7e::Entry::listing(res.run).empty(),
                "INV-PF1", "changed set -> not_estimable naming main-07.json, no call: " + res.brief());
    }
    {  // INV-PF2: a step record that does not match the set is refused naming the brief.
        const auto run = e.build("perfect", "pf2");
        mgh::JsonValue steps = r7e::parse(mgh::readBytes(run / "steps.json"));
        const bool planted = r7e::erase(steps, "/docs/0/paraphrases/9");
        mgh::writeBytes(run / "steps.json", r7e::dump(steps));
        if (r.check(planted, "INV-PF2.plant", "steps.json docs[0] has 10 paraphrases")) {
            const Envelope res = e.analyzeCase("perfect", run);
            r.check(res.exit == 5 && res.errorCode() == "entry.validation.steps" && contains(res.errorMessage(), "main-01"),
                    "INV-PF2", "a paraphrase missing from the step record is refused naming main-01: " + res.brief());
        }
    }
    {  // INV-PF3: a parse failure stays a pair and counts as disagreement.
        const Envelope res = e.run("parse-failure-and-crash", "pf3");
        const auto pairs = res.file("pairs.json");
        const mgh::JsonValue* row = nullptr;
        if (pairs)
            if (const auto* list = pairs->find("pairs"))
                for (const auto& x : list->items)
                    if (r7e::text(x.find("id")) == "main-03-p01") row = &x;
        const auto* agree = row ? row->find("agree") : nullptr;
        r.check(row && r7e::text(row->find("parse_failure")) == "paraphrase" && agree &&
                    agree->kind == mgh::JsonValue::Kind::Bool && !agree->boolean,
                "INV-PF3", "pair main-03-p01 kept with parse_failure paraphrase, agree false: " + res.brief());
    }
    return r.finish();
}
