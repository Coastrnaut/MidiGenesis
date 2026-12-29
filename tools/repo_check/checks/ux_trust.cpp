// ux-trust (CTest ux.trust_language, ux.trust_language_negative): MG-313 error and trust language check (no false
// saved, completed, listened or cost claims). Port of scripts/ux_trust_check.py (MG-846) with the same rules,
// order, messages and exit codes.
//   mg_repo_check ux-trust check  [--root DIR]   # exit 0 ok, 1 defects, 2 unreadable
//   mg_repo_check ux-trust render [--root DIR]   # rewrite the generated section of trust-language.md
// Reads tools/repo_check/data/ux/messages.json and refuses claims the declared state does not justify,
// missing message parts, blame, automatic-resend promises, provider deletion and local-privacy promises, secret-shaped
// text and MG-310 glossary avoided words. The self-test plants the 24 cases of the former
// tests/scripts/test_ux_trust_check.py on temporary copies.
#include <algorithm>
#include <iostream>
#include <regex>
#include <set>
#include <stdexcept>

#include "pystyle.h"
#include "repo_check.h"
#include "ux_glossary.h"

namespace mg::repo_check {
namespace {

constexpr const char* kUxDir = "tools/repo_check/data/ux";
const char* const kBegin = "<!-- messages:begin -->";
const char* const kEnd = "<!-- messages:end -->";
// The note of the generated section (the Python render's note until the switch commit; MG-846 T017 names the subcommand).
const char* const kRenderNote = "Generated from messages.json by `mg_repo_check ux-trust render`; do not edit by hand.";

const std::vector<std::string> kRequiredMessages = {
    "save-failed-disk-full", "save-failed-permission", "save-failed-locked", "recovery-after-crash",
    "reopen-pending-tasks", "provider-unreachable", "provider-timeout", "auth-failed", "consent-declined",
    "budget-reached", "uncertain-dispatch", "invalid-response", "candidate-failed-checks", "stale-proposal",
    "lock-conflict", "cancel-requested", "late-result-after-cancel", "offline-mode", "local-endpoint-warning",
    "export-failed"};
const std::vector<std::pair<std::string, std::vector<std::string>>> kRequiredLabels = {
    {"save", {"Saved", "Saving", "Not saved", "Save failed"}},
    {"network", {"Offline", "Connecting", "Provider unavailable", "Consent needed", "Budget reached"}},
    {"task", {"queued", "running", "waiting for review", "approved", "failed", "interrupted", "uncertain"}},
    {"cost", {"Estimated cost", "Cost unknown"}}};
const std::vector<std::pair<std::string, std::set<std::string>>> kState = {
    {"save", {"committed", "pending", "failed", "none"}},
    {"task", {"none", "queued", "running", "validated", "failed", "interrupted", "uncertain", "cancelled"}},
    {"usage", {"none", "reported", "unknown"}},
    {"network", {"offline", "local", "remote"}}};
const std::set<std::string> kSeverity = {"banner", "dialog", "inline"};
const std::vector<std::string> kFields = {"title", "happened", "safe", "notSaved"};
// FR-008: what a message's rule may cite. A register number of the UX sources, or an approved decision by name.
const std::set<std::string> kSourceIds = {"S310", "S327", "S380", "S396", "S397", "S398"};
const std::vector<std::string> kSourceDecisions = {"AutoCreator section ", "constitution ("};
const std::set<std::string> kVerbs = {
    "retry", "discard", "open", "choose", "save", "keep", "resume", "restore", "export", "review", "allow",
    "deny", "cancel", "continue", "switch", "change", "copy", "close", "inspect", "compare", "reload", "unlock",
    "undo", "work", "set", "check", "show", "try", "raise", "read", "dismiss", "stop", "reject", "accept",
    "make", "pick", "start", "free", "edit", "name"};
const std::set<std::string> kNeg = {"not", "no", "never", "nothing", "isn't", "wasn't", "won't", "cannot", "can't", "without"};

const auto kIcase = std::regex::ECMAScript | std::regex::icase;
const std::regex kSaved(R"(\b(all changes saved|safe on disk|is saved|are saved|was saved|were saved|saved|on disk)\b)", kIcase);
const std::regex kDone(R"(\b(completed|finished|done|succeeded|successful)\b)", kIcase);
const std::regex kListen(R"(\b(listened|heard|sounds good|sounds great|listening test|by ear)\b)", kIcase);
// (\$|EURO SIGN|POUND SIGN|\b(?:USD|EUR|GBP)\s?)\d with re.I (the letters spelled out case-insensitively).
const std::regex kMoney("(\\$|\xE2\x82\xAC|\xC2\xA3|\\b(?:[Uu][Ss][Dd]|[Ee][Uu][Rr]|[Gg][Bb][Pp])\\s?)\\d");
const std::regex kFree(R"(\b(for free|is free|are free|free of charge|no cost|costs nothing|without cost)\b)", kIcase);
const std::regex kDelete(R"(\b(provider (?:has )?deleted|deleted by the provider|will delete your data|your data is deleted)\b)", kIcase);
const std::regex kLocal(R"(\b(never leaves? (?:this|your) computer|stays? on (?:this|your) computer|stays? local|is private)\b)", kIcase);
const std::regex kContact(R"(\b(claude answered|provider answered|provider responded|(?:was|were) sent to|reached the provider|request was sent)\b)", kIcase);
const std::regex kBlame(R"(\b(your fault|you failed|you made an error|invalid input by you|you broke|user error)\b)", kIcase);
const std::regex kResend(R"(\b(retry|resend|send again)\w* automatically\b|\bautomatically (retry|resend|send again)\b)", kIcase);
const std::vector<std::regex> kSecret = {
    std::regex("[Ss][Kk]-[Aa][Nn][Tt]"), std::regex(R"([\w.+-]+@[\w-]+\.[\w.]+)"),
    std::regex(std::string("[A-Za-z]:[\\\\/][Uu]") + "sers[\\\\/]")};

struct InputError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string sortedRepr(const std::set<std::string>& s) { return pyt::reprList(std::vector<std::string>(s.begin(), s.end())); }

bool negated(const std::string& text, std::size_t start) {
    const std::string low = asciiLower(std::string_view(text).substr(0, start));
    std::vector<std::string> words;
    std::size_t i = 0;
    while (i < low.size()) {
        if (pyt::isWord(low[i]) || low[i] == '\'') {
            std::size_t j = i;
            while (j < low.size() && (pyt::isWord(low[j]) || low[j] == '\'')) ++j;
            words.push_back(low.substr(i, j - i));
            i = j;
        } else {
            ++i;
        }
    }
    const std::size_t from = words.size() > 3 ? words.size() - 3 : 0;
    for (std::size_t k = from; k < words.size(); ++k)
        if (kNeg.count(words[k])) return true;
    return false;
}

bool claims(const std::regex& rx, const std::string& text) {
    for (std::sregex_iterator it(text.begin(), text.end(), rx), end; it != end; ++it)
        if (!negated(text, static_cast<std::size_t>(it->position()))) return true;
    return false;
}

// re.split(r"(?<=[.!?])\s+", text), empty parts dropped.
std::vector<std::string> sentences(const std::string& t) {
    std::vector<std::string> out;
    std::size_t start = 0, i = 0;
    while (i < t.size()) {
        if (i > 0 && (t[i - 1] == '.' || t[i - 1] == '!' || t[i - 1] == '?') && pyt::isSpace(t[i])) {
            std::size_t j = i;
            while (j < t.size() && pyt::isSpace(t[j])) ++j;
            if (i > start) out.push_back(t.substr(start, i - start));
            start = i = j;
            continue;
        }
        ++i;
    }
    if (start < t.size()) out.push_back(t.substr(start));
    return out;
}

std::string str(const Json& obj, std::string_view key, const Json& def) { return pyt::str(pyt::get(obj, key, def)); }

const JsonArray& listOf(const Json& v, const char* what) {
    if (!v.isArray()) throw InputError(std::string(what) + " is not a list");
    return v.asArray();
}

std::vector<std::string> checkMessage(const Json& m, const std::vector<glossary::Avoided>& avoid) {
    std::vector<std::string> errs;
    const std::string mid = str(m, "id", Json("?"));
    const Json& st = pyt::get(m, "state", pyt::emptyObject());
    for (const auto& [k, allowed] : kState) {
        const Json& v = pyt::get(st, k, pyt::nullJson());
        if (!(v.isString() && allowed.count(v.asString())))
            errs.push_back("ERROR schema " + mid + ": state." + k + " '" + pyt::str(v) + "' not in " + sortedRepr(allowed));
    }
    const Json& sev = pyt::get(m, "severity", pyt::nullJson());
    if (!(sev.isString() && kSeverity.count(sev.asString())))
        errs.push_back("ERROR schema " + mid + ": severity '" + pyt::str(sev) + "' not in " + sortedRepr(kSeverity));
    if (!pyt::truthy(pyt::get(m, "trigger", pyt::nullJson()))) errs.push_back("ERROR schema " + mid + ": trigger missing");
    if (!pyt::truthy(pyt::get(m, "sources", pyt::nullJson()))) errs.push_back("ERROR schema " + mid + ": sources missing");
    for (const auto& s : listOf(pyt::get(m, "sources", pyt::emptyArray()), "sources")) {
        const std::string cited = pyt::str(s);
        const bool decision = std::any_of(kSourceDecisions.begin(), kSourceDecisions.end(),
                                          [&](const std::string& start) { return cited.rfind(start, 0) == 0; });
        if (!kSourceIds.count(cited) && !decision)
            errs.push_back("ERROR schema " + mid + ": source '" + cited + "' is not one of " + sortedRepr(kSourceIds) +
                           " or an approved decision");
    }
    for (const auto& f : kFields)
        if (pyt::strip(str(m, f, pyt::emptyString())).empty())
            errs.push_back("ERROR parts " + mid + ": '" + f +
                           "' is empty (what happened, what is safe, what is not saved, what to do)");
    const std::string save = pyt::str(pyt::get(st, "save", pyt::nullJson()));
    const bool saveSet = pyt::get(st, "save", pyt::nullJson()).isString();
    if (asciiLower(str(m, "notSaved", pyt::emptyString())).find("nothing is unsaved") != std::string::npos &&
        !(saveSet && (save == "committed" || save == "none")))
        errs.push_back("ERROR saved-claim " + mid + ": 'Nothing is unsaved' requires state.save committed or none");
    const auto& acts = listOf(pyt::get(m, "actions", pyt::emptyArray()), "actions");
    if (!(acts.size() >= 1 && acts.size() <= 3))
        errs.push_back("ERROR actions " + mid + ": " + std::to_string(acts.size()) + " actions, 1 to 3 required");
    std::vector<std::string> texts;
    for (const auto& f : kFields) texts.push_back(str(m, f, pyt::emptyString()));
    for (const auto& a : acts) {
        if (!a.isObject()) throw InputError("action is not an object");
        const Json& label = pyt::get(a, "label", pyt::emptyString());
        if (!label.isString()) throw InputError("action label is not a string");
        const auto words = pyt::splitWs(label.asString());
        const std::string first = asciiLower(words.empty() ? std::string() : words[0]);
        const std::string labelShown = pyt::str(pyt::get(a, "label", pyt::nullJson()));
        if (!kVerbs.count(first)) errs.push_back("ERROR actions " + mid + ": action '" + labelShown + "' must start with a verb");
        if (!pyt::truthy(pyt::get(a, "effect", pyt::nullJson())))
            errs.push_back("ERROR actions " + mid + ": action '" + labelShown + "' has no effect description");
        texts.push_back(label.asString());
    }
    const auto stOf = [&](const char* k) {
        const Json& v = pyt::get(st, k, pyt::nullJson());
        return v.isString() ? v.asString() : std::string("\x01") + pyt::str(v);  // never equal to a state name
    };
    const Json& lastRev = pyt::get(st, "lastRevision", pyt::nullJson());
    const std::string revNeedle = "revision " + pyt::str(lastRev);
    for (const auto& t : texts) {
        for (const auto& s : sentences(t))
            if (claims(kSaved, s) && stOf("save") != "committed" &&
                !(pyt::truthy(lastRev) && asciiLower(s).find(revNeedle) != std::string::npos))
                errs.push_back("ERROR saved-claim " + mid + ": '" + s + "' claims saved but state.save is '" +
                               pyt::str(pyt::get(st, "save", pyt::nullJson())) + "'");
        if (claims(kDone, t) && stOf("task") != "validated")
            errs.push_back("ERROR done-claim " + mid + ": '" + t + "' claims completion but state.task is '" +
                           pyt::str(pyt::get(st, "task", pyt::nullJson())) + "'");
        if (claims(kListen, t))
            errs.push_back("ERROR listen-claim " + mid + ": '" + t + "' claims listening; the software does not listen");
        if (std::regex_search(t, kMoney) && (stOf("usage") != "reported" || asciiLower(t).find("estimat") == std::string::npos))
            errs.push_back("ERROR cost-claim " + mid + ": '" + t + "' states money without reported usage labelled as an estimate");
        if (claims(kFree, t) && stOf("network") != "offline")
            errs.push_back("ERROR free-claim " + mid + ": '" + t + "' promises no cost while a provider may be used");
        if (claims(kDelete, t)) errs.push_back("ERROR deletion-claim " + mid + ": '" + t + "' promises provider deletion");
        if (claims(kLocal, t) && stOf("network") != "offline")
            errs.push_back("ERROR local-claim " + mid + ": '" + t + "' promises data stays local; a local server may forward it");
        if (stOf("network") == "offline" && claims(kContact, t))
            errs.push_back("ERROR offline-claim " + mid + ": '" + t + "' describes a provider as contacted in offline state");
        if (claims(kBlame, t)) errs.push_back("ERROR blame " + mid + ": '" + t + "' blames the user");
        if (claims(kResend, t)) errs.push_back("ERROR resend " + mid + ": '" + t + "' promises an automatic resend");
        for (const auto& rx : kSecret)
            if (std::regex_search(t, rx))
                errs.push_back("ERROR secret " + mid + ": '" + t +
                               "' contains key-shaped text, an e-mail address or a user-profile path");
        for (const auto& a : glossary::findAvoided(t, avoid))
            errs.push_back("ERROR glossary " + mid + ": avoided word '" + a.word + "' in '" + t + "' (use '" + a.owner + "')");
    }
    return errs;
}

// data[key] as Python would read it in render_section (KeyError when missing).
const Json& at(const Json& obj, const char* key) {
    if (!obj.isObject() || !obj.contains(key)) throw InputError(std::string("'") + key + "'");
    return obj[key];
}

std::string renderSection(const Json& data, const std::string& note) {
    std::vector<std::string> out = {kBegin, "", note, ""};
    for (const auto& m : listOf(at(data, "messages"), "messages")) {
        const Json& st = at(m, "state");
        out.push_back("#### " + pyt::str(at(m, "id")));
        out.push_back("");
        out.push_back("- Title: \"" + pyt::str(at(m, "title")) + "\" (" + pyt::str(at(m, "severity")) + "; state save=" +
                      pyt::str(at(st, "save")) + ", task=" + pyt::str(at(st, "task")) + ", usage=" + pyt::str(at(st, "usage")) +
                      ", network=" + pyt::str(at(st, "network")) + ")");
        out.push_back("- What happened: " + pyt::str(at(m, "happened")));
        out.push_back("- What is safe: " + pyt::str(at(m, "safe")));
        out.push_back("- Not saved: " + pyt::str(at(m, "notSaved")));
        std::vector<std::string> acts;
        for (const auto& a : listOf(at(m, "actions"), "actions"))
            acts.push_back("\"" + pyt::str(at(a, "label")) + "\" (" + pyt::str(at(a, "effect")) + ")");
        out.push_back("- Actions: " + pyt::join(acts, "; "));
        if (pyt::truthy(pyt::get(m, "today", pyt::nullJson()))) out.push_back("- Today: " + pyt::str(m["today"]));
        out.push_back("");
    }
    out.push_back(kEnd);
    return pyt::join(out, "\n");
}

int runWith(const Context& ctx, const std::string& note) {
    if (ctx.args.empty() || (ctx.args[0] != "check" && ctx.args[0] != "render")) {
        std::cout << "usage: mg_repo_check ux-trust check|render [--root DIR]\n";
        return kExitError;
    }
    const bool write = ctx.args[0] == "render";
    const fs::path ux = ctx.root / pathFromUtf8(kUxDir);
    std::vector<std::string> errs;
    std::size_t nl = 0, nm = 0;
    try {
        const auto mtext = pyt::readText(ux / "messages.json");
        if (!mtext) throw InputError("cannot read messages.json");
        auto parsed = Json::parse(*mtext);
        if (!parsed) throw InputError("messages.json is not valid JSON");
        const Json data = std::move(parsed).value();
        const auto gtext = pyt::readText(ux / "glossary.md");
        if (!gtext) throw InputError("cannot read glossary.md");
        const auto avoid = glossary::avoided(glossary::parseGlossary(*gtext).terms);
        const auto& messages = listOf(pyt::get(data, "messages", pyt::emptyArray()), "messages");
        const auto& labels = listOf(pyt::get(data, "labels", pyt::emptyArray()), "labels");
        std::vector<std::string> ids;
        for (const auto& m : messages) ids.push_back(pyt::str(pyt::get(m, "id", pyt::nullJson())));
        std::set<std::string> dups;
        for (const auto& x : ids)
            if (std::count(ids.begin(), ids.end(), x) > 1) dups.insert(x);
        for (const auto& d : dups) errs.push_back("ERROR schema " + d + ": duplicate message id");
        for (const auto& need : kRequiredMessages)
            if (std::find(ids.begin(), ids.end(), need) == ids.end())
                errs.push_back("ERROR coverage " + need + ": required message missing");
        std::set<std::pair<std::string, std::string>> have;
        for (const auto& x : labels)
            have.emplace(pyt::str(pyt::get(x, "domain", pyt::nullJson())), pyt::str(pyt::get(x, "label", pyt::nullJson())));
        for (const auto& [dom, need] : kRequiredLabels)
            for (const auto& lb : need)
                if (!have.count({dom, lb})) errs.push_back("ERROR coverage " + lb + ": required " + dom + " label missing");
        for (const auto& x : labels)
            if (!(pyt::truthy(pyt::get(x, "meaning", pyt::nullJson())) && !pyt::get(x, "actions", pyt::nullJson()).isNull() &&
                  pyt::truthy(pyt::get(x, "forbidden", pyt::nullJson()))))
                errs.push_back("ERROR schema label " + pyt::str(pyt::get(x, "label", pyt::nullJson())) +
                               ": needs meaning, actions and forbidden claims");
        for (const auto& m : messages) {
            const auto more = checkMessage(m, avoid);
            errs.insert(errs.end(), more.begin(), more.end());
        }
        const fs::path docPath = ux / "trust-language.md";
        const auto text = pyt::readText(docPath);
        if (!text) throw InputError("cannot read trust-language.md");
        const auto b = text->find(kBegin), e = text->find(kEnd);
        if (b == std::string::npos || e == std::string::npos) {
            errs.push_back("ERROR stale trust-language.md: generated section markers missing");
        } else {
            const std::size_t endPos = e + std::string(kEnd).size();
            const std::string cur = endPos > b ? text->substr(b, endPos - b) : std::string();
            const std::string gen = renderSection(data, note);
            if (write) {
                if (!pyt::writeText(docPath, pyt::replaceAll(*text, cur, gen))) throw InputError("cannot write trust-language.md");
            } else if (cur != gen) {
                errs.push_back("ERROR stale trust-language.md: rendered messages differ from messages.json (run render)");
            }
        }
        nl = labels.size();
        nm = ids.size();
    } catch (const InputError& ex) {
        std::cout << "ERROR cannot read trust-language inputs: " << ex.what() << "\n";
        return kExitError;
    }
    for (const auto& e : errs) std::cout << e << "\n";
    std::cout << "trust language: " << nl << " labels, " << nm << " messages, " << errs.size() << " defects\n";
    return errs.empty() ? kExitOk : kExitDefects;
}

int run(const Context& ctx) { return runWith(ctx, kRenderNote); }

// ---- planted cases (the former tests/scripts/test_ux_trust_check.py) ----

Json& msg(Json& d, const std::string& id) {
    for (auto& m : d["messages"].mutArray())
        if (m["id"].asString() == id) return m;
    throw std::runtime_error("no message " + id);
}

Json action(const char* label, const char* effect) {
    Json a = Json::object();
    a["label"] = Json(label);
    a["effect"] = Json(effect);
    return a;
}

void removeWhere(Json& arr, const char* key, const std::string& value) {
    auto& v = arr.mutArray();
    v.erase(std::remove_if(v.begin(), v.end(), [&](const Json& x) { return x[key].asString() == value; }), v.end());
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path src = ctx.root / pathFromUtf8(kUxDir);
    const auto fresh = [&](TempTree& tree) {
        for (const char* f : {"messages.json", "trust-language.md", "glossary.md"})
            tree.write(std::string(kUxDir) + "/" + f, readText(src / f).value_or(""));
    };
    const auto runCmd = [](const TempTree& tree, const char* cmd) {
        Context planted;
        planted.root = tree.root();
        planted.args = {cmd};
        return runCaptured(&run, planted);
    };
    using Mut = std::function<void(Json&)>;
    struct Plant {
        const char* name;
        Mut mutate;
        std::string needle;  // empty: the check must pass
        bool render = true;
    };
    const auto set = [](const char* id, const char* field, std::string value) {
        return Mut([=](Json& d) { msg(d, id)[field] = Json(value); });
    };
    const std::vector<Plant> plants = {
        {"missing_part", set("provider-timeout", "notSaved", ""), "ERROR parts provider-timeout"},
        {"unknown_source", [](Json& d) { msg(d, "provider-timeout")["sources"].mutArray()[0] = Json(std::string("S999")); },
         "ERROR schema provider-timeout: source 'S999'"},
        {"no_actions", [](Json& d) { msg(d, "provider-timeout")["actions"] = Json::array(); }, "ERROR actions provider-timeout"},
        {"too_many_actions",
         [](Json& d) {
             Json a = Json::array();
             for (int i = 0; i < 4; ++i) a.push(action("Retry now", "x"));
             msg(d, "provider-timeout")["actions"] = a;
         },
         "ERROR actions provider-timeout"},
        {"action_without_verb", [](Json& d) { msg(d, "provider-timeout")["actions"].mutArray()[0] = action("OK", "x"); },
         "ERROR actions provider-timeout"},
        {"saved_claim_without_commit", set("save-failed-disk-full", "safe", "All changes saved."),
         "ERROR saved-claim save-failed-disk-full"},
        {"not_saved_is_not_a_claim", set("save-failed-disk-full", "notSaved", "Your last edit is not saved yet."), ""},
        {"done_claim_on_uncertain", set("uncertain-dispatch", "happened", "The bass task completed."),
         "ERROR done-claim uncertain-dispatch"},
        {"listen_claim", set("candidate-failed-checks", "happened", "The role listened to the chorus."),
         "ERROR listen-claim candidate-failed-checks"},
        {"money_without_reported_usage", set("uncertain-dispatch", "safe", "This request cost $0.12."),
         "ERROR cost-claim uncertain-dispatch"},
        {"money_without_estimate",
         [](Json& d) {
             Json& m = msg(d, "budget-reached");
             m["state"]["usage"] = Json("reported");
             m["happened"] = Json("This session used $1.20.");
         },
         "ERROR cost-claim budget-reached"},
        {"free_claim_remote", set("provider-timeout", "safe", "Retrying is free."), "ERROR free-claim provider-timeout"},
        {"deletion_promise", set("consent-declined", "safe", "The provider deleted your data."),
         "ERROR deletion-claim consent-declined"},
        {"local_privacy_promise", set("local-endpoint-warning", "safe", "Your data never leaves this computer."),
         "ERROR local-claim local-endpoint-warning"},
        {"offline_contact_claim", set("offline-mode", "happened", "The request was sent to Claude."),
         "ERROR offline-claim offline-mode"},
        {"blame", set("invalid-response", "happened", "You made an error in the brief."), "ERROR blame invalid-response"},
        {"auto_resend", set("provider-unreachable", "safe", "We will retry automatically in a minute."),
         "ERROR resend provider-unreachable"},
        {"no_auto_resend_is_fine", set("provider-unreachable", "safe", "The studio will not retry automatically."), ""},
        {"glossary_avoided_word", set("stale-proposal", "title", "The suggestion is out of date"),
         "ERROR glossary stale-proposal"},
        {"missing_required_message", [](Json& d) { removeWhere(d["messages"], "id", "export-failed"); },
         "ERROR coverage export-failed"},
        {"missing_label", [](Json& d) { removeWhere(d["labels"], "label", "Cost unknown"); }, "ERROR coverage Cost unknown"},
        // Key-shaped text, an e-mail address and a user-profile path, assembled so this source holds none of them.
        {"secret_shapes",
         set("auth-failed", "happened", std::string("Key sk") + "-ant-fake-key-abcdef was rejected for name" + "@" + "example.com."),
         "ERROR secret auth-failed"},
        {"user_path", set("export-failed", "happened", std::string("Could not write C:\\") + "Us" + "ers\\someone\\song.mid."),
         "ERROR secret export-failed"},
        {"stale_render", set("export-failed", "title", "Export did not finish"), "ERROR stale trust-language.md", false},
    };
    {
        TempTree tree("trust_base");
        fresh(tree);
        const auto o = runCmd(tree, "check");
        c.expect("baseline_passes", o.exit == 0 && o.contains("trust language:"), "unmodified copy did not pass");
    }
    for (const auto& p : plants) {
        TempTree tree("trust_plant");
        fresh(tree);
        const fs::path mp = tree.root() / pathFromUtf8(kUxDir) / "messages.json";
        auto parsed = Json::parse(readText(mp).value_or(""));
        if (!parsed) {
            c.expect(p.name, false, "messages.json did not parse");
            continue;
        }
        Json d = std::move(parsed).value();
        try {
            p.mutate(d);
        } catch (const std::exception& ex) {
            c.expect(p.name, false, ex.what());
            continue;
        }
        writeText(mp, d.dump(1));
        if (p.render) runCmd(tree, "render");
        const auto o = runCmd(tree, "check");
        if (p.needle.empty())
            c.expect(p.name, o.exit == 0, "expected the check to pass");
        else
            c.expect(p.name, o.exit == 1 && o.contains(p.needle), "expected exit 1 and: " + p.needle);
    }
}

}  // namespace

MG_REPO_CHECK(ux_trust, "ux-trust", "MG-313 error and trust language (no false saved, done, listened or cost claims)", run,
              selfTest);

}  // namespace mg::repo_check
