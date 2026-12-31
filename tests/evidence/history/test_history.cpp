// MG-2082: `mg_evidence history verify` and `history prov` on a planted revision store
// (specs/2082-mg-2082-evidence-checks-mg-evidence-system-create). The store is written with the product's own
// RevisionStore (MG-3632) in the work folder, then tampered with byte edits; nothing outside the work folder is read.
//
// MG-4168 (specs/4168-mg-4168-history-verify-title-sees-newest), mode `title`: with --title the check also covers every
// revision the title's own files name (pointers/<title>.json revision and prior, trusted/<title>.json revision); a
// named revision that is unreadable, of another title or not stored fails the check, and prov refuses it. Planted
// fault "the present filter": the same store without the title files (today's rule, records whose own title is T)
// says verified in every case. The title files are written in RevisionStore's pointer layout (pointerJson).
//
//   test_history <tamper|prov|title> <work folder>      exit 0 when every check holds
#include "canonjson.h"
#include "cli.h"
#include "files.h"

#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/revision_store.h"

#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <system_error>
#include <vector>

using namespace mgevidence;
using mg::Json;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

struct Run {
    int exit = 0;
    Json result;
    std::string code, message, text;
};

Run cli(std::vector<std::string> words) {
    words.push_back("--json");
    Run r;
    std::string err;
    r.exit = runCli(words, r.text, err);
    if (const auto doc = Json::parse(r.text); doc.ok()) {
        r.result = doc.value()["result"];
        if (doc.value()["error"].isObject()) {
            r.code = doc.value()["error"]["code"].asString();
            r.message = doc.value()["error"]["message"].asString();
        }
    }
    return r;
}

struct Planted {
    fs::path store;
    std::string original, step, final_, other;
};

mg::rev::Revision add(mg::rev::RevisionStore& st, const std::string& title, const std::string& kind,
                      const std::string& parent, const std::string& tag) {
    mg::rev::Revision r;
    r.title = title;
    r.kind = kind;
    r.parent = parent;
    r.pair.source = st.putArtifact("source of " + tag).value();
    r.pair.midi = st.putArtifact("midi of " + tag).value();
    auto a = st.addRevision(r);
    check(a.ok(), "plant " + tag);
    return a.ok() ? a.value() : r;
}

Planted plant(const fs::path& work) {
    Planted p;
    p.store = work / "store";
    mg::rev::RevisionStore st(p.store);
    p.original = add(st, "001", "original", "", "o").id;
    p.step = add(st, "001", "step", p.original, "s").id;
    p.final_ = add(st, "001", "final", p.step, "f").id;
    p.other = add(st, "002", "original", "", "x").id;
    return p;
}

fs::path revFile(const Planted& p, const std::string& id) { return p.store / "revisions" / (id + ".json"); }

const Json* rowOf(const Run& r, const std::string& id) {
    for (const auto& row : r.result["revisions"].asArray())
        if (row["id"].asString() == id) return &row;
    return nullptr;
}

bool hasCode(const Run& r, const std::string& id, const std::string& code) {
    const Json* row = rowOf(r, id);
    if (!row) return false;
    for (const auto& pr : (*row)["problems"].asArray())
        if (pr["code"].asString() == code) return true;
    return false;
}

Run verify(const Planted& p, const std::string& title = "") {
    std::vector<std::string> w = {"history", "verify", "--store", pathToUtf8(p.store)};
    if (!title.empty()) w.insert(w.end(), {"--title", title});
    return cli(w);
}

// The step's record with its alias changed: a body edit that keeps the parent link of its child in place.
std::string editedStep(const Planted& p) {
    std::string text = readBytes(revFile(p, p.step)).value_or("");
    const auto at = text.find("\"alias\"");
    check(at != std::string::npos, "the stored step has an alias member");
    const auto colon = text.find(':', at);
    const auto q1 = text.find('"', colon + 1), q2 = text.find('"', q1 + 1);
    return text.substr(0, q1 + 1) + "tampered" + text.substr(q2);
}

