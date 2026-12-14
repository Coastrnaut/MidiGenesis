// MG-672 (R6-160) governance.r6_critique_stored_corpus: the stored Round 5 critique subset
// (tests/r6/critique/stored/manifest.json) is regenerated from the corpus loader's records and must equal the committed
// manifest (CRLF-normalised). Every item carries a non-empty fact list, a source sha256 and an item sha256 that match the
// files the loader hands out, and a census row the loader yields; every MG-642 stage record and every census source is
// selected or listed as not selected with a reason. Planted failures on copies (empty facts, missing or wrong source
// hash, wrong item hash, unknown record or source, n_items mismatch) are reported; the builder sources include no
// network header (a planted copy including one is caught); the single-reader rule of MG-664 holds; the manifest carries
// no request id, reply, prompt or hand label field.
// Converted to C++ by MG-974 (the platform plan HC; was test_critique_stored_corpus.py). Subject: `midigenesis_studio_core studio
// corpus read` (MG-913) as a subprocess plus the test-only builder stored_builder.cpp (port of stored_subset.py).
// Skip rule computed by the test (corpus.py missing_local_sources): with any listed recorded source absent, the old skip
// line is printed byte for byte and the program exits 0 (CTest SKIP_REGULAR_EXPRESSION).
// Usage: mg_core_tests critique_stored_check STUDIO_EXE CMAKE_EXE REPO_ROOT WORK_DIR [CORPUS_ROOT]
//   CORPUS_ROOT (default REPO_ROOT) holds the recorded sources, the census and the manifest (evidence runs use a
//   synthetic mirror).
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_critique_stored_corpus.assertion-map.md
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"
#include "stored_builder.h"

#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;
using r6t::contains;
using r6t::strOf;

const char* const kManifest = "tests/r6/critique/stored/manifest.json";
const std::set<std::string> kForbidden = {"request_id", "idempotency_key", "reply", "reply_text", "prompt", "prompt_text",
                                          "transcript", "api_key", "support", "supported", "faithful", "verdict", "quality"};

void keysOf(const JsonValue& v, std::set<std::string>& out) {
    if (v.kind == JsonValue::Kind::Object) {
        for (const auto& [k, m] : v.members) {
            out.insert(k);
            keysOf(m, out);
        }
    } else if (v.kind == JsonValue::Kind::Array) {
        for (const auto& i : v.items) {
            keysOf(i, out);
        }
    }
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) {
        s += x + "; ";
    }
    return s;
}

bool anyHas(const std::vector<std::string>& probs, const std::string& a, const std::string& b) {
    for (const auto& p : probs) {
        if (contains(p, a) && contains(p, b)) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> singleReader(const std::string& cmake, const fs::path& repo, const fs::path& work) {
    const r6t::Proc p = r6t::run(cmake, {"-DROOT=" + r6t::text(repo), "-DWORK=" + r6t::text(work), "-P",
                                         r6t::text(repo / "tests/governance/portability/corpus_single_reader_test.cmake")});
    std::vector<std::string> out;
    if (p.code != 0) {
        out.push_back("scan exit " + std::to_string(p.code));
    }
    std::istringstream in(p.out + "\n" + p.err);
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("FAIL ", 0) == 0) {
            out.push_back(line);
        }
    }
    return out;
}

