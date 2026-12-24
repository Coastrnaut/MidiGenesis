// MG-757 (R6-218): `studio theory check|key|export-notes`, the headless reach of the theory checkers and the key module
// through the one studio command table (R6-061). Reader contract:
// docs/lab/engineering/rounds/round6/contracts/theory-checkers.md; spec specs/757-mg-757-studio-theory-cli/.
//  - theory check [--rules all|<id>,...]: the MG-742 definitions reading (vl.*) and metric reading (metric.voice.*)
//    and the MG-753 cadence checker (cad.type), each family exactly the product's canonical report filtered to the
//    selected rules, or the checker's refusal {error: {code, message}}; outcome findings | clean.
//  - theory key [--mode] [--profile] [--bass-weight]: the MG-736 key module's canonical result; outcome defined |
//    undefined. Option errors keep the module's codes (key.unknown_option, key.invalid_option; exit 2).
//  - theory export-notes [--passage-id ID] [--out FILE]: the song as the mg.theory.notes/1 note list plus not_carried.
// Read-only: nothing is written to the workspace. Calls the product library only (never the Python reference).
// Qt-free, offline: no provider, no network, no process launches.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/key_phrase.h"
#include "midigenesis/analysis/plan_fields.h"
#include "midigenesis/core/project.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/theory/voice_details.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/check_report.h"
#include "midigenesis/theory/cadence_audition.h"
#include "midigenesis/theory/checkers_cadence_v2.h"
#include "midigenesis/theory/checkers_harmony.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::studio {

namespace {

constexpr const char* kCheckSchema = "mg.studio.theory_check/1";
constexpr const char* kKeySchema = "mg.studio.theory_key/1";
constexpr const char* kCadenceRule = "cad.type";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

Json errorJson(const Error& e) {
    Json err = Json::object();
    err["code"] = e.code;
    err["message"] = e.message;
    Json j = Json::object();
    j["error"] = err;
    return j;
}

Result<Composition> songOf(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Composition>(snap.error());
    return snap->envelope.score;
}

// Every accepted rule id in the order: definitions reading, metric reading, cadence.
std::vector<std::string> allRuleIds() {
    std::vector<std::string> ids = theory::voiceRuleIds();
    for (const auto& id : theory::metricVoiceRuleIds()) ids.push_back(id);
    ids.push_back(kCadenceRule);
    return ids;
}

Result<std::vector<std::string>> selectedRules(const Json& p) {
    const std::vector<std::string> all = allRuleIds();
    const std::string text = p.isString() ? p.asString() : std::string("all");
    if (text == "all") return all;
    std::set<std::string> chosen;
    std::stringstream ss(text);
    for (std::string id; std::getline(ss, id, ',');) {
        if (std::find(all.begin(), all.end(), id) == all.end())
            return Result<std::vector<std::string>>::fail("studio.usage.rules", "unknown rule id '" + id + "'; give all or ids of the vl.*, metric.voice.* or cad.type rules");
        chosen.insert(id);
    }
    std::vector<std::string> out;  // canonical order, no duplicates
    for (const auto& id : all)
        if (chosen.count(id)) out.push_back(id);
    return out;
}

// ---------------- shared: the scored notes and the realisation (red-team M1) ----------------

// sha256 of every note of the song, track by track in track order, notes in onset order (stable): the same text in
// `theory check` and `theory export-notes`, so both name the notes they read.
std::string songNotesSha256(const Composition& c) {
    std::string text;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        std::vector<Note> ns = c.tracks[i].notes;
        std::stable_sort(ns.begin(), ns.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        text += "track " + std::to_string(i) + "\n";
        for (const auto& n : ns)
            text += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" +
                    std::to_string(n.velocity) + "\n";
    }
    return sha256Hex(text);
}

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && std::equal(tail.rbegin(), tail.rend(), s.rbegin(),
                                                 [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; });
}

// How the song's notes were realised. An MGL plan is compiled with the run's seed (default 1); the MGL compiler never
// humanises and applies no groove, so humanize is off and groove 0. A recorded input (SMF, project, workspace) is read
// as recorded: its seed and humanising are unknown.
Json realisationOf(const Invocation& inv) {
    Json r = Json::object();
    if (!inv.inputPath.empty() && endsWith(inv.inputPath, ".mgl")) {
        r["source"] = "mgl_plan";
        r["seed"] = Json(static_cast<std::int64_t>(inv.seed.value_or(1)));
        r["humanize"] = "off";
        r["groove"] = Json(static_cast<std::int64_t>(0));
    } else {
        r["source"] = inv.inputPath.empty() ? "workspace" : "recorded";
        r["seed"] = Json();
        r["humanize"] = "unknown";
        r["groove"] = Json();
    }
    return r;
}

// --humanize off: the caller requires the unhumanised realisation. Only an MGL plan can guarantee it.
Result<bool> checkHumanize(const Invocation& inv, const Json& realisation) {
    if (!inv.params["humanize"].isString()) return true;
    if (inv.params["humanize"].asString() != "off")
        return Result<bool>::fail("studio.usage.humanize", "--humanize takes only off (the unhumanised realisation)");
    if (realisation["humanize"].asString() != "off")
        return Result<bool>::fail("studio.theory.realisation_unknown",
                                  "--humanize off needs an MGL plan input: a recorded song's humanising is unknown");
    return true;
}

// ---------------- theory check ----------------

Json notApplicableFamily(const std::string& reason) {
    Json na = Json::object();
    na["reason"] = reason;
    Json j = Json::object();
    j["not_applicable"] = na;
    return j;
}

// Per-rule outcome of the definitions reading: findings, not_applicable (a rule-level entry: the rule did not run on
// this input) or clean.
std::string voiceRuleOutcome(const theory::VoiceCheckReport& r, const std::string& id) {
    for (const auto& f : r.findings)
        if (f.ruleId == id) return "findings";
    for (const auto& na : r.notApplicable)
        if (na.ruleId == id && !na.tick) return "not_applicable";
    return "clean";
}

// The family outcome from its rule outcomes: findings if any, else clean if any rule ran clean, else not_applicable.
std::string familyOutcome(const std::vector<std::string>& ruleOutcomes) {
    bool clean = false;
    for (const auto& o : ruleOutcomes) {
        if (o == "findings") return "findings";
        if (o == "clean") clean = true;
    }
    return clean ? "clean" : "not_applicable";
}

