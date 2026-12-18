// MG-3679: the common arm evidence envelope (see arm_envelope.h).
#include "midigenesis/ai/arm_envelope.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::envelope {

namespace {

const std::set<std::string> kTreatments{"gen", "morph", "conformance"};
const std::set<std::string> kPurposes{"study", "pilot", "smoke", "dev", "conformance", "exploratory"};
const std::set<std::string> kDrivers{"factory", "experiment_arm"};
const std::set<std::string> kOutcomeStates{"delivered", "refused", "failed", "alias", "omitted", "pending"};
const std::set<std::string> kControlKinds{"unchanged", "same_seed", "repeat"};
const std::set<std::string> kCoverageStates{"COMPLETE", "INCOMPLETE", "none"};
const std::set<std::string> kDraftKeys{"driver", "treatment", "purpose", "study", "label", "cells", "outcomes",
                                       "scope", "parameters", "builds", "controls", "coverage", "verdict"};
const std::set<std::string> kFilledKeys{"schema", "state", "study_eligible", "written_at", "envelope_sha256"};
// Amendment 001: optional fields (envelopes written before it still check).
const std::set<std::string> kOptionalKeys{"guards"};
const std::set<std::string> kGuardScopes{"absolute", "root_relative"};
const std::set<std::string> kApplicability{"applied", "inapplicable"};
const std::set<std::string> kGuardResults{"pass", "fail", "pending"};
const std::set<std::string> kFirstAttemptStates{"delivered", "held", "refused", "failed", "pending"};

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

struct Checker {
    std::vector<Problem> problems;
    void add(const std::string& code, const std::string& detail) { problems.push_back({code, detail}); }
    bool str(const Json& o, const char* key, const std::string& where) {
        if (!o[key].isString()) {
            add("envelope.schema", where + "." + key + " is not a string");
            return false;
        }
        return true;
    }
    // A fixed object: exactly these keys plus any of `optional` (missing -> schema, extra -> override).
    bool exact(const Json& o, const std::set<std::string>& keys, const std::string& where, const std::set<std::string>& optional = {}) {
        if (!o.isObject()) {
            add("envelope.schema", where + " is not an object");
            return false;
        }
        bool ok = true;
        for (const auto& k : keys)
            if (!o.contains(k)) {
                add("envelope.schema", where + " has no " + k);
                ok = false;
            }
        for (const auto& [k, v] : o.asObject())
            if (!keys.count(k) && !optional.count(k)) {
                add("envelope.override", where + " has the unknown field " + k);
                ok = false;
            }
        return ok;
    }
};

// `override` / `overrides` anywhere, including the free objects scope and parameters.
void findOverrideKeys(const Json& j, const std::string& where, Checker& c) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (k == "override" || k == "overrides") c.add("envelope.override", where + "." + k + " is an override");
            findOverrideKeys(v, where + "." + k, c);
        }
    } else if (j.isArray()) {
        for (std::size_t i = 0; i < j.asArray().size(); ++i) findOverrideKeys(j.asArray()[i], where + "[" + std::to_string(i) + "]", c);
    }
}

bool anyPending(const Json& e) {
    for (const auto& o : e["outcomes"].isArray() ? e["outcomes"].asArray() : JsonArray{})
        if (o["state"].asString() == "pending") return true;
    return false;
}

std::vector<std::string> sortedUnique(std::vector<std::string> v) {
    std::stable_sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

bool studyHashesValid(const Json& e) {
    const Json& s = e["study"];
    return s.isObject() && isHex64(s["protocol_sha256"].asString()) && isHex64(s["pin_lock_sha256"].asString());
}

bool eligible(const Json& e, const std::vector<std::string>& reasons) {
    if (e["purpose"].asString() != "study" || !studyHashesValid(e)) return false;
    if (e["label"]["dialect"].asString() == "unknown") return false;
    return std::none_of(reasons.begin(), reasons.end(), [](const std::string& r) { return r.rfind("controls.", 0) == 0; });
}

}  // namespace

