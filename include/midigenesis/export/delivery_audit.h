#pragma once
// MG-3754 delivery-folder audit: does a folder hold exactly the files a manifest lists, with their SHA-256, and do the
// listed MIDI files have the declared track names and first programs? Read-only. Contract:
// specs/3754-mg-3754-delivery-folder-audit/contracts/cli.md. Pure C++20 (mg_core): no Qt, no network, no writes.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::exporter {

// One manifest line: FILE<TAB>SHA256[<TAB>TRACKS[<TAB>PROGRAMS]]; tracks and programs separated by ';'.
struct DeliveryEntry {
    std::string file;                        // relative, '/' separators
    std::string sha256;                      // 64 lowercase hex digits
    std::optional<std::vector<std::string>> tracks;  // named MIDI tracks in file order
    std::optional<std::vector<int>> programs;        // first program per listed track, -1 for '-'
    int line = 0;
};

struct DeliveryFinding {
    std::string kind;  // missing | sha_mismatch | tracks_mismatch | programs_mismatch | extra
    std::string file;
    std::string detail;
};

struct DeliveryAudit {
    std::size_t files = 0;  // listed files
    std::vector<DeliveryFinding> findings;  // missing, then the per-file kinds in manifest order, then extra by path
    std::size_t count(const std::string& kind) const;
    std::string text() const;  // one line per finding, then the summary line
    Json json() const;         // schema mg.delivery.audit/1
};

// Parses manifest text; errors (code "delivery.manifest") name the line.
Result<std::vector<DeliveryEntry>> parseDeliveryManifest(const std::string& text);
// Audits folder `dir` against `entries`. `manifestPath` (may be empty) is not counted as extra when it is inside `dir`.
// Error code "delivery.io" when the folder cannot be read.
Result<DeliveryAudit> auditDelivery(const std::string& dir, const std::vector<DeliveryEntry>& entries, const std::string& manifestPath);

}  // namespace mg::exporter