// Overall outcome (red-team M2): findings > refused > classified > clean > not_applicable (every family n/a).
std::string overallOutcome(const std::vector<std::string>& familyOutcomes) {
    for (const char* o : {"findings", "refused", "classified", "clean"})
        if (std::find(familyOutcomes.begin(), familyOutcomes.end(), o) != familyOutcomes.end()) return o;
    return "not_applicable";
}

Result<Json> readNoteList(const std::string& path) {
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text.ok()) return Result<Json>::fail("studio.io.notes", "cannot read the note list: " + text.error().message);
    auto j = Json::parse(text.value());
    if (!j.ok()) return Result<Json>::fail("studio.parse.notes", "the note list is not valid JSON: " + j.error().message);
    return j.value();
}

// MG-2700: the style of --details, or nothing without --details. Wrong combinations are usage errors.
Result<std::optional<theory::VoiceStyle>> detailsStyle(const Invocation& inv, bool fromNotes) {
    using R = Result<std::optional<theory::VoiceStyle>>;
    const Json& style = inv.params["style"];
    if (!inv.params["details"].asBool()) {
        if (style.isString()) return R::fail("studio.usage.details", "--style applies to --details only");
        return R(std::optional<theory::VoiceStyle>());
    }
    if (fromNotes) return R::fail("studio.usage.details", "--details reads a song, not a note list");
    if (!style.isString()) return R(std::optional<theory::VoiceStyle>(theory::VoiceStyle::None));
    const auto known = theory::voiceStyleFromName(style.asString());
    if (!known) return R::fail("studio.usage.details", "unknown style '" + style.asString() + "'; use none or power_chords");
    return R(known);
}