const std::vector<std::string>& labelFields() {
    static const std::vector<std::string> f{"dialect", "route", "model", "cli_version", "effort", "flags",
                                            "format_version", "judge_version", "brief_pool_sha256"};
    return f;
}

std::string envelopeHash(const Json& envelope) {
    Json copy = envelope;
    if (copy.isObject()) copy.mutObject().erase("envelope_sha256");
    return sha256Hex(copy.dump());
}

std::vector<std::string> controlReasons(const Json& e) {
    std::vector<std::string> out;
    const JsonArray& controls = e["controls"].isArray() ? e["controls"].asArray() : JsonArray{};
    std::map<std::tuple<std::string, std::string, std::string>, std::set<std::string>> outputs;
    std::map<std::pair<std::string, std::string>, std::map<std::string, int>> counts;
    for (const auto& c : controls) {
        const std::string kind = c["kind"].asString(), fixture = c["fixture"].asString(), build = c["build"].asString();
        outputs[{kind, fixture, build}].insert(c["output_sha256"].asString());
        ++counts[{fixture, build}][kind];
    }
    for (const auto& [key, hashes] : outputs)
        if (std::get<0>(key) != "repeat" && hashes.size() > 1) out.push_back("controls.disagreement");
    const std::string treatment = e["treatment"].asString();
    if (treatment == "morph" || treatment == "conformance") {
        // Every (fixture, build) of the arm's cells: the parent of each cell and the build that made it.
        std::set<std::string> fixtures;
        for (const auto& cell : e["cells"].isArray() ? e["cells"].asArray() : JsonArray{})
            if (!cell["parent_sha256"].asString().empty()) fixtures.insert(cell["parent_sha256"].asString());
        const std::string build = e["builds"]["made"]["id"].asString();
        if (fixtures.empty()) fixtures.insert("");
        for (const auto& f : fixtures) {
            auto it = counts.find({f, build});
            const int unchanged = it == counts.end() ? 0 : it->second["unchanged"];
            const int same = it == counts.end() ? 0 : it->second["same_seed"];
            if (unchanged < kDeterministicControls || same < kDeterministicControls) {
                out.push_back("controls.incomplete");
                break;
            }
        }
        // Amendment 001 (R9-11): unchanged controls are repeated changed-output checks against the bytes they reproduce.
        std::map<std::pair<std::string, std::string>, std::set<std::int64_t>> repeats;
        for (const auto& c : controls) {
            if (c["kind"].asString() != "unchanged") continue;
            repeats[{c["fixture"].asString(), c["build"].asString()}].insert(c["repeat"].asInt());
            if (!c["input_sha256"].isString() || c["input_sha256"].asString().empty()) out.push_back("controls.unchecked");
            else if (c["input_sha256"].asString() != c["output_sha256"].asString()) out.push_back("controls.changed_output");
        }
        for (const auto& [key, r] : repeats)
            if (r.size() < 2) out.push_back("controls.unrepeated");
    }
    return sortedUnique(out);
}