void tamper(const fs::path& work) {
    const Planted p = plant(work);
    Run r = verify(p);
    check(r.exit == 0 && r.result["outcome"].asString() == "verified", "the planted store verifies");
    check(r.result["counts"]["intact"].asInt() == 4, "4 intact revisions");

    // (a) the step's body edited in place
    const std::string original = readBytes(revFile(p, p.step)).value_or("");
    const std::string edited = editedStep(p);
    check(writeBytes(revFile(p, p.step), edited), "edit the step in place");
    r = verify(p);
    check(r.exit == 5 && r.result["outcome"].asString() == "failed", "an in-place body edit fails verification");
    check(hasCode(r, p.step, "digest_mismatch"), "the edited step reports digest_mismatch");
    check(hasCode(r, p.final_, "ancestor_broken"), "its child reports ancestor_broken");
    check(rowOf(r, p.original) && (*rowOf(r, p.original))["intact"].asBool(), "the original stays intact");
    // FR-006 negative control: a verifier that only checks that each parent id names a stored file would pass this.
    bool parentIdOnly = true;
    for (const std::string& id : {p.step, p.final_}) {
        const auto j = mg::exper::readJson(revFile(p, id));
        const std::string parent = j.ok() ? j.value()["parent"].asString() : "";
        std::error_code ec;
        parentIdOnly = parentIdOnly && (parent.empty() || fs::exists(revFile(p, parent), ec));
    }
    check(parentIdOnly, "control: a parent-id-only check would accept the in-place edit");

    // (b) the edited body renamed to its new digest (an honest-looking forged record)
    const auto j = Json::parse(edited);
    check(j.ok(), "the edited step parses");
    Json body = mg::exper::without(j.value(), "id");
    const std::string newId = mg::exper::digestOf(body);
    body["id"] = Json(newId);
    std::error_code ec;
    fs::remove(revFile(p, p.step), ec);
    check(writeBytes(revFile(p, newId), dumps(body, Form::Pretty)), "write the renamed step");
    r = verify(p);
    check(r.exit == 5, "a renamed body edit fails verification");
    check(hasCode(r, p.final_, "parent_missing"), "the child reports parent_missing");
    check(rowOf(r, newId) && (*rowOf(r, newId))["intact"].asBool(), "the renamed step is intact on its own");
    fs::remove(revFile(p, newId), ec);
    check(writeBytes(revFile(p, p.step), original), "restore the step");
    r = verify(p);
    check(r.exit == 0, "the restored store verifies again");

    // (c) an artifact byte changed
    const auto stepRec = mg::exper::readJson(revFile(p, p.step));
    const std::string midi = stepRec.ok() ? stepRec.value()["pair"]["midi_sha256"].asString() : "";
    const fs::path art = p.store / "artifacts" / midi;
    const std::string artBytes = readBytes(art).value_or("");
    check(writeBytes(art, artBytes + "x"), "change an artifact");
    r = verify(p);
    check(r.exit == 5 && hasCode(r, p.step, "artifact_changed"), "a changed artifact reports artifact_changed");
    check(hasCode(r, p.final_, "ancestor_broken"), "the descendant of that revision reports ancestor_broken");
    check(writeBytes(art, artBytes), "restore the artifact");

    // (d) the title filter
    r = verify(p, "001");
    check(r.exit == 0 && r.result["counts"]["revisions"].asInt() == 3 && !rowOf(r, p.other), "--title 001 lists 3 revisions");
    // (e) a store that is not a folder
    r = cli({"history", "verify", "--store", pathToUtf8(work / "missing")});
    check(r.exit == 3 && r.code == "evidence.io.store", "a missing store is exit 3");
}

void prov(const fs::path& work) {
    const Planted p = plant(work);
    const fs::path out = work / "prov.json";
    Run r = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001", "--out", pathToUtf8(out)});
    check(r.exit == 0, "export of an intact title succeeds");
    const Json& d = r.result;
    const std::set<std::string> allowed = {"prefix", "entity", "wasDerivedFrom", "hadMember"};
    for (const auto& [k, v] : d.asObject()) check(allowed.count(k) > 0, "PROV-JSON member " + k);
    int revs = 0, arts = 0;
    for (const auto& [k, v] : d["entity"].asObject()) {
        if (k.rfind("mgrev:", 0) == 0) ++revs, check(v["prov:type"].asString() == "mg:revision", "revision entity type");
        else if (k.rfind("mgart:", 0) == 0) ++arts, check(v["prov:type"].asString() == "mg:artifact", "artifact entity type");
        else check(false, "unexpected entity " + k);
    }
    check(revs == 3 && arts == 6, "3 revision entities and 6 artifact entities (got " + std::to_string(revs) + ", " + std::to_string(arts) + ")");
    std::set<std::pair<std::string, std::string>> links;
    for (const auto& [k, v] : d["wasDerivedFrom"].asObject()) {
        check(v["prov:type"].asString() == "prov:Revision", "derivation type");
        links.insert({v["prov:generatedEntity"].asString(), v["prov:usedEntity"].asString()});
    }
    check(links == std::set<std::pair<std::string, std::string>>{{"mgrev:" + p.step, "mgrev:" + p.original},
                                                                {"mgrev:" + p.final_, "mgrev:" + p.step}},
          "derivations are step<-original and final<-step");
    check(d["hadMember"].asObject().size() == 6, "one hadMember per (revision, artifact)");
    for (const auto& [k, v] : d["hadMember"].asObject())
        check(v.contains("prov:collection") && v.contains("prov:entity") && v.asObject().size() == 2, "hadMember keys");
    check(readBytes(out).value_or("") == dumps(d, Form::Pretty), "--out holds the exported document");
    Run again = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001"});
    check(again.text == r.text, "the export is byte-identical twice");
    // a tampered store is refused and nothing is written
    const std::string text = readBytes(revFile(p, p.original)).value_or("");
    check(writeBytes(revFile(p, p.original), text + " "), "tamper the original");
    std::string bytes = readBytes(revFile(p, p.original)).value_or("");
    bytes.insert(bytes.find("\"title\""), "\"note\": 1, ");
    check(writeBytes(revFile(p, p.original), bytes), "add a member to the original");
    const fs::path out2 = work / "prov-broken.json";
    r = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001", "--out", pathToUtf8(out2)});
    std::error_code ec;
    check(r.exit == 5 && r.code == "evidence.validation.history" && !fs::exists(out2, ec), "a tampered title is refused, no file");
    r = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "003"});
    check(r.exit == 5 && r.code == "evidence.validation.history", "an empty title is refused");
}

