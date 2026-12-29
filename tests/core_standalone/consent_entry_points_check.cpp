// MG-1320 (CAP-0034): the register of every place where a person grants provider consent
// (tests/resources/privacy/consent-entry-points.json, contract specs/1320-.../contracts/consent-entry-points.md).
//   ac01 <repo-root>: validates the committed register, scans src/ for consent markers, prints the listing; OK only with
//        zero findings. A consent site added to the product without an entry fails as consent.entry.unregistered.
//   ac02 <repo-root>: planted copies of the register in memory, one change each; each gives exactly its expected finding.
//   ac03 <repo-root>: review rules on planted entries (pending passes, incomplete or self-review fails, independent passes).
//   list <repo-root>: the listing only (read-only), exit 0.
// Exit 0 ok, 1 a check failed (findings printed), 2 usage or unreadable root. Reads only the repository; no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/consent_store.h"

namespace fs = std::filesystem;
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

namespace {

const std::set<std::string> kRoles{"engineering", "research", "music", "pm", "owner"};

struct Finding {
    std::string code, subject, reason;
    bool operator<(const Finding& o) const { return std::tie(code, subject, reason) < std::tie(o.code, o.subject, o.reason); }
};
using Findings = std::vector<Finding>;

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The consent markers of research R2 (updated in the MG-1320 converge: the dialogs are now opened through confirmRecipient,
// and the Claude API route and the factory pages are consent sites too).
bool lineHasMarker(const std::string& line) {
    static const char* const kMarkers[] = {"ConsentDialog dlg(", "new ConnectClaudeDialog(", "confirmRecipient(", "recordProvider(",
                                           "recordSongConsent(", "writeConsent(", "recordConsent(", "apiroute::consentText("};
    for (const char* m : kMarkers)
        if (line.find(m) != std::string::npos) return true;
    if (line.find("grant(") != std::string::npos && (line.find("consent") != std::string::npos || line.find("ConsentScope") != std::string::npos))
        return true;
    return false;
}

bool fileHasMarker(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line))
        if (lineHasMarker(line)) return true;
    return false;
}

// Repo-relative '/' paths of every src file (*.cpp, *.h) with a marker.
std::set<std::string> scanSources(const fs::path& root) {
    std::set<std::string> hits;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root / "src", ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file()) continue;
        const auto ext = it->path().extension().string();
        if (ext != ".cpp" && ext != ".h") continue;
        if (fileHasMarker(readFile(it->path()))) hits.insert(fs::relative(it->path(), root).generic_string());
    }
    return hits;
}

bool closedObject(const Json& o, const std::set<std::string>& allowed, const std::string& subject, Findings& out) {
    if (!o.isObject()) {
        out.push_back({"consent.entry.register", subject, "not an object"});
        return false;
    }
    bool ok = true;
    for (const auto& [k, v] : o.asObject())
        if (!allowed.count(k)) {
            out.push_back({"consent.entry.register", subject, "unknown field " + k});
            ok = false;
        }
    return ok;
}

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> out;
    if (a.isArray())
        for (const auto& x : a.asArray()) out.push_back(x.asString());
    return out;
}

bool names(const std::vector<std::string>& steps, const char* word) {
    for (const auto& s : steps)
        if (s.find(word) != std::string::npos) return true;
    return false;
}

int rank(const std::string& p) { return p == "primary" ? 3 : p == "equal" ? 2 : p == "secondary" ? 1 : 0; }

bool isDate(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) return false;
    return true;
}

void checkReview(const Json& e, const std::string& id, Findings& out) {
    const Json& r = e["review"];
    if (!closedObject(r, {"state", "reviewer_role", "date", "outcome"}, id, out)) return;
    const std::string state = r["state"].asString();
    if (state == "pending") return;
    if (state != "reviewed") {
        out.push_back({"consent.entry.review", id, "state is neither pending nor reviewed"});
        return;
    }
    const std::string who = r["reviewer_role"].asString(), outcome = r["outcome"].asString();
    if (!kRoles.count(who) || !isDate(r["date"].asString()) || (outcome != "accepted" && outcome != "changes_needed")) {
        out.push_back({"consent.entry.review", id, "a reviewed entry needs reviewer_role, date YYYY-MM-DD and outcome"});
        return;
    }
    if (who == e["author_role"].asString()) out.push_back({"consent.entry.review_not_independent", id, "reviewed by its author's role"});
}