std::vector<Problem> checkEnvelope(const Json& e) {
    Checker c;
    std::set<std::string> top(kDraftKeys);
    top.insert(kFilledKeys.begin(), kFilledKeys.end());
    findOverrideKeys(e, "envelope", c);
    if (!c.exact(e, top, "envelope", kOptionalKeys)) return c.problems;
    if (e["schema"].asString() != kSchema) c.add("envelope.schema", "schema is not mg.arm.envelope/1");
    if (!kDrivers.count(e["driver"].asString())) c.add("envelope.schema", "driver is factory or experiment_arm");
    if (!kTreatments.count(e["treatment"].asString())) c.add("envelope.schema", "treatment is gen, morph or conformance");
    if (!kPurposes.count(e["purpose"].asString())) c.add("envelope.schema", "purpose is study, pilot, smoke, dev, conformance or exploratory");
    if (!e["study"].isNull() && c.exact(e["study"], {"protocol_sha256", "pin_lock_sha256"}, "study"))
        if (!studyHashesValid(e)) c.add("envelope.schema", "study hashes are 64 lower-case hex characters");
    std::set<std::string> nine(labelFields().begin(), labelFields().end());
    if (c.exact(e["label"], nine, "label"))
        for (const auto& f : labelFields()) c.str(e["label"], f.c_str(), "label");
    if (!e["scope"].isObject()) c.add("envelope.schema", "scope is not an object");
    if (!e["parameters"].isObject()) c.add("envelope.schema", "parameters is not an object");
    if (c.exact(e["builds"], {"made", "scored"}, "builds"))
        for (const char* b : {"made", "scored"})
            if (c.exact(e["builds"][b], {"id", "program_sha256"}, std::string("builds.") + b)) {
                c.str(e["builds"][b], "id", std::string("builds.") + b);
                c.str(e["builds"][b], "program_sha256", std::string("builds.") + b);
            }
    if (c.exact(e["coverage"], {"state", "receipt_sha256"}, "coverage")) {
        if (!kCoverageStates.count(e["coverage"]["state"].asString())) c.add("envelope.schema", "coverage.state is COMPLETE, INCOMPLETE or none");
        c.str(e["coverage"], "receipt_sha256", "coverage");
    }
    if (c.exact(e["verdict"], {"value", "reasons"}, "verdict", {"success"})) {
        c.str(e["verdict"], "value", "verdict");
        if (!e["verdict"]["reasons"].isArray()) c.add("envelope.schema", "verdict.reasons is not an array");
        if (e["verdict"].contains("success") && !e["verdict"]["success"].isBool()) c.add("envelope.schema", "verdict.success is true or false");
    }
    if (!e["study_eligible"].isBool()) c.add("envelope.schema", "study_eligible is not a boolean");
    if (!e["written_at"].isInt()) c.add("envelope.schema", "written_at is not an integer");
    if (!e["state"].isString() || (e["state"].asString() != "complete" && e["state"].asString() != "open"))
        c.add("envelope.schema", "state is complete or open");

    // Controls: never attempts (no cell field).
    if (!e["controls"].isArray()) c.add("envelope.schema", "controls is not an array");
    else
        for (std::size_t i = 0; i < e["controls"].size(); ++i) {
            const Json& k = e["controls"].asArray()[i];
            const std::string w = "controls[" + std::to_string(i) + "]";
            if (!c.exact(k, {"kind", "fixture", "build", "repeat", "output_sha256"}, w, {"input_sha256"})) continue;
            if (k.contains("input_sha256") && !k["input_sha256"].isString()) c.add("envelope.schema", w + ".input_sha256 is not a string");
            if (!kControlKinds.count(k["kind"].asString())) c.add("envelope.schema", w + ".kind is unchanged, same_seed or repeat");
            if (!k["repeat"].isInt() || k["repeat"].asInt() < 1) c.add("envelope.schema", w + ".repeat is a whole number from 1");
            c.str(k, "fixture", w);
            c.str(k, "build", w);
            c.str(k, "output_sha256", w);
        }

    // Cells and outcomes reconcile: one outcome per intended cell.
    std::map<std::string, int> cellIds;
    if (!e["cells"].isArray()) c.add("envelope.schema", "cells is not an array");
    else
        for (std::size_t i = 0; i < e["cells"].size(); ++i) {
            const Json& cell = e["cells"].asArray()[i];
            const std::string w = "cells[" + std::to_string(i) + "]";
            if (!c.exact(cell, {"cell", "title", "parent_sha256"}, w)) continue;
            if (!c.str(cell, "cell", w) || cell["cell"].asString().empty()) continue;
            c.str(cell, "title", w);
            if (c.str(cell, "parent_sha256", w) && !cell["parent_sha256"].asString().empty() && !isHex64(cell["parent_sha256"].asString()))
                c.add("envelope.schema", w + ".parent_sha256 is 64 hex characters or empty");
            if (cellIds.count(cell["cell"].asString())) c.add("envelope.reconcile", "cell " + cell["cell"].asString() + " is listed twice");
            cellIds[cell["cell"].asString()] = 0;
        }
    std::map<std::string, std::string> stateOf;
    if (!e["outcomes"].isArray()) c.add("envelope.schema", "outcomes is not an array");
    else {
        for (std::size_t i = 0; i < e["outcomes"].size(); ++i) {
            const Json& o = e["outcomes"].asArray()[i];
            const std::string w = "outcomes[" + std::to_string(i) + "]";
            if (!c.exact(o, {"cell", "state", "code", "reason", "attempt", "output_sha256", "alias_of"}, w, {"first_attempt"})) continue;
            if (o.contains("first_attempt") && !kFirstAttemptStates.count(o["first_attempt"].asString()))
                c.add("envelope.schema", w + ".first_attempt is delivered, held, refused, failed or pending");
            const std::string id = o["cell"].asString(), st = o["state"].asString();
            for (const char* k : {"cell", "state", "code", "reason", "alias_of"}) c.str(o, k, w);
            if (!kOutcomeStates.count(st)) c.add("envelope.schema", w + ".state is delivered, refused, failed, alias, omitted or pending");
            if (!o["attempt"].isInt() || o["attempt"].asInt() < 0) c.add("envelope.schema", w + ".attempt is a whole number");
            if (!o["output_sha256"].isArray()) c.add("envelope.schema", w + ".output_sha256 is not an array");
            else
                for (const auto& h : o["output_sha256"].asArray())
                    if (!isHex64(h.asString())) c.add("envelope.schema", w + ".output_sha256 holds a value that is not a sha256");
            if (!cellIds.count(id)) {
                c.add("envelope.reconcile", "an outcome names cell " + id + ", which is not an intended cell");
                continue;
            }
            if (++cellIds[id] > 1) c.add("envelope.reconcile", "cell " + id + " has more than one outcome");
            stateOf[id] = st;
            if ((st == "refused" || st == "failed") && o["code"].asString().empty()) c.add("envelope.reconcile", "cell " + id + " is " + st + " without a code");
            if (st == "omitted" && o["reason"].asString().empty()) c.add("envelope.reconcile", "cell " + id + " is omitted without a reason");
        }
        for (const auto& o : e["outcomes"].asArray())
            if (o["state"].asString() == "alias") {
                auto it = stateOf.find(o["alias_of"].asString());
                if (it == stateOf.end() || it->second != "delivered")
                    c.add("envelope.reconcile", "cell " + o["cell"].asString() + " is an alias of a cell that was not delivered");
            }
        for (const auto& [id, n] : cellIds)
            if (n == 0) c.add("envelope.reconcile", "cell " + id + " has no outcome");
    }
    // Amendment 001 (R9-6): per-guard applicability; a root cannot pass a comparison against itself.
    std::set<std::string> roots;
    for (const auto& cell : e["cells"].isArray() ? e["cells"].asArray() : JsonArray{})
        if (e["driver"].asString() == "factory" || cell["parent_sha256"].asString().empty()) roots.insert(cell["cell"].asString());
    bool unresolvedGuard = false;
    if (e.contains("guards")) {
        if (!e["guards"].isArray()) c.add("envelope.schema", "guards is not an array");
        else
            for (std::size_t i = 0; i < e["guards"].size(); ++i) {
                const Json& g = e["guards"].asArray()[i];
                const std::string w = "guards[" + std::to_string(i) + "]";
                if (!c.exact(g, {"name", "cell", "scope", "applicability", "reason", "result"}, w)) continue;
                for (const char* k : {"name", "cell", "scope", "applicability", "reason", "result"}) c.str(g, k, w);
                const std::string app = g["applicability"].asString(), res = g["result"].asString(), cell = g["cell"].asString();
                if (!kGuardScopes.count(g["scope"].asString())) c.add("envelope.schema", w + ".scope is absolute or root_relative");
                if (!kApplicability.count(app)) {
                    c.add("envelope.guard_applicability", w + ".applicability is applied or inapplicable");
                    continue;
                }
                if (!cellIds.count(cell)) c.add("envelope.reconcile", w + " names cell " + cell + ", which is not an intended cell");
                if (app == "inapplicable" && (g["reason"].asString().empty() || !res.empty()))
                    c.add("envelope.guard_applicability", w + " is inapplicable: it needs a reason and has no result");
                if (app == "applied" && !kGuardResults.count(res)) c.add("envelope.schema", w + ".result is pass, fail or pending");
                if (app == "applied" && g["scope"].asString() == "root_relative" && roots.count(cell))
                    c.add("envelope.guard_self_root", w + " (" + g["name"].asString() + ") compares root cell " + cell +
                                                          " against itself; record it as inapplicable");
                if (app == "applied" && (res == "pending" || res == "fail")) unresolvedGuard = true;
            }
    }
    if (!c.problems.empty()) return c.problems;

    // Amendment 001 (R9-10/11): a success flag never hides missing controls, unresolved occurrences or a held first attempt.
    if (e["verdict"]["success"].asBool(false)) {
        std::vector<std::string> why;
        for (const auto& r : controlReasons(e)) why.push_back(r);
        if (anyPending(e)) why.push_back("an outcome is pending");
        if (unresolvedGuard) why.push_back("an applied guard is pending or failed");
        for (const auto& o : e["outcomes"].asArray()) {
            const std::string first = o["first_attempt"].asString();
            if (first == "held") why.push_back("cell " + o["cell"].asString() + " has a held first attempt");
            else if (o["attempt"].asInt() > 1 && first.empty()) why.push_back("cell " + o["cell"].asString() + " does not name its first attempt");
        }
        if (!why.empty()) {
            std::string text;
            for (const auto& x : why) text += (text.empty() ? "" : "; ") + x;
            c.add("envelope.success_unsupported", "success is not supported: " + text);
            return c.problems;
        }
    }

    // Values the writer derives: a hand edit of any of them, or of anything else, breaks the hash.
    if (e["envelope_sha256"].asString() != envelopeHash(e)) c.add("envelope.edited", "the content does not match envelope_sha256");
    const std::string state = anyPending(e) ? "open" : "complete";
    if (e["state"].asString() != state) c.add("envelope.edited", "state is " + e["state"].asString() + " but the outcomes say " + state);
    const auto reasons = controlReasons(e);
    std::set<std::string> listed;
    for (const auto& r : e["verdict"]["reasons"].asArray()) listed.insert(r.asString());
    for (const auto& r : reasons)
        if (!listed.count(r)) c.add("envelope.edited", "verdict.reasons lacks " + r);
    for (const auto& r : listed)
        if (r.rfind("controls.", 0) == 0 && std::find(reasons.begin(), reasons.end(), r) == reasons.end())
            c.add("envelope.edited", "verdict.reasons lists " + r + ", which the controls do not show");
    if (e["study_eligible"].asBool() != eligible(e, reasons)) c.add("envelope.edited", "study_eligible does not follow from the envelope");
    return c.problems;
}