// ---- MG-4168 ----

void writeTitleFile(const fs::path& store, const std::string& folder, const std::string& revision,
                    const std::string& prior) {
    Json j = Json::object();
    j["schema"] = Json("mg.revision.pointer/1");
    j["title"] = Json("001");
    j["revision"] = Json(revision);
    j["prior"] = Json(prior);
    j["generation"] = Json(1);
    j["verified"] = Json(true);
    j["available"] = Json(true);
    std::error_code ec;
    fs::create_directories(store / folder, ec);
    check(writeBytes(store / folder / "001.json", dumps(j, Form::Pretty)), "write " + folder + "/001.json");
}

std::map<std::string, std::string> snapshot(const fs::path& store) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(store, ec))
        if (e.is_regular_file(ec)) out[pathToUtf8(e.path().lexically_relative(store))] = readBytes(e.path()).value_or("");
    return out;
}

// Today's rule: the same verify with the title files moved aside, so only the records' own titles choose the rows.
Run presentFilter(const Planted& p) {
    std::error_code ec;
    const fs::path aside = p.store.parent_path() / "aside";
    fs::remove_all(aside, ec);
    fs::create_directories(aside, ec);
    for (const char* d : {"pointers", "trusted"})
        if (fs::exists(p.store / d, ec)) fs::rename(p.store / d, aside / d, ec);
    Run r = verify(p, "001");
    for (const char* d : {"pointers", "trusted"})
        if (fs::exists(aside / d, ec)) fs::rename(aside / d, p.store / d, ec);
    return r;
}

std::string detailOf(const Run& r, const std::string& id, const std::string& code) {
    const Json* row = rowOf(r, id);
    if (!row) return "";
    for (const auto& pr : (*row)["problems"].asArray())
        if (pr["code"].asString() == code) return pr["detail"].asString();
    return "";
}