// The compiled number of a consent text; null for a name that is not one of the three.
const int* compiledTextVersion(const std::string& name) {
    static const std::map<std::string, int> kVersions{{"consent_text", mg::ws::kConsentTextVersion},
                                                      {"local_consent_text", mg::ws::kLocalConsentTextVersion},
                                                      {"lan_consent_text", mg::ws::kLanConsentTextVersion}};
    const auto it = kVersions.find(name);
    return it == kVersions.end() ? nullptr : &it->second;
}

void checkTextVersion(const Json& t, const std::string& id, Findings& out) {
    const std::string name = t["text_constant"].asString();
    const int* want = compiledTextVersion(name);
    if (!want) out.push_back({"consent.entry.register", id, "unknown text_constant " + name});
    else if (!t["text_version"].isInt() || t["text_version"].asInt() != *want)
        out.push_back({"consent.entry.wording", id, "text_version differs from the compiled " + name + " version " + std::to_string(*want)});
}

// What the register names must be in the code: the object name of every control, and the command with its options.
void checkAgainstCode(const Json& e, const std::string& id, bool window, const fs::path& root, const std::vector<std::string>& defs, Findings& out) {
    std::string code;
    for (const auto& s : strings(e["sources"])) code += readFile(root / s);
    if (window) {
        if (id == "gui.claude_code_consent" || id == "gui.api_route_consent") return;  // message boxes: their buttons have no object names
        for (const auto& s : defs) code += readFile(root / s);
        for (const auto& c : e["controls"].asArray())
            if (code.find('"' + c["id"].asString() + '"') == std::string::npos)
                out.push_back({"consent.entry.stale", id, "no control named " + c["id"].asString() + " in the code"});
        return;
    }
    for (const auto& line : strings(e["keyboard_flow"])) {
        std::istringstream words(line.substr(0, line.find(" --")));
        std::string program, command, w;
        words >> program;
        while (words >> w) command += (command.empty() ? "" : " ") + w;
        if (code.find('"' + command + '"') == std::string::npos)
            out.push_back({"consent.entry.stale", id, "no command " + program + " " + command + " in the code"});
    }
    const std::string flag = e["explicit_flag"].asString();
    if (flag.size() > 2 && code.find(flag) == std::string::npos) out.push_back({"consent.entry.stale", id, "no option " + flag + " in the code"});
}