std::vector<std::string> flags(const Json& e) { return controlReasons(e); }

std::vector<Problem> checkStudy(const Json& e) {
    auto problems = checkEnvelope(e);
    if (!problems.empty()) return problems;
    if (e["purpose"].asString() != "study") problems.push_back({"study.purpose", "the purpose is " + e["purpose"].asString() + ", not study"});
    if (!studyHashesValid(e)) problems.push_back({"study.unpinned", "a study needs protocol_sha256 and pin_lock_sha256"});
    if (e["label"]["dialect"].asString() == "unknown") problems.push_back({"study.label", "a study names its dialect"});
    for (const auto& r : controlReasons(e)) problems.push_back({"study.controls", "the controls show " + r});
    return problems;
}

Result<Json> completeDraft(const Json& draft, std::int64_t now) {
    using R = Result<Json>;
    if (!draft.isObject()) return R::fail("envelope.schema", "the draft is not a JSON object");
    for (const auto& [k, v] : draft.asObject()) {
        if (kFilledKeys.count(k)) return R::fail("envelope.override", "the draft sets " + k + ", which only the writer fills");
        if (!kDraftKeys.count(k) && !kOptionalKeys.count(k)) return R::fail("envelope.override", "the draft has the unknown field " + k);
    }
    Json e = draft;
    if (!e.contains("study")) e["study"] = Json();
    if (!e.contains("scope")) e["scope"] = Json::object();
    if (!e.contains("parameters")) e["parameters"] = Json::object();
    if (!e.contains("controls")) e["controls"] = Json::array();
    if (!e.contains("coverage")) e["coverage"] = Json(JsonObject{{"state", Json("none")}, {"receipt_sha256", Json("")}});
    e["schema"] = Json(kSchema);
    e["state"] = Json(anyPending(e) ? "open" : "complete");
    const auto reasons = controlReasons(e);
    if (e["verdict"].isObject() && e["verdict"]["reasons"].isArray()) {
        std::vector<std::string> all;
        for (const auto& r : e["verdict"]["reasons"].asArray())
            if (r.asString().rfind("controls.", 0) != 0) all.push_back(r.asString());
        all.insert(all.end(), reasons.begin(), reasons.end());
        JsonArray out;
        for (const auto& r : sortedUnique(all)) out.push_back(Json(r));
        e["verdict"]["reasons"] = Json(out);
    }
    e["study_eligible"] = Json(eligible(e, reasons));
    e["written_at"] = Json(now);
    e["envelope_sha256"] = Json(envelopeHash(e));
    if (auto problems = checkEnvelope(e); !problems.empty()) return R::fail(problems.front().code, problems.front().detail);
    return R(std::move(e));
}

