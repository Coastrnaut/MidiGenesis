// Reachable spec history read API (MG-1003, Round 8 F02-a; R8F02-AC01, AC02, AC03, AC05).
//
// A feature's Spec Kit records are cited at an exact commit reachable from a revision, with the SHA-256 of every
// record's raw blob bytes, so they stay readable from Git history once the specs/ folder leaves the working tree.
//   mg_ledger [--root DIR] spec-history map [--rev REV] [--feature ID] [--out FILE]
//   mg_ledger [--root DIR] spec-history show --citations FILE --out FILE ID RECORD
//   mg_ledger [--root DIR] spec-history verify --citations FILE [--rev REV]
//   mg_ledger [--root DIR] spec-history audit [--rev REV]
// Exit 0 ok, 1 findings, 2 usage (bad arguments, not a Git repository, bad citation file). Read-only for the
// repository; every Git call carries `-c protocol.allow=never`, so no transport (fetch, lazy object download) can run.
// Ordinary ledger commands never call this code (FR-006).
#pragma once

#include <string>
#include <vector>

#include "ledger.h"

namespace mgledger {

struct SpecRecordRef {
    std::string file;    // relative to the cited folder, '/' separated
    std::string blob;    // Git blob id (for reviewers)
    std::string sha256;  // SHA-256 of the raw blob bytes, lower-case hex
};

struct SpecCitation {
    std::string id;
    std::string commit;  // full SHA
    std::string path;    // specs/<folder>
    std::vector<SpecRecordRef> records;
};

struct SpecCitationFile {
    std::string revision;  // full SHA the map was made from
    std::vector<SpecCitation> citations;
};

// The citation of one folder at `rev` (newest touching commit in which the folder exists, among the first 50 that
// touched it); empty commit when the folder never existed in history reachable from rev.
SpecCitation citeSpecFolder(const fs::path& repo, const std::string& rev, const std::string& id,
                            const std::string& folder);

// Byte-stable citation file text (schema mg.r8.spec_citations/1).
std::string formatSpecCitations(const SpecCitationFile& f);

// Parses and validates a citation file; returns false with `why` set when it is malformed.
bool parseSpecCitations(const std::string& text, SpecCitationFile& out, std::string& why);

int cmdSpecHistory(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