void checkEntry(const Json& e, const fs::path& root, const std::vector<std::string>& defs, Findings& out) {
    static const std::set<std::string> kFields{"id", "route", "sources", "keyboard_flow", "pointer_flow", "default_action", "enter", "escape",
                                               "close", "no_input", "scope_default", "controls", "keyboard_order", "initial_focus",
                                               "later_focus", "prominence", "explicit_flag", "wording", "text_constant", "text_version", "other_texts",
                                               "author_role", "review"};
    const std::string id = e["id"].asString();
    if (!closedObject(e, kFields, id.empty() ? "entry" : id, out)) return;
    const bool window = e["route"].asString() == "window";
    if (!window && e["route"].asString() != "command_line") out.push_back({"consent.entry.register", id, "route is neither window nor command_line"});
    if (id.rfind("gui.", 0) != 0 && id.rfind("cli.", 0) != 0 && id.rfind("factory.", 0) != 0)
        out.push_back({"consent.entry.register", id, "id is not gui.*, cli.* or factory.*"});
    const auto kb = strings(e["keyboard_flow"]), pointer = strings(e["pointer_flow"]);
    if (kb.empty() || (window && !(names(kb, "Enter") && names(kb, "Escape") && names(kb, "Tab"))))
        out.push_back({"consent.entry.register", id, "keyboard_flow must name Enter, Escape and Tab"});
    if (window && !names(pointer, "close")) out.push_back({"consent.entry.register", id, "pointer_flow must name close"});
    if (!kRoles.count(e["author_role"].asString())) out.push_back({"consent.entry.register", id, "unknown author_role"});
    // Nothing preselects consent.
    bool preselected = e["default_action"].asString() != "decline";
    for (const char* k : {"enter", "escape", "close", "no_input"}) {
        const std::string v = e[k].asString();
        if (v != "decline" && (window || v != "not_applicable")) preselected = true;
    }
    if (!window && e["explicit_flag"].asString().empty()) preselected = true;
    if (preselected) out.push_back({"consent.entry.preselected", id, "a default, key, close or missing input would grant consent"});
    // Order and prominence: no allow control is focused first, or later by the window itself, nor ranked above decline.
    std::vector<std::string> allows;
    std::string decline;
    int declines = 0;
    std::set<std::string> ids;
    if (e["controls"].isArray())
        for (const auto& c : e["controls"].asArray()) {
            if (!closedObject(c, {"id", "role"}, id, out)) continue;
            const std::string cid = c["id"].asString(), role = c["role"].asString();
            if (cid.empty() || !ids.insert(cid).second) out.push_back({"consent.entry.register", id, "a control without an id, or listed twice"});
            if (role == "allow") allows.push_back(cid);
            else if (role == "decline") decline = cid, ++declines;
            else if (role != "scope" && role != "other") out.push_back({"consent.entry.register", id, "unknown role of control " + cid});
        }
    if (window && (allows.empty() || declines != 1))
        out.push_back({"consent.entry.register", id, "a window entry needs one decline and at least one allow control"});
    std::vector<std::string> focused{e["initial_focus"].asString()};
    if (e["later_focus"].isArray())
        for (const auto& f : e["later_focus"].asArray())
            if (closedObject(f, {"when", "control"}, id, out)) focused.push_back(f["control"].asString());
    if (window) {
        for (const auto& c : focused)
            if (!ids.count(c)) out.push_back({"consent.entry.register", id, "the focused control " + c + " is not in controls"});
        for (const auto& c : strings(e["keyboard_order"]))
            if (!ids.count(c)) out.push_back({"consent.entry.register", id, "keyboard_order names " + c + ", which is not in controls"});
    }
    for (const auto& allow : allows) {
        for (std::size_t i = 0; i < focused.size(); ++i)
            if (focused[i] == allow)
                out.push_back({"consent.entry.order", id, "the allow control " + allow + (i ? " gets the focus without a key press" : " has the first focus")});
        const int shown = rank(e["prominence"][allow].asString());
        if (shown == 0) out.push_back({"consent.entry.register", id, "no prominence for " + allow});
        if (!decline.empty() && shown > rank(e["prominence"][decline].asString()))
            out.push_back({"consent.entry.prominence", id, "allow is shown above decline"});
    }
    checkAgainstCode(e, id, window, root, defs, out);
    // Wording and its version.
    const std::string w = e["wording"].asString(), tc = e["text_constant"].asString();
    bool control = false;
    for (unsigned char ch : w) control = control || ch < 0x20;
    if (w.empty() || w.size() > 2000 || control) out.push_back({"consent.entry.wording", id, "wording missing, too long or with control characters"});
    if (compiledTextVersion(tc)) {
        checkTextVersion(e, id, out);
    } else if (tc != "wording_hash" && tc != "plan_sha256" && tc != "none") {
        out.push_back({"consent.entry.register", id, "unknown text_constant"});
    } else if (window && tc == "none") {
        out.push_back({"consent.entry.wording", id, "a window entry names its text"});
    }
    // The network consent dialog shows one of three texts, by where the server is; each is recorded with its number.
    std::set<std::string> others;
    if (e["other_texts"].isArray())
        for (const auto& t : e["other_texts"].asArray()) {
            if (!closedObject(t, {"text_constant", "text_version", "shown_for"}, id, out)) continue;
            others.insert(t["text_constant"].asString());
            checkTextVersion(t, id, out);
        }
    if (id.rfind("gui.consent_dialog.", 0) == 0 && others != std::set<std::string>{"lan_consent_text", "local_consent_text"})
        out.push_back({"consent.entry.wording", id, "the dialog also shows the local and the local-network text; record both"});
    // Every source still holds a consent marker.
    for (const auto& s : strings(e["sources"]))
        if (!fileHasMarker(readFile(root / s))) out.push_back({"consent.entry.stale", id, s + " holds no consent marker"});
    checkReview(e, id, out);
}