int body(const std::string& studio, const std::string& cmake, const fs::path& repo, const fs::path& root, const fs::path& work) {
    mgh::Report c("critique stored corpus");
    stored::Corpus corpus;
    std::string err;
    if (!c.check(stored::readCorpus(studio, root, corpus, err), "CS-001", "the loader reads the corpus: " + err)) {
        return c.finish();
    }
    const fs::path manifestPath = root / kManifest;
    const std::string committedText = r6t::lf(r6t::readFile(manifestPath));
    const auto committedOpt = r6t::parse(committedText);
    if (!c.check(r6t::isFile(manifestPath) && committedOpt.has_value(), "CS-002", "manifest.json missing or not JSON")) {
        return c.finish();
    }
    const JsonValue committed = *committedOpt;

    // Manifest.test_regenerated_equals_committed
    std::string regenerated;
    try {
        regenerated = stored::dumps(stored::build(corpus));
    } catch (const std::exception& e) {
        regenerated = std::string("build failed: ") + e.what();
    }
    c.check(regenerated == committedText, "CS-003", "manifest differs from its regeneration; run stored_subset.py write");

    // Manifest.test_valid
    const auto probs = stored::validate(committed, corpus);
    c.check(probs.empty(), "CS-004", "validate: " + join(probs));

    // Manifest.test_items_fields_and_count
    const JsonValue* items = at(&committed, "items");
    const std::size_t nItems = items != nullptr ? items->items.size() : 0;
    c.check(r6t::numOf(at(&committed, "n_items")) == static_cast<double>(nItems), "CS-005", "n_items equals the items");
    c.check(nItems > 0, "CS-006", "at least one item");
    std::set<std::string> recIds;
    for (std::size_t i = 0; i < nItems; ++i) {
        recIds.insert(strOf(at(at(&items->items[i], "census_row"), "record_id")));
    }
    c.check(r6t::numOf(at(&committed, "n_critique_texts")) == static_cast<double>(recIds.size()), "CS-007",
            "n_critique_texts equals the distinct record ids");
    c.check(strOf(at(&committed, "small_n_note")).find_first_not_of(" \t\r\n") != std::string::npos, "CS-008",
            "small_n_note present");
    c.check(r6t::isNum(at(&committed, "provider_calls"), "0"), "CS-009", "provider_calls 0");
    c.check(r6t::isNum(at(&committed, "usd"), "0"), "CS-010", "usd 0");
    bool fieldsOk = true, labelsOk = true;
    std::string fieldMsg;
    for (std::size_t i = 0; i < nItems; ++i) {
        const JsonValue& it = items->items[i];
        for (const char* k : {"census_row", "source_path", "source_sha256", "item_sha256", "facts", "label", "redaction_note"}) {
            const JsonValue* v = at(&it, k);
            const bool present = v != nullptr && v->kind != JsonValue::Kind::Null &&
                                 !(v->kind == JsonValue::Kind::String && v->text.empty()) &&
                                 !(v->kind == JsonValue::Kind::Array && v->items.empty()) &&
                                 !(v->kind == JsonValue::Kind::Object && v->members.empty());
            if (!present) {
                fieldsOk = false;
                fieldMsg += strOf(at(&it, "id")) + ": " + k + " missing; ";
            }
        }
        if (strOf(at(&it, "label")).rfind("recorded ", 0) != 0) {
            labelsOk = false;
        }
    }
    c.check(fieldsOk, "CS-011", fieldMsg);
    c.check(labelsOk, "CS-012", "every label starts with 'recorded '");

    // Manifest.test_cited_ids
    bool citedOk = true, unmatchedOk = true;
    for (std::size_t i = 0; i < nItems; ++i) {
        const JsonValue& it = items->items[i];
        std::set<std::string> ids, um;
        for (const auto& f : at(&it, "facts")->items) {
            ids.insert(strOf(at(&f, "id")));
        }
        std::vector<std::string> umList;
        for (const auto& u : at(&it, "unmatched_fact_ids")->items) {
            um.insert(strOf(&u));
            umList.push_back(strOf(&u));
        }
        std::set<std::string> diff;
        for (const auto& cv : at(&it, "cited_fact_ids")->items) {
            if (!ids.count(strOf(&cv)) && !um.count(strOf(&cv))) {
                citedOk = false;
            }
            if (!ids.count(strOf(&cv))) {
                diff.insert(strOf(&cv));
            }
        }
        if (std::vector<std::string>(diff.begin(), diff.end()) != umList) {
            unmatchedOk = false;
        }
    }
    c.check(citedOk, "CS-013", "every cited id is a fact id or listed unmatched");
    c.check(unmatchedOk, "CS-014", "unmatched_fact_ids equals the sorted cited ids absent from the facts");

    // Manifest.test_item_object_reads_and_verifies
    bool objOk = true;
    std::string objMsg;
    for (std::size_t i = 0; i < nItems; ++i) {
        JsonValue obj;
        std::string e;
        if (!stored::itemObject(items->items[i], corpus, obj, e) || obj.kind != JsonValue::Kind::Object) {
            objOk = false;
            objMsg += e + "; ";
        }
    }
    c.check(objOk, "CS-015", "item_object reads and verifies every item: " + objMsg);

    // Manifest.test_not_selected_coverage
    std::set<std::pair<std::string, std::string>> listed;
    bool reasonsOk = true;
    if (const JsonValue* ns = at(&committed, "not_selected")) {
        for (const auto& n : ns->items) {
            listed.insert({strOf(at(&n, "level")), strOf(at(&n, "id"))});
            if (strOf(at(&n, "reason")).find_first_not_of(" \t\r\n") == std::string::npos) {
                reasonsOk = false;
            }
        }
    }
    c.check(reasonsOk, "CS-016", "every not_selected row has a reason");
    bool recordsCovered = true, sourcesCovered = true;
    std::set<std::string> selSources;
    for (std::size_t i = 0; i < nItems; ++i) {
        selSources.insert(strOf(at(at(&items->items[i], "census_row"), "source")));
    }
    for (const auto& r : corpus.records) {
        if (r6t::isStr(at(&r, "kind"), "stage") && !recIds.count(strOf(at(&r, "id"))) &&
            !listed.count({"record", strOf(at(&r, "id"))})) {
            recordsCovered = false;
        }
    }
    const auto census = r6t::parse(r6t::readFile(root / stored::kCensusFile));
    if (const JsonValue* srcs = census ? at(&*census, "sources") : nullptr) {
        for (const auto& [sid, v] : srcs->members) {
            if (!selSources.count(sid) && !listed.count({"source", sid})) {
                sourcesCovered = false;
            }
        }
    } else {
        sourcesCovered = false;
    }
    c.check(recordsCovered, "CS-017", "every stage record selected or listed");
    c.check(sourcesCovered, "CS-018", "every census source selected or listed");

    // Manifest.test_no_forbidden_fields
    std::set<std::string> keys;
    keysOf(committed, keys);
    std::string bad;
    for (const auto& k : keys) {
        if (kForbidden.count(k)) {
            bad += k + " ";
        }
    }
    c.check(bad.empty(), "CS-019", "forbidden fields: " + bad);

    // Planted: each mutation on a copy of the committed manifest's first item must be reported.
    const std::string iid = nItems > 0 ? strOf(at(&items->items[0], "id")) : std::string("?");
    const auto planted = [&](const std::function<void(JsonValue&)>& mutate) {
        JsonValue m = committed;
        if (!m.members["items"].items.empty()) {
            mutate(m.members["items"].items[0]);
        }
        return stored::validate(m, corpus);
    };
    auto p = planted([](JsonValue& it) { it.members["facts"] = r6t::J("[]"); });
    c.check(anyHas(p, iid, "fact"), "CS-020", "planted empty facts reported: " + join(p));
    p = planted([](JsonValue& it) { it.members.erase("source_sha256"); });
    c.check(anyHas(p, iid, "source_sha256"), "CS-021", "planted missing source hash reported: " + join(p));
    p = planted([](JsonValue& it) { it.members["source_sha256"] = r6t::str(std::string(64, '0')); });
    c.check(anyHas(p, iid, "source_sha256"), "CS-022", "planted wrong source hash reported: " + join(p));
    p = planted([](JsonValue& it) { it.members["item_sha256"] = r6t::str(std::string(64, '0')); });
    c.check(anyHas(p, iid, "item_sha256"), "CS-023", "planted wrong item hash reported: " + join(p));
    p = planted([](JsonValue& it) { it.members["census_row"].members["record_id"] = r6t::str("stage:MG-642:planted:S5z"); });
    c.check(anyHas(p, iid, "census"), "CS-024", "planted unknown record reported: " + join(p));
    p = planted([](JsonValue& it) { it.members["census_row"].members["source"] = r6t::str("planted-source"); });
    c.check(anyHas(p, iid, "census"), "CS-025", "planted unknown source reported: " + join(p));
    {
        JsonValue m = committed;
        m.members["n_items"] = r6t::num(static_cast<long long>(nItems) + 1);
        c.check(anyHas(stored::validate(m, corpus), "n_items", "n_items"), "CS-026", "planted n_items mismatch reported");
    }

    // Offline: the builder sources include no network header; a planted copy including one is caught.
    const std::vector<fs::path> builder = {repo / "tests/r6/corpus/critique_stored/stored_builder.cpp",
                                           repo / "tests/r6/corpus/critique_stored/stored_builder.h"};
    const auto uses = stored::networkUses(builder);
    c.check(uses.empty(), "CS-027", "builder network includes: " + join(uses));
    const fs::path plantedSrc = work / "planted.cpp";
    r6t::writeFile(plantedSrc, "#include <winsock2.h>\n" + r6t::readFile(builder[0]));
    const auto caught = stored::networkUses({plantedSrc});
    c.check(caught.size() == 1 && contains(caught[0], "winsock"), "CS-028", "planted network include caught: " + join(caught));

    // Offline.test_single_reader_rule
    const auto readers = singleReader(cmake, repo, work / "scan");
    std::string src;
    for (const auto& b : builder) {
        src += r6t::replaceAll(r6t::readFile(b), "\\", "/");
    }
    c.check(readers.empty() && !contains(src, std::string(".autonomy/") + "evidence"), "CS-029",
            "single reader holds and the builder names no evidence folder: " + join(readers));
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(critique_stored_check, int argc, char** argv) {
    if (argc != 5 && argc != 6) {
        std::printf("usage: mg_core_tests critique_stored_check STUDIO_EXE CMAKE_EXE REPO_ROOT WORK_DIR [CORPUS_ROOT]\n");
        return 2;
    }
    const fs::path repo = r6t::u8path(argv[3]);
    const fs::path root = argc == 6 ? r6t::u8path(argv[5]) : repo;
    const auto missing = r6t::missingLocalSources(root);
    if (!missing.empty()) {  // owner 2026-12-05: recorded evidence is local only (not in git)
        std::printf("critique stored corpus: SKIPPED (local evidence not available: %d recorded source(s), first %s)\n",
                    static_cast<int>(missing.size()), missing[0].c_str());
        return 0;
    }
    try {
        const fs::path work = r6t::u8path(argv[4]);
        r6t::removeTree(work);
        fs::create_directories(work);
        const int rc = body(argv[1], argv[2], repo, root, work);
        if (rc == 0) {
            r6t::removeTree(work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