Result<Json> pool(const std::vector<Json>& envelopes) {
    using R = Result<Json>;
    if (envelopes.empty()) return R::fail("envelope.schema", "no envelopes to pool");
    JsonArray hashes;
    std::int64_t cells = 0, delivered = 0;
    for (std::size_t i = 0; i < envelopes.size(); ++i) {
        const Json& e = envelopes[i];
        if (auto p = checkEnvelope(e); !p.empty()) return R::fail(p.front().code, "envelope " + std::to_string(i + 1) + ": " + p.front().detail);
        if (!(e["treatment"] == envelopes.front()["treatment"]))
            return R::fail("envelope.treatment_mixed", "arms of two treatment types (" + envelopes.front()["treatment"].asString() + ", " +
                                                           e["treatment"].asString() + ") are never pooled");
        if (!(e["label"] == envelopes.front()["label"])) return R::fail("envelope.label_mixed", "arms of two labels are never pooled");
        hashes.push_back(e["envelope_sha256"]);
        cells += static_cast<std::int64_t>(e["cells"].size());
        for (const auto& o : e["outcomes"].asArray())
            if (o["state"].asString() == "delivered") ++delivered;
    }
    return R(Json(JsonObject{{"treatment", envelopes.front()["treatment"]}, {"label", envelopes.front()["label"]},
                             {"envelopes", Json(hashes)}, {"cells", Json(cells)}, {"delivered", Json(delivered)}}));
}