Result<Json> cmdTheoryCheck(Invocation& inv) {
    auto rules = selectedRules(inv.params["rules"]);
    if (!rules.ok()) return Result<Json>(rules.error());
    const bool fromNotes = inv.params["notes"].isString();
    const bool hasSong = !inv.inputPath.empty() || !inv.projectDir.empty();
    if (fromNotes && hasSong)
        return Result<Json>::fail("studio.usage.input", "give either --notes FILE or a song (--input or --project), not both");
    if (!fromNotes && !hasSong)
        return Result<Json>::fail("studio.usage.input", "give a song (--input FILE or --project DIR) or --notes FILE");
    const auto details = detailsStyle(inv, fromNotes);
    if (!details.ok()) return Result<Json>(details.error());
    const Json realisation = fromNotes ? Json() : realisationOf(inv);
    if (!fromNotes) {
        auto h = checkHumanize(inv, realisation);
        if (!h.ok()) return Result<Json>(h.error());
    } else if (inv.params["humanize"].isString()) {
        return Result<Json>::fail("studio.usage.humanize", "--humanize applies to a song input, not to --notes");
    }

    std::vector<std::string> vl, metric;
    bool cadence = false;
    for (const auto& id : rules.value()) {
        if (id == kCadenceRule) cadence = true;
        else if (id.rfind("metric.voice.", 0) == 0) metric.push_back(id);
        else vl.push_back(id);
    }
    // MG-2710: cadence options; each needs cad.type, and --preprocessing needs --cadence-definitions 2.
    const Json& defsParam = inv.params["cadence_definitions"];
    const std::string defs = defsParam.isNull() ? std::string("1") : defsParam.isString() ? defsParam.asString() : std::to_string(defsParam.asInt());
    const std::string pre = inv.params["preprocessing"].asString("");
    const std::string sep = inv.params["voice_separation"].asString("none");
    const bool audition = inv.params["audition"].asBool(false);
    const bool cadenceOptions = !defsParam.isNull() || !pre.empty() || !inv.params["voice_separation"].isNull() || audition;
    if (cadenceOptions && !cadence)
        return Result<Json>::fail("studio.usage.cadence_options", "--cadence-definitions, --preprocessing, --voice-separation and --audition need the cad.type rule");
    if (defs != "1" && defs != "2") return Result<Json>::fail("studio.usage.cadence_options", "--cadence-definitions takes 1 or 2");
    if (!pre.empty() && pre != "pre/1") return Result<Json>::fail("studio.usage.cadence_options", "--preprocessing takes pre/1");
    if (!pre.empty() && defs != "2") return Result<Json>::fail("studio.usage.cadence_options", "--preprocessing needs --cadence-definitions 2");
    if (sep != "none" && sep != theory::kVoiceSeparationSep1) return Result<Json>::fail("studio.usage.cadence_options", "--voice-separation takes none or sep/1");

    Json families = Json::object();
    Json ruleOutcomes = Json::object();
    Json familyOutcomes = Json::object();
    std::vector<std::string> outcomes;
    auto setRules = [&](const std::vector<std::string>& ids, const std::string& o) {
        for (const auto& id : ids) ruleOutcomes[id] = o;
    };
    auto setFamily = [&](const char* name, const std::string& o) {
        familyOutcomes[name] = o;
        outcomes.push_back(o);
    };

    Json notesSha;
    Json noteListSha;
    Composition c;
    std::optional<Result<theory::VoicedPassage>> passage;
    if (fromNotes) {
        auto nl = readNoteList(inv.params["notes"].asString());
        if (!nl.ok()) return Result<Json>(nl.error());
        noteListSha = sha256Hex(nl->dump());
        if (nl.value()["notes_sha256"].isString()) notesSha = nl.value()["notes_sha256"];
        passage = theory::voicedPassageFromNotes(nl.value());
    } else {
        auto song = songOf(inv);
        if (!song.ok()) return Result<Json>(song.error());
        c = std::move(song).take();
        notesSha = songNotesSha256(c);
        if (!vl.empty()) passage = theory::voicedPassageFromComposition(c);
    }

    if (!vl.empty()) {
        if (!passage->ok()) {
            families["voice"] = errorJson(passage->error());
            setRules(vl, "refused");
            setFamily("voice", "refused");
        } else {
            theory::VoiceCheckOptions o;
            o.rules = vl;
            auto report = theory::checkVoiceLeading(passage->value(), o);
            if (!report.ok()) {
                families["voice"] = errorJson(report.error());
                setRules(vl, "refused");
                setFamily("voice", "refused");
            } else {
                std::vector<std::string> ro;
                for (const auto& id : vl) {
                    ro.push_back(voiceRuleOutcome(report.value(), id));
                    ruleOutcomes[id] = ro.back();
                }
                families["voice"] = theory::reportToJson(report.value());
                setFamily("voice", familyOutcome(ro));
            }
        }
    }
    if (!metric.empty()) {
        if (fromNotes) {
            families["metric"] = notApplicableFamily("notes_input");  // the metric reading reads a song, not a note list
            setRules(metric, "not_applicable");
            setFamily("metric", "not_applicable");
        } else {
            theory::MetricReport r = theory::checkVoiceLeadingMetric(c);
            const std::set<std::string> keep(metric.begin(), metric.end());
            r.findings.erase(std::remove_if(r.findings.begin(), r.findings.end(), [&](const theory::MetricFinding& f) { return !keep.count(f.ruleId); }),
                             r.findings.end());
            // MG-4190: counted places (counted by the formula, not reported) follow the same rule selection
            r.counted.erase(std::remove_if(r.counted.begin(), r.counted.end(), [&](const theory::CountedPlace& cp) { return !keep.count(cp.finding.ruleId); }),
                            r.counted.end());
            std::vector<std::string> ro;
            for (const auto& id : metric) {
                const bool hit = std::any_of(r.findings.begin(), r.findings.end(), [&](const theory::MetricFinding& f) { return f.ruleId == id; });
                ro.push_back(hit ? "findings" : "clean");
                ruleOutcomes[id] = ro.back();
            }
            families["metric"] = theory::reportToJson(r);
            setFamily("metric", familyOutcome(ro));
        }
    }
    if (cadence) {
        std::vector<std::string> one = {kCadenceRule};
        if (fromNotes) {
            families["cadence"] = notApplicableFamily("notes_input");  // the cadence checker reads a song
            setRules(one, "not_applicable");
            setFamily("cadence", "not_applicable");
        } else {
            theory::CadenceOptions base;
            if (sep == theory::kVoiceSeparationSep1) base.voiceSeparation = theory::VoiceSeparation::Sep1;  // MG-2710 (MG-890)
            Result<theory::CadenceResult> r = Result<theory::CadenceResult>::fail("studio.theory.cadence", "not run");
            Json family;
            if (defs == "2") {  // MG-2710: the MG-877 entry point; an MGL plan is a score, a recorded song is performed
                theory::CadenceV2Options o2;
                o2.base = base;
                o2.input = realisation["source"].asString() == "mgl_plan" ? theory::CheckInput::Score : theory::CheckInput::Performed;
                o2.preprocessing = pre;
                auto v2 = theory::checkCadencesDefinitionsV2(c, o2);
                if (v2.ok()) {
                    family = theory::toJson(v2.value());
                    r = Result<theory::CadenceResult>(v2->result);
                } else {
                    r = Result<theory::CadenceResult>(v2.error());
                }
            } else {
                r = theory::checkCadences(c, base);
                if (r.ok()) family = theory::toJson(r.value());
            }
            if (!r.ok()) {
                families["cadence"] = errorJson(r.error());
                setRules(one, "refused");
                setFamily("cadence", "refused");
            } else {
                // A cadence finding is a classification (PAC .. none), not a rule violation: outcome classified.
                const bool any = !r->realised.findings.empty() || !r->chordMap.findings.empty();
                const std::string o = any ? "classified" : "not_applicable";
                if (audition) family["cadence_audition"] = theory::toJson(theory::auditionCadences(r.value(), c));  // MG-2710
                families["cadence"] = family;
                setRules(one, o);
                setFamily("cadence", o);
            }
        }
    }

    Json ids = Json::array();
    for (const auto& id : rules.value()) ids.push(id);
    Json j = Json::object();
    j["schema"] = kCheckSchema;
    j["rules"] = ids;
    j["families"] = families;
    j["family_outcomes"] = familyOutcomes;
    j["rule_outcomes"] = ruleOutcomes;
    j["outcome"] = overallOutcome(outcomes);
    j["input"] = fromNotes ? "notes" : "song";
    // optional fields are omitted, not null, when they do not apply (the catalog schema subset has no type unions)
    if (notesSha.isString()) j["notes_sha256"] = notesSha;
    if (noteListSha.isString()) j["note_list_sha256"] = noteListSha;
    if (realisation.isObject()) j["realisation"] = realisation;
    if (details.value()) {
        const auto report = theory::voiceDetails(c, *details.value());
        j["details"] = report.ok() ? theory::voiceDetailsJson(report.value()) : errorJson(report.error());
    }
    // MG-2994: the readable report, read from the result above (nothing re-measured); only when asked.
    if (inv.params["report"].asBool()) j["report"] = theory::checkReport(j, fromNotes ? nullptr : &c);
    return j;
}

// MG-928: `theory key --batch --inputs LIST --estimator kk|temperley`: every listed file is estimated by the single
// `theory key --input FILE` command run in process with the same options, so a row is that call's result. The as
// profile stays refused (MG-876) before any input is read; the reference key finder (theory_reference/) is not used.
constexpr const char* kKeyBatchSchema = "mg.studio.theory_key_batch/1";
constexpr std::size_t kKeyBatchMax = 10000;

