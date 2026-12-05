// Generated pages of the ledger (MG-839, R6-263): the feature evidence index (port of scripts/feature_evidence.py
// render()) and the cumulative owner review (port of ledger.py render_owner_review()), byte for byte. Plus the small
// Python-behaviour helpers the report, baseline and CI evidence commands share.
#pragma once

#include "json.h"

#include <filesystem>
#include <optional>
#include <string>

namespace mgledger {

// feature_evidence.render(ledger); root is the repository root (link targets are checked for existence there).
std::string renderFeatureEvidence(const Value& ledger, const std::filesystem::path& root);
// ledger.render_owner_review(d)
std::string renderOwnerReview(const Value& d);

// Python str.splitlines() count of a UTF-8 text.
size_t pySplitlinesCount(const std::string& utf8);
// str(PurePath(rel)) on this platform: backslashes on Windows, as printed by Python for a relative Path.
std::string nativeRel(const std::string& posixRel);
// path.read_text(encoding="utf-8"): universal newlines, strict UTF-8; nullopt when unreadable; throws PythonError
// (UnicodeDecodeError) on invalid UTF-8.
std::optional<std::string> readTextUtf8(const std::filesystem::path& p);
// One TextIOWrapper.write() of a Python process on this platform's console code page; false (nothing written) when
// the text cannot be encoded.
bool pyWrite(const std::string& utf8);
// write_text(text, encoding="utf-8") without newline=: "\n" becomes the platform newline.
std::string platformNewlines(const std::string& text);

}  // namespace mgledger
