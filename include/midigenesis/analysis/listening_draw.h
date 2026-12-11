#pragma once
// MG-1140 (Round 8, b5 Revision 3 = runbook b64 section 6): the listening-packet draw. Two seeded streams (draw stream
// picks songs, order stream sets sides, order and blind codes), the digests research's independent draw_codes.py
// prints (selection_sha256, mapping_sha256) and the CSV readers for pairs.csv / pool.csv. Qt-free, no I/O except the
// optional file readers; never looks at song content.
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::listen {

inline constexpr std::string_view kCodeAlphabet = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";  // b5 section 7: no 0 O 1 I L
inline constexpr std::uint64_t kDefaultDrawSeed = 20261210;
inline constexpr std::uint64_t kDefaultOrderSeed = 20261211;

struct PairRow {
    std::string pair_id, brief_id, seed_label, f_file, f_sha256, f_rc, o_file, o_sha256, o_rc, complete;
};

struct PoolRow {
    std::string lane, file, sha256;
};

struct DrawSide {
    std::string arm;  // "F" or "O"
    std::string file, sha256;
};

struct PartATrial {
    std::string trial, code, pair_id, brief_id, seed_label;
    char o_side = 'A';  // 'A' or 'B'
    DrawSide side_a, side_b;
    std::string file_a, file_b;
};

struct PartBItem {
    std::string item, code, lane, file, sha256, filename;
};

struct DuplicateRow {
    std::string lane, file, sha256, kept_in;
};

struct DrawResult {
    std::vector<PartATrial> part_a;
    std::vector<PartBItem> part_b;
    int o_on_side_a = 0;
    std::vector<std::string> lanes_present;
    std::size_t pool_size = 0;
    std::size_t non_mid_rows_skipped = 0;
    std::vector<DuplicateRow> duplicates_dropped;
    std::vector<std::string> briefs_dropped;
    std::string selection_sha256, mapping_sha256;
};

// Pinned partial Fisher-Yates from the front (draw_codes.py partial_draw): for i in 0..min(k,len)-1,
// j = i + below(len - i), swap; keep the first k.
template <class T>
std::vector<T> partialDraw(RandomStream& rng, std::vector<T> v, std::size_t k) {
    const std::size_t n = v.size() < k ? v.size() : k;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t j = i + static_cast<std::size_t>(rng.below(v.size() - i));
        std::swap(v[i], v[j]);
    }
    if (v.size() > k) v.resize(k);
    return v;
}

// One blind code (b5 section 7, FR-007 step 10): 6 x ALPHABET[below(31)], the whole code redrawn while it is in
// `used`; the new code is added to `used`. `below` is the order stream (a planted stream in the US1/AC4 test).
std::string drawCode(const std::function<std::uint64_t(std::uint64_t)>& below, std::set<std::string>& used);

// A string as Python json.dumps(ensure_ascii=True) writes it (quotes included). Input must be valid UTF-8.
std::string pyJsonAsciiString(std::string_view utf8);
// sha256 of {"part_a": [sorted pair ids], "part_b": [sorted sha256]} with ", " and ": " separators (ASCII bytes).
std::string selectionSha256(std::vector<std::string> pairIds, std::vector<std::string> sha256s);
// sha256 of the lines "<packet file name>\t<source sha256>" sorted by byte order, LF-joined, final LF.
std::string mappingSha256(std::vector<std::string> lines);
// The mapping lines of a draw: A sides, then B sides, then part B items (order does not matter for the digest).
std::vector<std::string> mappingLines(const DrawResult& d);

// Row checks (code listen.validation): empty or duplicate (brief, seed); complete not yes/no; a complete row without
// rc 0, a .mid file and a lower-case 64-hex sha256 on both sides; the same song on both sides; more than two complete
// rows for one brief. Pool: unknown lane; a .mid row with a bad sha256.
Status validatePairs(const std::vector<PairRow>& pairs);
Status validatePool(const std::vector<PoolRow>& pool, const std::vector<std::string>& lanes);

// The whole b5 Revision 3 draw (validation included). aMax 20 pairs, bSize 10 singles.
Result<DrawResult> drawPacket(const std::vector<PairRow>& pairs, const std::vector<PoolRow>& pool,
                              const std::vector<std::string>& lanes, std::uint64_t drawSeed, std::uint64_t orderSeed,
                              std::size_t aMax = 20, std::size_t bSize = 10);

// CSV as Python csv.DictReader over the utf-8-sig text: header row names the columns; the named columns are required
// (extra columns allowed), each value stripped; a ragged row or invalid UTF-8 is listen.validation; a value containing
// "holdout" in any case is listen.forbidden_path. An empty file must still carry exactly the required header.
struct CsvTable {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;  // values in header order
};
Result<CsvTable> parseCsv(std::string_view bytes, const std::vector<std::string>& required);
Result<std::vector<PairRow>> parsePairsCsv(std::string_view bytes);
Result<std::vector<PoolRow>> parsePoolCsv(std::string_view bytes);

}  // namespace mg::analysis::listen