Findings check(const Json& reg, const fs::path& root, const std::set<std::string>& hits) {
    Findings out;
    if (!closedObject(reg, {"schema", "note", "definitions", "entries"}, "register", out)) return out;
    if (reg["schema"].asString() != "mg.consent.entry_points/1") {
        out.push_back({"consent.entry.register", "register", "schema is not mg.consent.entry_points/1"});
        return out;
    }
    const auto& entries = reg["entries"].isArray() ? reg["entries"].asArray() : JsonArray{};
    if (entries.empty() || entries.size() > 64) out.push_back({"consent.entry.register", "register", "1..64 entries"});
    std::set<std::string> ids, covered;
    for (const auto& d : strings(reg["definitions"])) covered.insert(d);
    for (const auto& e : entries) {
        const std::string id = e["id"].asString();
        if (!ids.insert(id).second) out.push_back({"consent.entry.register", id, "duplicate id"});
        for (const auto& s : strings(e["sources"])) covered.insert(s);
        checkEntry(e, root, strings(reg["definitions"]), out);
    }
    for (const auto& h : hits)
        if (!covered.count(h)) out.push_back({"consent.entry.unregistered", h, "a consent marker in a file no entry names"});
    std::sort(out.begin(), out.end());
    return out;
}

struct Parsed {
    Json value;
    Findings findings;  // empty when the text is JSON
};
Parsed parseRegister(const std::string& text) {
    auto j = Json::parse(text);
    if (!j.ok()) return {{}, {{"consent.entry.register", "register", j.error().message}}};
    return {j.value(), {}};
}

void print(const Findings& f) {
    for (const auto& x : f) std::printf("%s %s: %s\n", x.code.c_str(), x.subject.c_str(), x.reason.c_str());
}

void listing(const Json& reg) {
    int pending = 0, total = 0;
    for (const auto& e : reg["entries"].asArray()) {
        std::string order;
        for (const auto& c : strings(e["keyboard_order"])) order += (order.empty() ? "" : ">") + c;
        const std::string state = e["review"]["state"].asString();
        std::printf("%s route=%s default=%s focus=%s order=%s review=%s\n", e["id"].asString().c_str(), e["route"].asString().c_str(),
                    e["default_action"].asString().c_str(), e["initial_focus"].asString().c_str(), order.c_str(), state.c_str());
        ++total;
        pending += state == "pending" ? 1 : 0;
    }
    std::printf("pending: %d of %d\n", pending, total);
}

Json* entryOf(Json& reg, const std::string& id) {
    for (auto& e : reg["entries"].mutArray())
        if (e["id"].asString() == id) return &e;
    return nullptr;
}

bool expectOnly(const char* what, const Findings& f, const std::string& code, const std::string& subject) {
    const bool ok = f.size() == 1 && f[0].code == code && f[0].subject == subject;
    std::printf("%s plant %s: %s\n", ok ? "caught" : "MISSED", what, ok ? (code + " " + subject).c_str() : "unexpected findings below");
    if (!ok) print(f);
    return ok;
}

}  // namespace

