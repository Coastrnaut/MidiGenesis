// mg_evidence sources check (MG-1017, F36): the paper's citation and source checks in Qt-free, network-free
// C++, ported from scripts/experiments/citations.py (MG-663), which stays as the equivalence oracle until X06.
//
//   mg_evidence sources check --paper-dir DIR [--pdf-dir DIR]... [--rule FILE] [--out-dir DIR] [--public] [--json]
//   mg_evidence sources check --paper-pins FILE [--root DIR] ...   (MG-1116: the paper files as the git objects
//   <commit>:<path>/<rel> of FILE (mg.sources_paper_pins.v1) under --root, each checked against its pinned sha256;
//   an unpinned read, a mismatch or an absent commit exits 5 with code sources.validation.pin; no folder is read)
//
// keys      every DOI, arXiv id, [@key] and \cite{} key of manuscript.md against bibliography.bib and sources.json
// recount   counted links per reason from evidence/literature/C##.json and review-*.json with the counting rule data
//           (tools/evidence/sources/rule-v1.json, embedded; --rule replaces it), against sources.json and SOURCES.md
// cache     sha256 of every cached copy sources.json records, in the first existing --pdf-dir (none: `absent`)
// claims    per claim, reason and linked work key: ok, missing-source or provenance-ungated; the claim's limitation
//
// Exit 0 the check ran (verdict in result.outcome), 1 internal, 2 usage, 3 io, 4 parse (the citations.py table). Reads
// only --paper-dir, --pdf-dir and --rule, writes only under --out-dir (never inside the paper folder), opens no
// connection. --public redacts absolute paths, MidiGenesis-out locators and key- or token-shaped strings.
#pragma once
#include "cli.h"

#include <vector>

namespace mgevidence {

std::vector<Command> sourcesCommands();

}  // namespace mgevidence