Result<Json> cmdTheoryKeyBatch(Invocation& inv) {
    using R = Result<Json>;
    if (!inv.inputPath.empty() || !inv.projectDir.empty())
        return R::fail("studio.usage.key_batch", "--batch reads its files from --inputs; do not give --input or --project");
    if (inv.params["profile"].isString()) return R::fail("studio.usage.key_batch", "with --batch the profile is --estimator kk | temperley");
    if (!inv.params["estimator"].isString()) return R::fail("studio.usage.key_batch", "--batch needs --estimator kk | temperley");
    const std::string est = inv.params["estimator"].asString();
    if (est == "as") return R::fail("key.unknown_option", "the as profile is not verified (MG-876) and is refused");
    if (est != "kk" && est != "temperley") return R::fail("key.unknown_option", "unknown estimator '" + est + "'; give kk or temperley");
    if (!inv.params["inputs"].isString()) return R::fail("studio.usage.key_batch", "--batch needs --inputs LIST.json");
    const std::string listPath = inv.params["inputs"].asString();
    auto text = readText(listPath, 64u * 1024u * 1024u);
    if (!text.ok()) return R::fail("studio.io.key_batch", "cannot read the input list: " + text.error().message);
    auto list = Json::parse(text.value());
    if (!list.ok()) return R::fail("studio.parse.key_batch", "the input list is not JSON: " + list.error().message);
    const Json& inputs = list.value()["inputs"];
    if (!inputs.isArray() || inputs.size() == 0 || inputs.size() > kKeyBatchMax)
        return R::fail("studio.usage.key_batch", "the input list needs 1 to 10000 entries under \"inputs\"");
    std::set<std::string> ids;
    for (const auto& e : inputs.asArray()) {
        if (!e["id"].isString() || e["id"].asString().empty() || e["id"].asString().size() > 128 || !e["file"].isString() ||
            e["file"].asString().empty())
            return R::fail("studio.parse.key_batch", "each input needs an id (1..128 characters) and a file");
        if (!ids.insert(e["id"].asString()).second) return R::fail("studio.parse.key_batch", "duplicate input id '" + e["id"].asString() + "'");
        if (!e["acceptable"].isNull() && !e["acceptable"].isArray()) return R::fail("studio.parse.key_batch", "acceptable must be a list");
    }
    const std::string mode = inv.params["mode"].isString() ? inv.params["mode"].asString() : std::string("shipped");
    Json opts = Json::object();
    opts["mode"] = mode;
    opts["profile"] = est;
    if (inv.params["bass_weight"].isString()) opts["bass_weight"] = inv.params["bass_weight"].asString();
    const std::filesystem::path base = std::filesystem::path(listPath).parent_path();
    const Registry& registry = inv.registry ? *inv.registry : builtinRegistry();
    Host host = inv.host ? *inv.host : Host{};
    Json rows = Json::array();
    std::int64_t defined = 0, undefined = 0, errors = 0, hits = 0, misses = 0;
    for (const auto& e : inputs.asArray()) {
        std::filesystem::path f(e["file"].asString());
        if (f.is_relative()) f = base / f;
        std::vector<std::string> args = {"studio", "theory", "key", "--input", f.string(), "--mode", mode, "--profile", est};
        if (inv.params["bass_weight"].isString()) {
            args.push_back("--bass-weight");
            args.push_back(inv.params["bass_weight"].asString());
        }
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = run(args, host, out, err, in, registry);
        Json row = Json::object();
        row["id"] = e["id"].asString();
        row["file"] = std::filesystem::path(e["file"].asString()).filename().string();
        row["exit"] = Json(static_cast<std::int64_t>(code));
        auto env = Json::parse(out.str());
        const Json result = env.ok() ? env.value()["result"] : Json();
        if (code == 0 && result.isObject() && result["key"].isObject()) {
            const Json& k = result["key"];
            row["outcome"] = result["outcome"];
            row["key"] = k["key"];
            row["tied"] = k["tied"];
            row["tied_keys"] = k["tied_keys"];
            row["error"] = Json();
            if (result["outcome"].asString() == "defined") ++defined;
            else ++undefined;
            if (e["acceptable"].isArray()) {
                const bool hit = analysis::planfields::acceptableHit(k["key"], k["tied_keys"], k["tied"].asBool(), e["acceptable"]);
                row["acceptable_hit"] = hit;
                ++(hit ? hits : misses);
            } else {
                row["acceptable_hit"] = Json();
            }
        } else {
            Json er = Json::object();
            er["code"] = env.ok() && env.value()["error"]["code"].isString() ? env.value()["error"]["code"] : Json("studio.io.key_batch");
            std::string msg = env.ok() && env.value()["error"]["message"].isString() ? env.value()["error"]["message"].asString() : std::string("no envelope");
            // No host path in a row: the single call's message names the file by its full path; keep the base name.
            for (const std::string& full : {f.string(), f.generic_string(), f.make_preferred().string()}) {
                for (std::size_t at; !full.empty() && (at = msg.find(full)) != std::string::npos;)
                    msg.replace(at, full.size(), row["file"].asString());
            }
            er["message"] = msg;
            row["outcome"] = "error";
            row["key"] = Json();
            row["tied"] = false;
            row["tied_keys"] = Json::array();
            row["acceptable_hit"] = Json();
            row["error"] = er;
            ++errors;
        }
        rows.push(row);
    }
    Json counts = Json::object();
    counts["inputs"] = Json(static_cast<std::int64_t>(inputs.size()));
    counts["defined"] = Json(defined);
    counts["undefined"] = Json(undefined);
    counts["error"] = Json(errors);
    counts["hits"] = Json(hits);
    counts["misses"] = Json(misses);
    Json j = Json::object();
    j["schema"] = kKeyBatchSchema;
    j["estimator"] = est;
    j["options"] = opts;
    j["rows"] = rows;
    j["counts"] = counts;
    j["outcome"] = "scored";
    return j;
}

// MG-2696: "5-8" or "5", bars from 1.
struct BarRange {
    int first = 0, last = 0;
};

std::optional<int> barNumber(const std::string& text) {
    if (text.empty() || text.size() > 6) return std::nullopt;
    for (char c : text)
        if (c < '0' || c > '9') return std::nullopt;
    return std::stoi(text);
}

Result<BarRange> barRange(const std::string& text, int songBars) {
    const std::size_t dash = text.find('-');
    const auto first = barNumber(text.substr(0, dash));
    const auto last = dash == std::string::npos ? first : barNumber(text.substr(dash + 1));
    if (!first || !last || *first < 1 || *last < *first || *last > songBars)
        return Result<BarRange>::fail("studio.usage.bars", "--bars must be a bar or a range such as 5-8; this song has bars 1-" + std::to_string(songBars) + " (got '" + text + "')");
    return BarRange{*first, *last};
}

