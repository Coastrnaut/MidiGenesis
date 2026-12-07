#pragma once
// MG-928 (Round 7 G5b): the MG-713 audit of the frozen brief paraphrase set, ported from scripts/experiments/
// validity.py (number_words, mentions, audit_paraphrase, brief_text, para_target_problems and the manifest hash rule
// of para_files/para_set_problems). The canonical mentions are matched by a scanner equivalent to the Python regular
// expressions (lookbehinds included) on ASCII text; bytes >= 0x80 count as word characters. Generation of the
// paraphrases is not ported (the set is frozen). Contract:
// specs/928-mg-928-studio-validity-paraphrase-audit/contracts/validity-commands-cli.md. Qt-free, no I/O.
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::paraphrase {

// English words for 0..200 without "and" (124 -> "one hundred twenty-four").
std::string numberWords(int n);
// The sorted canonical mention tokens of a brief text (metre:, key:, num:, genre:, section:).
std::vector<std::string> mentions(std::string_view text);
// The brief text of a brief file's LF bytes: every line after the first, joined, whitespace-stripped.
std::string briefText(std::string_view lfBytes);
// Python == on JSON values (dict order free, 1 == 1.0).
bool jsonEqual(const Json& a, const Json& b);
// Problems of one paraphrase in the wording of audit_paraphrase. Error critique: paraphrase.input when the sidecar has
// no integer tempo_bpm.value.
Result<std::vector<std::string>> auditParaphrase(const std::string& original, const std::string& text, const Json& sidecar,
                                                 const Json& targets);

struct DocAudit {
    std::string briefId;
    std::vector<std::string> docProblems;                                     // count/distinct, original differs
    std::vector<std::pair<std::string, std::vector<std::string>>> rows;       // paraphrase id -> its problems
    std::vector<std::string> problems;                                        // para_target_problems order, prefixed
};
// One paraphrase set file (midigenesis.r6.paraphrase_set.v1) against its brief text and sidecar.
Result<DocAudit> auditDoc(const Json& doc, const std::string& original, const Json& sidecar);

struct SetCheck {
    Json files = Json::object();       // name -> sha256 of the bytes found (listed names only)
    std::string setSha256;             // recomputed from the bytes found
    std::string manifestSetSha256;     // as the manifest states it
    bool matches = false;
    std::vector<std::string> problems; // "missing NAME", "manifest hash of NAME does not match"
};
// The manifest hash rule: sha256 of the sorted "name sha256\n" lines of the listed files. `present`: listed name ->
// LF bytes of each file found.
SetCheck setCheck(const Json& manifest, const std::map<std::string, std::string>& present);

}  // namespace mg::analysis::paraphrase