MG_TEST_MAIN_ARGS(consent_entry_points_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: consent_entry_points_check ac01|ac02|ac03|list <repo-root>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path root = argv[2];
    const std::string text = readFile(root / "tests/resources/privacy/consent-entry-points.json");
    if (text.empty() || !fs::is_directory(root / "src")) {
        std::fprintf(stderr, "consent_entry_points_check: unreadable root %s\n", root.generic_string().c_str());
        return 2;
    }
    const Parsed parsed = parseRegister(text);
    if (!parsed.findings.empty()) {
        print(parsed.findings);
        return 1;
    }
    const Json reg = parsed.value;
    if (mode == "list") {
        listing(reg);
        return 0;
    }
    const std::set<std::string> hits = scanSources(root);
    if (mode == "ac01") {
        const Findings f = check(reg, root, hits);
        print(f);
        if (!f.empty()) return 1;
        listing(reg);
        std::printf("scanned src: %zu files with a consent marker, all registered or definitions\n", hits.size());
        std::printf("consent_entry_points_check: OK\n");
        return 0;
    }
    if (mode == "ac02") {
        bool ok = check(reg, root, hits).empty();
        const auto plant = [&](const char* what, const std::function<void(Json&)>& change, const std::string& code, const std::string& subject,
                               std::set<std::string> extraHits = {}) {
            Json copy = Json::parse(text).value();
            change(copy);
            std::set<std::string> h = hits;
            h.insert(extraHits.begin(), extraHits.end());
            ok = expectOnly(what, check(copy, root, h), code, subject) && ok;
        };
        plant("default allow", [](Json& r) { (*entryOf(r, "gui.consent_dialog.main_window"))["default_action"] = Json("allow"); },
              "consent.entry.preselected", "gui.consent_dialog.main_window");
        for (const char* key : {"enter", "escape", "close", "no_input"})
            plant((std::string(key) + " allows").c_str(), [key](Json& r) { (*entryOf(r, "gui.connect_claude"))[key] = Json("allow"); },
                  "consent.entry.preselected", "gui.connect_claude");
        plant("pointer only", [](Json& r) { (*entryOf(r, "gui.connect_claude"))["keyboard_flow"] = Json(JsonArray{}); }, "consent.entry.register",
              "gui.connect_claude");
        plant("wording too long", [](Json& r) { (*entryOf(r, "gui.connect_claude"))["wording"] = Json(std::string(2001, 'x')); },
              "consent.entry.wording", "gui.connect_claude");
        plant("focus moved to Use <model>", [](Json& r) {
            (*entryOf(r, "gui.connect_claude"))["later_focus"].mutArray()[0]["control"] = Json("connectClaudeUseOffered");
        }, "consent.entry.order", "gui.connect_claude");
        plant("second allow control focused first", [](Json& r) {
            (*entryOf(r, "gui.connect_claude"))["initial_focus"] = Json("connectClaudeUseOffered");
        }, "consent.entry.order", "gui.connect_claude");
        plant("local text not recorded", [](Json& r) {
            auto& t = (*entryOf(r, "gui.consent_dialog.studio_shell"))["other_texts"].mutArray();
            t.erase(t.begin());
        }, "consent.entry.wording", "gui.consent_dialog.studio_shell");
        plant("LAN text number 2", [](Json& r) {
            (*entryOf(r, "gui.consent_dialog.studio_shell"))["other_texts"].mutArray()[1]["text_version"] = Json(2);
        }, "consent.entry.wording", "gui.consent_dialog.studio_shell");
        plant("control that is not in the code", [](Json& r) {
            Json c = Json::object();
            c["id"] = Json("connectClaudeGone");
            c["role"] = Json("other");
            (*entryOf(r, "gui.connect_claude"))["controls"].mutArray().push_back(c);
        }, "consent.entry.stale", "gui.connect_claude");
        plant("command that is not in the code", [](Json& r) {
            (*entryOf(r, "factory.batch_consent"))["keyboard_flow"] = Json(JsonArray{Json("factory approve --plan-sha256 <hash>")});
        }, "consent.entry.stale", "factory.batch_consent");
        ok = expectOnly("unparsable file", parseRegister(text.substr(0, text.size() / 2)).findings, "consent.entry.register", "register") && ok;
        plant("allow focused first", [](Json& r) { (*entryOf(r, "gui.claude_code_consent"))["initial_focus"] = Json("allow"); },
              "consent.entry.order", "gui.claude_code_consent");
        plant("allow primary", [](Json& r) {
            Json& e = *entryOf(r, "gui.consent_dialog.provider_studio");
            e["prominence"]["consentAllow"] = Json("primary");
            e["prominence"]["consentDeny"] = Json("secondary");
        }, "consent.entry.prominence", "gui.consent_dialog.provider_studio");
        plant("no explicit flag", [](Json& r) { (*entryOf(r, "cli.studio_consent_record"))["explicit_flag"] = Json(""); },
              "consent.entry.preselected", "cli.studio_consent_record");
        plant("text version 3", [](Json& r) { (*entryOf(r, "gui.connect_claude"))["text_version"] = Json(3); },
              "consent.entry.wording", "gui.connect_claude");
        plant("entry without a marker", [](Json& r) {
            Json e = *entryOf(r, "cli.studio_consent_record");
            e["id"] = Json("cli.mcp_permission");
            e["sources"].mutArray().push_back(Json("src/cli_ws/mcp_main.cpp"));
            r["entries"].mutArray().push_back(e);
        }, "consent.entry.stale", "cli.mcp_permission");
        plant("removed entry", [](Json& r) {
            auto& a = r["entries"].mutArray();
            a.erase(std::remove_if(a.begin(), a.end(), [](const Json& e) { return e["id"].asString() == "cli.studio_consent_record"; }), a.end());
        }, "consent.entry.unregistered", "src/cli/studio/studio_provider.cpp");
        plant("schema 2", [](Json& r) { r["schema"] = Json("mg.consent.entry_points/2"); }, "consent.entry.register", "register");
        plant("unknown field", [](Json& r) { (*entryOf(r, "factory.batch_consent"))["grants"] = Json(true); }, "consent.entry.register",
              "factory.batch_consent");
        if (!ok) return 1;
        std::printf("consent_entry_points_check: OK\n");
        return 0;
    }
    if (mode == "ac03") {
        bool ok = check(reg, root, hits).empty();
        for (const auto& e : reg["entries"].asArray())  // a person's later review of the committed register must stay complete
            if (e["review"]["state"].asString() == "reviewed") {
                Findings f;
                checkReview(e, e["id"].asString(), f);
                ok = f.empty() && ok;
                print(f);
            }
        const auto review = [&](const char* what, Json r, const std::string& code) {
            Json copy = Json::parse(text).value();
            (*entryOf(copy, "gui.consent_dialog.main_window"))["review"] = std::move(r);
            const Findings f = check(copy, root, hits);
            const bool good = code.empty() ? f.empty() : expectOnly(what, f, code, "gui.consent_dialog.main_window");
            if (code.empty()) std::printf("%s %s\n", good ? "passes" : "FAILS", what);
            if (code.empty() && !good) print(f);
            ok = good && ok;
        };
        Json pending = Json::object();
        pending["state"] = Json("pending");
        review("all pending", pending, "");
        Json noDate = Json::object();
        noDate["state"] = Json("reviewed");
        noDate["reviewer_role"] = Json("research");
        noDate["outcome"] = Json("accepted");
        review("reviewed without date", noDate, "consent.entry.review");
        Json self = noDate;
        self["date"] = Json("2026-12-24");
        self["reviewer_role"] = Json("engineering");
        review("reviewed by the author's role", self, "consent.entry.review_not_independent");
        Json good = self;
        good["reviewer_role"] = Json("owner");
        review("complete independent review", good, "");
        if (!ok) return 1;
        std::printf("consent_entry_points_check: OK\n");
        return 0;
    }
    std::fprintf(stderr, "usage: consent_entry_points_check ac01|ac02|ac03|list <repo-root>\n");
    return 2;
}