// Adds the phrase of --bars or the rows of --sections to the result of `theory key`.
Status addKeyEvidence(const Invocation& inv, const Composition& song, const analysis::KeyOptions& options, Json& result) {
    if (inv.params["bars"].isString()) {
        const auto range = barRange(inv.params["bars"].asString(), song.totalBars());
        if (!range.ok()) return Status(range.error());
        const auto phrase = analysis::keyOfBars(song, range->first - 1, range->last - range->first + 1, options);
        if (!phrase.ok()) return Status(phrase.error());
        result["phrase"] = analysis::keyPhraseJson(phrase.value());
    }
    if (inv.params["sections"].asBool()) {
        const auto sections = analysis::keyOfSections(song, options);
        if (!sections.ok()) return Status(sections.error());
        result["sections"] = analysis::sectionKeysJson(sections.value());
    }
    return okStatus();
}

Result<Json> cmdTheoryKey(Invocation& inv) {
    const bool bars = inv.params["bars"].isString(), sections = inv.params["sections"].asBool();
    if ((bars && sections) || ((bars || sections) && inv.params["batch"].asBool()))
        return Result<Json>::fail("studio.usage.bars", "give one of --bars, --sections and --batch");
    if (inv.params["batch"].asBool()) return cmdTheoryKeyBatch(inv);
    // MG-928: the row is song-optional for --batch; without --batch a song is still required (unchanged message).
    if (inv.inputPath.empty() && inv.projectDir.empty())
        return Result<Json>::fail("studio.usage.song", "give --project DIR or --input FILE");
    Json opts = Json::object();
    if (inv.params["mode"].isString()) opts["mode"] = inv.params["mode"].asString();
    if (inv.params["profile"].isString()) opts["profile"] = inv.params["profile"].asString();
    if (inv.params["bass_weight"].isString()) {
        const std::string s = inv.params["bass_weight"].asString();
        char* end = nullptr;
        const double w = s.empty() ? 0.0 : std::strtod(s.c_str(), &end);
        if (s.empty() || end != s.c_str() + s.size() || !std::isfinite(w))
            return Result<Json>::fail("key.invalid_option", "bass_weight must be a finite number greater than 0 (got '" + s + "')");
        opts["bass_weight"] = w;
    }
    auto o = analysis::keyOptionsFromJson(opts);
    if (!o.ok()) return Result<Json>(o.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    auto r = analysis::estimateKeyWith(song.value(), o.value());
    if (!r.ok()) return Result<Json>(r.error());
    Json j = Json::object();
    j["schema"] = kKeySchema;
    j["options"] = opts;
    j["key"] = analysis::toJson(r.value());
    j["outcome"] = r->defined ? "defined" : "undefined";
    if (const Status added = addKeyEvidence(inv, song.value(), o.value(), j); !added.ok()) return Result<Json>(added.error());
    return j;
}

// mg.theory.notes/1 from what the product adapter scores (red-team B1, B2): voicedPassageFromComposition gives the
// voices in the product's order (median pitch, highest first; drum and percussion roles excluded), the instrument
// ranges, the recomputed romans and sevenths and the key per tick; phrase ends are the chord-map cadence checker's
// section-derived phrase ends. What the reference cannot take is named in not_carried, and reference.outcome says
// whether the reference will run on the list or refuse it (and why). Plain JSON, canonical bytes (sorted keys).
Json noteList(const Composition& c, const std::string& passageId, const Json& realisation) {
    Json notCarried = Json::array();
    std::vector<std::string> refusedBecause;
    auto refuse = [&](const std::string& why) {
        refusedBecause.push_back(why);
        notCarried.push(why);
    };

    Json voices = Json::array();
    Json chords = Json::array();
    Json phraseEnds = Json::array();
    Json key;
    Json productVoice = Json::object();
    Tick lastEnd = 0;
    auto passage = theory::voicedPassageFromComposition(c);
    if (!passage.ok()) {
        productVoice["status"] = "refused";
        productVoice["detail"] = passage.error().code;
        refuse("adapter_refused");
    } else {
        const theory::VoicedPassage& p = passage.value();
        int rank = 0;
        for (const auto& v : p.voices) {
            const auto& t = c.tracks[static_cast<std::size_t>(v.track)];
            const auto res = theory::instrumentInSong(c, t.role, t.program);  // MG-3547
            Json notes = Json::array();
            bool mono = true;
            for (std::size_t k = 0; k < v.notes.size(); ++k) {
                const auto& n = v.notes[k];
                if (k > 0 && n.onset < v.notes[k - 1].end()) mono = false;
                Json nj = Json::object();
                nj["tick"] = Json(static_cast<std::int64_t>(n.onset));
                nj["dur"] = Json(static_cast<std::int64_t>(n.duration));
                nj["pitch"] = Json(static_cast<std::int64_t>(n.pitch));
                notes.push(nj);
                lastEnd = std::max(lastEnd, n.end());
                if (n.duration <= 0) refuse("zero_length_note:" + v.name);
            }
            if (!mono) refuse("voice_not_monophonic:" + v.name);
            Json range = Json::array();
            range.push(Json(static_cast<std::int64_t>(v.low)));
            range.push(Json(static_cast<std::int64_t>(v.high)));
            Json vj = Json::object();
            vj["name"] = v.name;
            vj["rank"] = Json(static_cast<std::int64_t>(rank++));
            vj["profile"] = res.profile ? res.profile->name : std::string("full_midi_range");
            vj["range"] = range;
            vj["track"] = Json(static_cast<std::int64_t>(v.track));
            vj["notes"] = notes;
            voices.push(vj);
        }
        // key: one key for the whole passage, else refused (the note list holds one key)
        if (p.keys.size() > 1) {
            refuse("key_change");
        } else if (p.keys.empty() || !p.keys.front().key) {
            notCarried.push(c.keyDeclared ? "key_mode_not_major_minor" : "key");
        } else {
            Json k = Json::object();
            k["tonic_pc"] = Json(static_cast<std::int64_t>(p.keys.front().key->tonic));
            k["mode"] = p.keys.front().key->minor ? "minor" : "major";
            key = k;
        }
        // chords: the adapter's spans (romans recomputed; overlapping events dropped by the adapter)
        std::vector<ChordEvent> cs = c.chords;
        std::stable_sort(cs.begin(), cs.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
        int unknownRomans = 0;
        std::set<Tick> onsets;
        for (const auto& s : p.chords) {
            const ChordEvent* ev = nullptr;
            for (const auto& e : cs)
                if (e.start == s.tick) {
                    ev = &e;
                    break;
                }
            // pitch classes upward from the root (the fixtures' order: root, third, fifth, seventh)
            std::vector<int> up(s.pcs.begin(), s.pcs.end());
            std::sort(up.begin(), up.end(), [&](int x, int y) { return ((x - s.rootPc) % 12 + 12) % 12 < ((y - s.rootPc) % 12 + 12) % 12; });
            Json pcs = Json::array();
            for (int pc : up) pcs.push(Json(static_cast<std::int64_t>(pc)));
            Json cj = Json::object();
            cj["tick"] = Json(static_cast<std::int64_t>(s.tick));
            cj["dur"] = Json(static_cast<std::int64_t>(s.duration));
            cj["roman"] = s.roman;
            cj["symbol"] = ev ? ev->symbol : std::string();
            cj["root_pc"] = Json(static_cast<std::int64_t>(s.rootPc));
            cj["pcs"] = pcs;
            cj["bass_pc"] = Json(static_cast<std::int64_t>(ev && ev->bass >= 0 ? ((ev->bass % 12) + 12) % 12 : s.rootPc));
            cj["seventh_pc"] = s.seventhPc ? Json(static_cast<std::int64_t>(*s.seventhPc)) : Json();
            chords.push(cj);
            onsets.insert(s.tick);
            if (s.roman.empty()) ++unknownRomans;
        }
        if (p.chords.empty()) notCarried.push("chords");
        if (p.chords.size() < c.chords.size()) notCarried.push("overlapping_chords_dropped");
        if (unknownRomans > 0) notCarried.push("roman_unknown:" + std::to_string(unknownRomans));
        // phrase ends: the product's chord-map cadence reading derives them from the sections
        if (!p.chords.empty()) {
            const auto cm = theory::checkCadencesChordMap(c);
            std::set<Tick> ends;
            int off = 0;
            for (Tick t : cm.phraseEnds) {
                if (onsets.count(t)) ends.insert(t);
                else ++off;
            }
            for (Tick t : ends) phraseEnds.push(Json(static_cast<std::int64_t>(t)));
            if (off > 0) notCarried.push("phrase_end_not_chord_onset:" + std::to_string(off));
        }
        if (phraseEnds.size() == 0) notCarried.push("phrase_ends");
        // the product's own scope for the voice family
        theory::VoiceCheckOptions all;
        auto rep = theory::checkVoiceLeading(p, all);
        if (!rep.ok()) {
            productVoice["status"] = "refused";
            productVoice["detail"] = rep.error().code;
        } else {
            std::string cause;
            for (const auto& na : rep->notApplicable)
                if (na.reason == "input_out_of_scope") cause = na.cause;
            productVoice["status"] = cause.empty() ? "in_scope" : "out_of_scope";
            productVoice["detail"] = cause;
            // the product leaves out-of-scope input unscored (all rules but vl.range); the reference v1 may score it:
            // named so an analysis keeps those cases apart (red-team B2 table, off-grid row)
            if (!cause.empty()) notCarried.push("product_out_of_scope:" + cause);
        }
    }
    // metre and resolution: the reference takes 4/4 at 480 PPQ only
    const MeterChange m = c.timeMap.meterAtBar(0);
    bool not44 = false;
    for (const auto& mc : c.timeMap.meters())
        if (mc.numerator != 4 || mc.denominator != 4) not44 = true;
    if (not44) refuse("meter_not_4_4");
    if (c.timeMap.meters().size() > 1) notCarried.push("meter_change");
    if (c.timeMap.ppq() != 480) refuse("ppq_not_480");
    Json meter = Json::array();
    meter.push(Json(static_cast<std::int64_t>(m.numerator)));
    meter.push(Json(static_cast<std::int64_t>(m.denominator)));
    notCarried.push("velocity");
    notCarried.push("drum_and_percussion_tracks");

    Json reference = Json::object();
    reference["outcome"] = refusedBecause.empty() ? "runs" : "refused";
    Json because = Json::array();
    for (const auto& b : refusedBecause) because.push(b);
    reference["refused_because"] = because;

    Json j = Json::object();
    j["schema"] = "mg.theory.notes/1";
    j["passage_id"] = passageId;
    j["ppq"] = Json(static_cast<std::int64_t>(c.timeMap.ppq()));
    j["meter"] = meter;
    // bars from the time map (red-team m2: right after a pickup or a metre change)
    j["bars"] = Json(static_cast<std::int64_t>(lastEnd > 0 ? c.timeMap.tickToBar(lastEnd - 1).bar + 1 : 0));
    j["voices"] = voices;
    j["voice_order"] = "median_pitch";  // the product adapter's order (voicedPassageFromComposition)
    j["chords"] = chords;
    j["phrase_ends"] = phraseEnds;
    j["key"] = key;
    j["not_carried"] = notCarried;
    j["reference"] = reference;
    j["product_voice_scope"] = productVoice;
    j["notes_sha256"] = songNotesSha256(c);
    j["realisation"] = realisation;
    j["checker_version"] = std::string("theory definitions sha256 ") + theory::kTheoryDefinitionsSha256 + "; cadence theory v1 (MG-753)";
    return j;
}

Result<Json> cmdTheoryExportNotes(Invocation& inv) {
    const Json realisation = realisationOf(inv);
    auto h = checkHumanize(inv, realisation);
    if (!h.ok()) return Result<Json>(h.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    const std::string id = inv.params["passage_id"].isString() ? inv.params["passage_id"].asString() : song->title;
    Json notes = noteList(song.value(), id, realisation);
    Json j = Json::object();
    j["notes"] = notes;
    j["notes_sha256"] = notes["notes_sha256"];
    j["realisation"] = realisation;
    if (inv.params["out"].isString()) {
        auto written = inv.writeOutput(inv.params["out"].asString(), notes.dump() + "\n", "json");
        if (!written.ok()) return Result<Json>(written.error());
        j["output"] = written.value();
    }
    return j;
}

// ---------------- catalog ----------------
CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is checked (--project)"},
        "rules": {"type": "string", "minLength": 1, "maxLength": 4096,
                  "description": "all (default) or comma-separated rule ids: the eight vl.* ids, the six metric.voice.* ids, cad.type"},
        "notes": {"type": "string", "minLength": 1, "maxLength": 4096,
                  "description": "check a mg.theory.notes/1 note list file instead of a song (declared voices, ranges, key, chords, phrase ends); the vl.* rules run, metric.voice.* and cad.type are not_applicable"},
        "humanize": {"type": "string", "enum": ["off"], "description": "require the unhumanised realisation (an MGL plan input); a recorded input is refused"},
        "details": {"type": "boolean", "description": "adds the details view of a song: lines inside polyphonic parts, intended parallels, part pairs, leading tones by key"},
        "report": {"type": "boolean", "description": "adds the readable report: per finding its convention, scope, definitions version and hash, and located notes; one line per selected rule with its outcome and not-applicable reasons (MG-2994)"},
        "style": {"type": "string", "enum": ["none", "power_chords"], "description": "with --details: power_chords lists the parallels between one part's power chords as intended, apart from the findings (default none)"},
        "cadence_definitions": {"type": "string", "enum": ["1", "2"], "description": "MG-2710, with cad.type: 1 (default) the MG-753 cadence checker, 2 the theory-definitions version 2 entry point (an MGL plan is read as a score, a recorded song as performed)"},
        "preprocessing": {"type": "string", "enum": ["pre/1"], "description": "MG-2710, with --cadence-definitions 2: snap a performed song's pitched notes with pre/1 first (a performed song without it is refused with theory.preprocessing_missing)"},
        "voice_separation": {"type": "string", "enum": ["none", "sep/1"], "description": "MG-2710, with cad.type: sep/1 reads each polyphonic part as its monophonic lines (MG-890; default none)"},
        "audition": {"type": "boolean", "description": "MG-2710, with cad.type: add families.cadence.cadence_audition (mg.theory.cadence_audition/1): per phrase end both modes' subtypes, agreement, the source of a disagreement, the realised spans' coverage and closure"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rules", "families", "family_outcomes", "rule_outcomes", "outcome", "input"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_check/1"]},
        "rules": {"type": "array", "items": {"type": "string"}},
        "families": {"type": "object", "description": "voice (mg.theory.voice_report/1), metric (mg.theory.metric_report/1), cadence (both cadence modes; MG-2710: definitions_version 2 and its fields with --cadence-definitions 2, cadence_audition with --audition); a family is {error: {code, message}} when its checker refuses and {not_applicable: {reason}} when it cannot read the input; families with no selected rule are omitted"},
        "family_outcomes": {"type": "object", "description": "per family: findings | clean | refused | not_applicable | classified (cadence)"},
        "rule_outcomes": {"type": "object", "description": "per selected rule id: findings | clean | refused | not_applicable | classified (cad.type)"},
        "outcome": {"type": "string", "enum": ["findings", "refused", "classified", "clean", "not_applicable"], "description": "findings if any family has findings, else refused if any family refused, else classified, else clean, else not_applicable (every family n/a)"},
        "input": {"type": "string", "enum": ["song", "notes"]},
        "notes_sha256": {"type": "string", "description": "sha256 of the song's notes (the same value theory export-notes reports); with --notes the note list's own notes_sha256 when it has one (else omitted)"},
        "note_list_sha256": {"type": "string", "description": "only with --notes: sha256 of the parsed note list (canonical JSON)"},
        "realisation": {"type": "object", "description": "song input only: source (mgl_plan | recorded | workspace), seed, humanize (off | unknown), groove"},
        "report": {"type": "object", "description": "only with --report: mg.theory.check_report/1 (entries, rules, refusals); every other field is unchanged (MG-2994)"},
        "details": {"type": "object", "description": "only with --details: mg.theory.voice_details/1 (split_parts, voice, intended, pairs, leading_tone), or {error} when the song cannot be read as voices; the outcome does not depend on it"}}})json");
    c.outcomes = {"findings", "refused", "classified", "clean", "not_applicable"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "check", "--input", "{song}", "--rules", "all", "--json"}, 0,
                   "every theory checker's report for the song (voice, metric, cadence)"},
                  {{"studio", "theory", "check", "--input", "{song}", "--rules", "vl.parallel_fifths,cad.type", "--json"}, 0,
                   "only the parallel-fifths rule and the cadence checker"},
                  {{"studio", "theory", "check", "--input", "{song}", "--details", "--style", "power_chords", "--json"}, 0,
                   "the reports and the details view; parallels between one part's power chords are listed as intended"},
                  {{"studio", "theory", "check", "--input", "{song}", "--rules", "vl.no_such_rule", "--json"}, 2,
                   "an unknown rule id is refused with studio.usage.rules"},
                  {{"studio", "theory", "check", "--notes", "{outdir}/missing.notes.json", "--rules", "vl.range", "--json"}, 3,
                   "a note list (mg.theory.notes/1) is checked with its declared ranges; a missing file is studio.io.notes"}};
    return c;
}

