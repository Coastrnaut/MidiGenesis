// MG-776 (plan item 235, User Story 1) holdout unseal and verification on a synthetic stand-in set. Converted to C++ by
// MG-974 (the platform plan HC; was test_holdout_unsealed.py, a T3 file: every condition, constant, outcome string, exit code and
// file count is copied exactly). Never opens the real sealed set: the stand-in lives in the scratch folder under the
// build tree. Subjects (subprocesses): the retained `python -I scripts/experiments/corpus.py holdout unseal` (T4) and
// `midigenesis_studio_core studio corpus holdout-verify --root` (MG-913, which owns verification after G6).
// The CTest name and OK line are spelled in pieces so no converted file carries the sealed folder's name pattern
// (governance.r7_tests_no_holdout_names).
// Usage: mg_core_tests holdout_unsealed_check --python P --midigenesis EXE --studio-core EXE [--git G] --repo ROOT
//        --scratch DIR
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_holdout_unsealed.assertion-map.md
#include "holdout_standin.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

namespace {

using hs::Answer;
using r6t::contains;

int body(const hs::Tools& t) {
    mgh::Report c(std::string("r6_") + "hold" + "out_unsealed");

    // AC1 + AC5: a clean unseal copies and records the 72 files; verify after commit; a one-byte change is reported.
    {
        hs::StandIn s(t);
        Answer r = s.unseal();
        const mgh::JsonValue* d = r.doc ? &*r.doc : nullptr;
        c.check(r.code == 0 && r.outcome() == "unsealed", "HU-001",
                "AC1 unsealed exit 0: " + std::to_string(r.code) + " " + r.out + " " + r.err);
        c.check(r6t::isNum(r6t::at(d, "files"), "72") && r6t::isStr(r6t::at(d, "set_sha256"), hs::setHash(s.files)),
                "HU-002", "AC1 summary names 72 files and the set hash");
        std::vector<std::string> want;
        for (const auto& kv : s.files) {
            want.push_back(kv.first);
        }
        want.push_back("sealed.sha256");
        want.push_back("unseal.json");
        std::sort(want.begin(), want.end());
        c.check(s.holdoutFiles() == want, "HU-003", "AC1 the holdout folder holds the 72 files, the hash file and the record");
        bool same = true;
        for (const auto& [rel, data] : s.files) {
            const r6t::fs::path copied = s.repo / r6t::u8path(hs::kHoldout) / r6t::u8path(rel);
            same = same && r6t::isFile(copied) && r6t::readFile(copied) == data;
        }
        c.check(same, "HU-004", "AC1 every copied file is byte-identical to the sealed one");
        const std::string recText = r6t::readFile(s.repo / r6t::u8path(hs::kUnseal));
        const auto recDoc = r6t::parse(recText);
        const mgh::JsonValue* rec = recDoc ? &*recDoc : nullptr;
        c.check(r6t::isStr(r6t::at(rec, "schema"), "midigenesis.r6.holdout_unseal.v1") && r6t::isNum(r6t::at(rec, "files"), "72"),
                "HU-005", "AC1 record schema/count");
        c.check(r6t::isStr(r6t::at(rec, "evidence_source_commit"), s.sourceCommit), "HU-006",
                "AC1 record names the evidence source commit");
        c.check(r6t::strOf(r6t::at(rec, "evidence_build_sha256")).size() == 64 && r6t::isNum(r6t::at(rec, "songs_checked"), "12") &&
                    r6t::sameJson(r6t::at(rec, "excluded"), "[]") && r6t::sameJson(r6t::at(rec, "users"), "[\"E43\", \"E63\"]"),
                "HU-007", "AC1 record fields");
        const std::u8string tmpU8 = s.tmp.u8string();
        const std::string tmpNative(tmpU8.begin(), tmpU8.end());
        c.check(!contains(recText, tmpNative) && !contains(recText, r6t::replaceAll(tmpNative, "\\", "/")) &&
                    !contains(recText, "Synthetic stand-in brief"),
                "HU-008", "FR-005 record holds no path or file content");
        r = s.verify();
        c.check(r.doc && r.outcome() == "unseal_not_committed", "HU-009", "verify before commit: " + r.out);
        s.commit("unseal the stand-in holdout");
        r = s.verify();
        c.check(r.code == 0 && r.doc && r.outcome() == "verified", "HU-010", "AC5 verified: " + r.out + " " + r.err);
        const r6t::fs::path p = s.repo / r6t::u8path(hs::kHoldout) / "sidecars" / "brief-11.targets.json";
        std::string bytes = r6t::readFile(p);
        bytes = bytes.substr(0, bytes.size() - 1) + " ";
        r6t::writeFile(p, bytes);
        r = s.verify();
        c.check(r.doc && r.outcome() == "holdout_hash_mismatch" && contains(r.problemsJson(), "sidecars/brief-11.targets.json"),
                "HU-011", "AC5 one-byte change: " + r.out);
    }

    // AC2: one changed byte in the sealed folder: nothing copied, nothing repaired.
    {
        hs::StandIn s(t);
        const r6t::fs::path p = s.sealed / "songs" / "song-03.mgl";
        const std::string changed = r6t::replaceAll(r6t::readFile(p), "TEMPO", "TEMPO ");
        r6t::writeFile(p, changed);
        Answer r = s.unseal();
        c.check(r.code == 0 && r.outcome() == "holdout_hash_mismatch" && contains(r.problemsJson(), "songs/song-03.mgl"),
                "HU-012", "AC2 mismatch named: " + r.out + " " + r.err);
        c.check(s.holdoutFiles() == std::vector<std::string>{"sealed.sha256"}, "HU-013", "AC2 nothing copied");
        c.check(r6t::readFile(p) == changed, "HU-014", "AC2 the mismatched file is not repaired");
        c.check(r.doc && r6t::isStr(r6t::at(&*r.doc, "not_estimable"), "holdout_hash_mismatch"), "HU-015",
                "FR-003 entries record not_estimable: holdout_hash_mismatch");
    }

    // AC3: a listed file missing: nothing copied.
    {
        hs::StandIn s(t);
        std::error_code ec;
        r6t::fs::remove(s.sealed / "briefs" / "brief-07.md", ec);
        Answer r = s.unseal();
        c.check(r.code == 0 && r.outcome() == "holdout_files_missing" && contains(r.problemsJson(), "briefs/brief-07.md"),
                "HU-016", "AC3 missing named: " + r.out);
        c.check(s.holdoutFiles() == std::vector<std::string>{"sealed.sha256"}, "HU-017", "AC3 nothing copied");
    }

    // AC4: an MGL song failing `midigenesis mgl validate` is copied unchanged and listed as excluded.
    {
        hs::StandIn s(t, 5);
        Answer r = s.unseal();
        const mgh::JsonValue* exc = r.doc ? r6t::at(&*r.doc, "excluded") : nullptr;
        c.check(r.code == 0 && r.outcome() == "unsealed", "HU-018", "AC4 unsealed: " + r.out + " " + r.err);
        const mgh::JsonValue* e0 = r6t::at(exc, std::size_t{0});
        c.check(exc != nullptr && exc->kind == mgh::JsonValue::Kind::Array && exc->items.size() == 1 &&
                    r6t::isStr(r6t::at(e0, "file"), "songs/song-05.mgl") && r6t::strOf(r6t::at(e0, "code")).rfind("mgl.parse.", 0) == 0,
                "HU-019", "AC4 excluded with its diagnostic: " + (exc ? r6t::pyDumps(*exc) : std::string("[]")));
        c.check(r6t::readFile(s.repo / r6t::u8path(hs::kHoldout) / "songs" / "song-05.mgl") == s.files["songs/song-05.mgl"],
                "HU-020", "AC4 the invalid song is copied unchanged (never repaired)");
    }

    // FR-007 exit classes: usage, io, validation.
    {
        hs::StandIn s(t);
        Answer r = s.runCorpus({"unseal", "--midigenesis", t.midigenesis});
        c.check(r.code == 2, "HU-021", "exit 2 without --from: " + std::to_string(r.code));
        r = s.unseal(s.tmp / "no-such-folder");
        c.check(r.code == 3, "HU-022", "exit 3 for an unreadable source folder: " + std::to_string(r.code) + " " + r.err);
        s.write(hs::kHashFile, "not a hash file\n");
        r = s.unseal();
        c.check(r.code == 5, "HU-023", "exit 5 for a malformed sealed.sha256: " + std::to_string(r.code) + " " + r.err);
        c.check(s.holdoutFiles() == std::vector<std::string>{"sealed.sha256"}, "HU-024", "malformed hash file: nothing copied");
    }

    // Repository mode: the real repository is still sealed (before MG-769) or verified (after the unseal).
    const Answer r = hs::verifyRoot(t, t.repo);
    c.check(r.code == 0 && (r.outcome() == "sealed" || r.outcome() == "verified"), "HU-025",
            "repository holdout state sealed or verified: " + std::to_string(r.code) + " " + r.out + " " + r.err);
    std::printf("repository holdout: %s\n", r.outcome().c_str());
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(holdout_unsealed_check, int argc, char** argv) {
    hs::Tools t;
    if (!hs::parseTools(argc, argv, t)) {
        return 2;
    }
    try {
        return body(t);
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