Status writeEnvelope(const std::filesystem::path& dir, const Json& envelope) {
    if (auto p = checkEnvelope(envelope); !p.empty()) return Status::fail(p.front().code, p.front().detail);
    return platform::saveAtomic(dir / kFileName, envelope.dump(1) + "\n");
}

Result<Json> readEnvelope(const std::filesystem::path& file) {
    auto text = platform::readLimited(file, std::size_t{256} << 20);
    if (!text.ok()) return Result<Json>(text.error());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return Result<Json>::fail("envelope.schema", "the envelope is not JSON: " + j.error().message);
    return j;
}

Json thisBuild(const std::string& programSha) {
    const auto& b = mg::thisBuild();
    return Json(JsonObject{{"id", Json(b.engineVersion + "@" + b.sourceCommit)}, {"program_sha256", Json(programSha)}});
}

std::string programSha256(const std::filesystem::path& program) {
    std::error_code ec;
    if (program.empty()) return "unknown";
    std::filesystem::path p = program;  // argv[0] may name the program without its suffix
    if (!std::filesystem::is_regular_file(p, ec)) p += std::string(platform::kExecutableSuffix);
    if (!std::filesystem::is_regular_file(p, ec)) return "unknown";
    auto h = sha256File(pathToUtf8(p));
    return h.ok() ? h.value().first : "unknown";
}

}  // namespace mg::envelope