CatalogInfo keyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "mode": {"type": "string", "minLength": 1, "maxLength": 32, "description": "shipped (default) | notes_only"},
        "profile": {"type": "string", "minLength": 1, "maxLength": 32, "description": "kk (default) | temperley (as is refused until MG-876)"},
        "bass_weight": {"type": "string", "minLength": 1, "maxLength": 32, "description": "multiplier of bass-role notes, a number > 0 (default 2)"},
        "batch": {"type": "boolean", "description": "MG-928: estimate every file of --inputs (no --input or --project)"},
        "inputs": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "with --batch: {inputs: [{id, file (relative to the list), acceptable?: [{tonic_pc, mode}]}]}"},
        "estimator": {"type": "string", "minLength": 1, "maxLength": 32, "description": "with --batch: kk | temperley (as is refused until MG-876)"},
        "bars": {"type": "string", "minLength": 1, "maxLength": 16, "description": "adds the key of these bars from their notes alone, with its evidence: a bar or a range such as 5-8"},
        "sections": {"type": "boolean", "description": "adds the key of each section from its notes alone, with the section's chords named in that key"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.theory_key/1"]},
        "options": {"type": "object", "description": "the options as given (mode, profile, bass_weight)"},
        "key": {"type": "object", "description": "the key module's canonical result (MG-736)"},
        "outcome": {"type": "string", "enum": ["defined", "undefined", "scored"]},
        "estimator": {"type": "string", "description": "with --batch"},
        "rows": {"type": "array", "items": {"type": "object"}, "description": "with --batch: per input id, file, exit, outcome, key, tied, tied_keys, acceptable_hit, error"},
        "counts": {"type": "object", "description": "with --batch: inputs, defined, undefined, error, hits, misses"},
        "phrase": {"type": "object", "description": "with --bars: mg.key_phrase/1 (first_bar, last_bar, key, best, major_third, minor_third, mode major | minor | unresolved | undefined, mode_reason, declared, accuracy not_measured, text)"},
        "sections": {"type": "array", "items": {"type": "object"}, "description": "with --sections: the same fields per section, plus section and chords (bar, symbol, name)"}}})json");
    c.outcomes = {"defined", "undefined", "scored"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "key", "--input", "{song}", "--mode", "notes_only", "--profile", "temperley", "--json"}, 0,
                   "the key estimated from the notes only with the Temperley profile"},
                  {{"studio", "theory", "key", "--input", "{song}", "--bars", "1-2", "--json"}, 0,
                   "the key of two bars with its evidence, its closest rival and the state of its mode"},
                  {{"studio", "theory", "key", "--input", "{song}", "--sections", "--json"}, 0,
                   "the key of each section, with its chords named in that key"},
                  {{"studio", "theory", "key", "--input", "{song}", "--profile", "as", "--json"}, 2,
                   "the as profile is not verified (MG-876) and is refused with key.unknown_option"},
                  {{"studio", "theory", "key", "--input", "{song}", "--bass-weight", "0", "--json"}, 2,
                   "a bass weight that is not a number > 0 is refused with key.invalid_option"},
                  {{"studio", "theory", "key", "--batch", "--inputs", "{outdir}/list.json", "--estimator", "as", "--json"}, 2,
                   "the batch refuses the as estimator with key.unknown_option before reading the list"},
                  {{"studio", "theory", "key", "--batch", "--inputs", "{outdir}/list.json", "--estimator", "kk", "--json"}, 3,
                   "a batch input list that does not exist is studio.io.key_batch"}};
    return c;
}