void title(const fs::path& work) {
    const Planted p = plant(work);
    writeTitleFile(p.store, "pointers", p.final_, p.step);
    writeTitleFile(p.store, "trusted", p.original, "");

    // AC-3: an intact title gives today's bytes, verify and prov
    Run now = verify(p, "001");
    Run old = presentFilter(p);
    check(now.exit == 0 && now.result["counts"]["revisions"].asInt() == 3, "the intact title verifies with 3 rows");
    check(now.text == old.text, "an intact title's verify output is byte-identical to today's rule");
    const auto provNow = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001"});
    check(provNow.exit == 0, "an intact title exports");
    {
        std::error_code ec;
        const fs::path aside = work / "aside2";
        fs::create_directories(aside, ec);
        fs::rename(p.store / "pointers", aside / "pointers", ec);
        fs::rename(p.store / "trusted", aside / "trusted", ec);
        const auto provOld = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001"});
        fs::rename(aside / "pointers", p.store / "pointers", ec);
        fs::rename(aside / "trusted", p.store / "trusted", ec);
        check(provNow.text == provOld.text, "an intact title's prov output is byte-identical to today's rule");
    }

    struct Case {
        std::string name, row, code, source;
        int revisions, broken;  // MG-4168 T012: the counts the person reads; the rest of the rows are intact
        std::function<void()> plantIt, undo;
    };
    const std::string missing(64, 'f');
    const std::string finalBytes = readBytes(revFile(p, p.final_)).value_or("");
    const std::string pointerBytes = readBytes(p.store / "pointers" / "001.json").value_or("");
    const auto restore = [&] {
        check(writeBytes(revFile(p, p.final_), finalBytes), "restore the final revision");
        check(writeBytes(p.store / "pointers" / "001.json", pointerBytes), "restore the pointer");
        writeTitleFile(p.store, "trusted", p.original, "");
    };
    std::vector<Case> cases = {
        {"(a) the newest revision is unreadable", p.final_, "anchor", "named by pointers/001.json revision", 3, 1,
         [&] { check(writeBytes(revFile(p, p.final_), "not json"), "break the final revision"); }, restore},
        {"(b) the newest revision holds another title", p.other, "title_mismatch",
         "holds title 002; named by pointers/001.json revision", 4, 1,
         [&] { writeTitleFile(p.store, "pointers", p.other, p.final_); }, restore},
        {"(c) the newest revision is not stored", missing, "anchor_missing", "named by pointers/001.json revision", 4, 1,
         [&] { writeTitleFile(p.store, "pointers", missing, p.final_); }, restore},
        {"(d) the prior is not stored", missing, "anchor_missing", "named by pointers/001.json prior", 4, 1,
         [&] { writeTitleFile(p.store, "pointers", p.final_, missing); }, restore},
        {"(e) the pointer file is not JSON", "pointers/001.json", "anchor_unreadable", "the title file is not a JSON object", 4, 1,
         [&] { check(writeBytes(p.store / "pointers" / "001.json", "{"), "break the pointer file"); }, restore},
        {"(g) the trusted original is not stored", missing, "anchor_missing", "named by trusted/001.json revision", 4, 1,
         [&] { writeTitleFile(p.store, "trusted", missing, ""); }, restore},
    };
    int caught = 0;
    for (auto& c : cases) {
        c.plantIt();
        const auto before = snapshot(p.store);
        Run r = verify(p, "001");
        check(r.exit == 5 && r.result["outcome"].asString() == "failed", c.name + ": verify fails (exit 5)");
        check(hasCode(r, c.row, c.code), c.name + ": the row " + c.row + " carries " + c.code);
        check(detailOf(r, c.row, c.code) == c.source, c.name + ": the detail is '" + c.source + "' (got '" +
                                                           detailOf(r, c.row, c.code) + "')");
        const auto n = [&](const char* k) { return static_cast<int>(r.result["counts"][k].asInt()); };
        check(n("revisions") == c.revisions && n("broken") == c.broken && n("intact") == c.revisions - c.broken,
              c.name + ": counts are " + std::to_string(c.revisions) + " revisions, " + std::to_string(c.broken) + " broken (got " +
                  std::to_string(n("revisions")) + " revisions, " + std::to_string(n("intact")) + " intact, " +
                  std::to_string(n("broken")) + " broken)");
        if (c.code == "anchor") check(hasCode(r, c.row, "unreadable"), c.name + ": the record's own problem comes too");
        const fs::path out = work / "prov-case.json";
        Run pr = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", "001", "--out", pathToUtf8(out)});
        std::error_code ec;
        check(pr.exit == 5 && pr.code == "evidence.validation.history" && !fs::exists(out, ec),
              c.name + ": prov refuses and writes no file");
        const std::string said = "title 001 does not verify (" + std::to_string(c.broken) + " broken revisions); nothing exported";
        check(pr.message == said, c.name + ": prov says '" + said + "' (got '" + pr.message + "')");
        check(snapshot(p.store) == before, c.name + ": the store is unchanged (read-only)");
        Run o = presentFilter(p);
        if (o.exit == 0 && o.result["outcome"].asString() == "verified") ++caught;
        else check(false, c.name + ": control: today's rule would say verified");
        std::cout << c.name << ": failed as expected\n";
        c.undo();
    }
    check(caught == static_cast<int>(cases.size()), "the present filter says verified in every case");
    if (caught == static_cast<int>(cases.size())) std::cout << "planted fault (the present filter): caught\n";
    check(verify(p, "001").exit == 0, "the restored store verifies again");

    // FR-008: unsafe titles are usage errors for verify and prov
    for (const std::string t : {"", "../001", "a/b", "a\\b", "a:b", ".", ".."}) {
        Run v = cli({"history", "verify", "--store", pathToUtf8(p.store), "--title", t});
        Run pv = cli({"history", "prov", "--store", pathToUtf8(p.store), "--title", t});
        check(v.exit == 2 && v.code == "evidence.usage.argument", "verify refuses the title '" + t + "'");
        check(v.message == "--title is not a plain title name" && pv.message == v.message,
              "the refusal of the title '" + t + "' reads '--title is not a plain title name' (got '" + v.message + "' and '" + pv.message + "')");
        check(pv.exit == 2 && pv.code == "evidence.usage.argument", "prov refuses the title '" + t + "'");
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string name = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (name == "tamper") tamper(work);
    else if (name == "prov") prov(work);
    else if (name == "title") title(work);
    else return 2;
    if (failures == 0) std::cout << "history " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