CatalogInfo exportCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is exported (--project)"},
        "passage_id": {"type": "string", "minLength": 1, "maxLength": 256, "description": "passage id written to the note list (default: the song title)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "also write the note list (canonical JSON, final LF) to this file"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"},
        "humanize": {"type": "string", "enum": ["off"], "description": "require the unhumanised realisation (an MGL plan input); a recorded input is refused"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["notes", "notes_sha256", "realisation"], "properties": {
        "notes": {"type": "object", "required": ["schema", "passage_id", "ppq", "meter", "bars", "voices", "voice_order", "chords", "phrase_ends", "not_carried", "reference", "product_voice_scope", "notes_sha256", "realisation", "checker_version"],
            "description": "mg.theory.notes/1 from what the product adapter scores: voices in the product's median-pitch order with instrument ranges, recomputed romans, the single key (null when it changes or is not major/minor), the chord-map phrase ends; not_carried names what the list cannot hold and reference says whether the reference runs or refuses",
            "properties": {
            "schema": {"type": "string", "enum": ["mg.theory.notes/1"]}, "passage_id": {"type": "string"},
            "ppq": {"type": "integer", "minimum": 1}, "meter": {"type": "array", "items": {"type": "integer"}},
            "bars": {"type": "integer", "minimum": 0},
            "voices": {"type": "array", "items": {"type": "object", "description": "name, rank, profile, range, track, notes [{tick, dur, pitch}]"}},
            "voice_order": {"type": "string", "enum": ["median_pitch"]},
            "chords": {"type": "array", "items": {"type": "object", "description": "tick, dur, roman, symbol, root_pc, pcs, bass_pc, seventh_pc"}},
            "phrase_ends": {"type": "array", "items": {"type": "integer"}},
            "not_carried": {"type": "array", "items": {"type": "string"}},
            "reference": {"type": "object", "description": "outcome runs | refused, refused_because [reasons, each also in not_carried]"},
            "product_voice_scope": {"type": "object", "description": "status in_scope | out_of_scope | refused, detail"},
            "notes_sha256": {"type": "string"}, "realisation": {"type": "object"}, "checker_version": {"type": "string"}}},
        "notes_sha256": {"type": "string", "description": "sha256 of the song's notes (the same value theory check reports)"},
        "realisation": {"type": "object", "description": "source, seed, humanize, groove"},
        "output": {"type": "object", "description": "with --out: {format, bytes, sha256, written}"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "export-notes", "--input", "{song}", "--passage-id", "p1", "--json"}, 0,
                   "the song's plain note list (mg.theory.notes/1) for the reference checkers"},
                  {{"studio", "theory", "export-notes", "--input", "{song}", "--out", "{outdir}/notes.json", "--json"}, 0,
                   "also writes the note list to a file"}};
    return c;
}

}  // namespace

void addTheoryCommands(Registry& r) {
    CommandRow check{"theory check", "theory checker reports for the song (--rules all|<id>,...; voice, metric, cadence)", nullptr, false,
                     {0, 1, 2, 3, 4, 5, 7}, cmdTheoryCheck};
    check.catalog = checkCatalog();
    check.songOptional = true;  // --notes FILE needs no song (red-team B3)
    check.flags = {"details", "audition", "report"};                                                    // MG-2710: --audition
    check.valueOptions = {"style", "cadence-definitions", "preprocessing", "voice-separation"};  // MG-2710
    r.add(std::move(check));
    CommandRow key{"theory key", "key estimate with a chosen mode, profile and bass weight (MG-736 key module)", nullptr, false,
                   {0, 1, 2, 3, 4, 5, 7}, cmdTheoryKey};
    key.catalog = keyCatalog();
    key.songOptional = true;  // MG-928: --batch reads its files from --inputs; without --batch the handler requires a song
    key.flags = {"sections"};
    key.valueOptions = {"bars"};
    r.add(std::move(key));
    CommandRow ex{"theory export-notes", "the song as the plain note list mg.theory.notes/1 (--passage-id, --out FILE)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdTheoryExportNotes};
    ex.catalog = exportCatalog();
    r.add(std::move(ex));
}

}  // namespace mg::studio
