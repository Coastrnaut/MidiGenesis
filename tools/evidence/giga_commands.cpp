// MG-3709: `mg_evidence giga-select` (specs/3709-mg-3709-gigamidi-selection, contracts/cli.md). File I/O only; the
// rules are in giga.cpp and the shared content hash and section 1.4 facts in lakh.cpp.
//
//   mg_evidence giga-select --csv CSV --midi-root DIR --map MAP --rules RULES --lakh-root LAKH --lakh-corpus CORPUS
//       --lakh-rest REST --lakh-artist-keys KEYS --lakh-lastfm TAGS --out-dir OUT [--jobs N] [--overwrite]
//       Checks the sha256 of CSV, MAP and RULES against research's pins before any MIDI file is read, then writes
//       OUT/corpus.tsv, OUT/lead_map.tsv and OUT/selection.json (counts and input hashes only). OUT must not lie inside
//       a Git working tree. --expect-*-sha256 replace a pin (synthetic tests); selection.json records whether the pins
//       of research were used.
// Exit: 0 written, 2 usage, 3 io, 5 validation, 7 an output exists without --overwrite. Offline; no process is started.
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "giga.h"
#include "lakh.h"
#include "lakh_io.h"

#include "midigenesis/analysis/lead_lane_rule.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <future>
#include <set>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

[[noreturn]] void fail(int exit, const std::string& code, const std::string& message) { throw EvidenceError(exit, code, message); }

std::string required(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v || v->empty()) fail(kExitUsage, "evidence.usage.argument", std::string("--") + name + " is required");
    return *v;
}

std::string readOrFail(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p));
    return std::move(*b);
}

std::string streamSha256(const fs::path& p) {
    auto r = mg::sha256File(pathToUtf8(p));
    if (!r) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p));
    return r.value().first;
}

void writeOrFail(const fs::path& p, const std::string& data) {
    if (!atomicWrite(p, data)) fail(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
}

std::vector<std::string_view> splitTabs(std::string_view line) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t t = line.find('\t', start);
        out.push_back(line.substr(start, t == std::string_view::npos ? std::string_view::npos : t - start));
        if (t == std::string_view::npos) break;
        start = t + 1;
    }
    return out;
}

// Calls f(line) for every non-empty line that does not start with '#'.
template <typename F>
void forLines(std::string_view text, F f) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        std::string_view l = text.substr(pos, nl - pos);
        pos = nl + 1;
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        if (!l.empty() && l.front() != '#') f(l);
    }
}

// Runs f(i) for i in [0, n) on `jobs` workers. std::async, not std::thread: tools/ledger/process.h shadows the CRT
// <process.h> that std::thread needs on MSVC. Results go by index, so the output never depends on scheduling.
template <typename F>
void parallelFor(std::size_t n, int jobs, F f) {
    std::atomic<std::size_t> next{0};
    auto work = [&] {
        for (;;) {
            const std::size_t i = next++;
            if (i >= n) return;
            f(i);
        }
    };
    std::vector<std::future<void>> pool;
    for (int k = 1; k < jobs; ++k) pool.push_back(std::async(std::launch::async, work));
    work();
    for (auto& p : pool) p.get();
}

struct Candidate {
    std::string md5, rel, artistKey, genre, tier;
    double score = 0.0;
    // after reading
    std::string reason;  // missing_file or parse, or a section 1.4 reason (applied after de-duplication)
    std::string contentHash;
    std::string fileSha256;  // amendment 10 rule 7: scores join the selection by file sha256
    bool industrial = false;  // amendment 16
};

struct Counts {
    std::map<std::string, std::int64_t> removed;
    std::map<std::string, std::map<std::string, std::int64_t>> byGenre;  // reason -> genre -> n
    void drop(const std::string& reason, const std::string& genre) {
        ++removed[reason];
        ++byGenre[reason][genre.empty() ? "(none)" : genre];
    }
};

Outcome runSelect(const Args& a) {
    const fs::path csvPath = pathFromUtf8(required(a, "csv"));
    const fs::path midiRoot = pathFromUtf8(required(a, "midi-root"));
    const fs::path mapPath = pathFromUtf8(required(a, "map"));
    const fs::path rulesPath = pathFromUtf8(required(a, "rules"));
    const fs::path lakhRoot = pathFromUtf8(required(a, "lakh-root"));
    const fs::path lakhCorpus = pathFromUtf8(required(a, "lakh-corpus"));
    const fs::path lakhRest = pathFromUtf8(required(a, "lakh-rest"));
    const fs::path lakhKeys = pathFromUtf8(required(a, "lakh-artist-keys"));
    const fs::path lakhLastfm = pathFromUtf8(required(a, "lakh-lastfm"));
    const fs::path outDir = pathFromUtf8(required(a, "out-dir"));
    int jobs = 4;
    if (const auto j = a.value("jobs")) {
        try {
            jobs = std::stoi(*j);
        } catch (...) {
            jobs = 0;
        }
        if (jobs < 1 || jobs > 64) fail(kExitUsage, "evidence.usage.argument", "--jobs must be 1..64");
    }
    lakh::refuseInsideGit(outDir);
    const std::vector<fs::path> outs = {outDir / "corpus.tsv", outDir / "lead_map.tsv", outDir / "selection.json",
                                        outDir / "combined_corpus.tsv"};
    if (!a.flag("overwrite"))
        for (const auto& p : outs) {
            std::error_code ec;
            if (fs::exists(p, ec)) fail(kExitRefused, "evidence.refused.exists", pathToUtf8(p) + " exists (use --overwrite)");
        }

    // FR-002: the pins, before any MIDI file is read.
    JsonObject inputs;
    bool researchPins = true;
    auto pin = [&](const char* key, const fs::path& p, const char* pinned, const char* option) {
        const std::string got = streamSha256(p);
        std::string want = pinned;
        if (const auto o = a.value(option)) {
            want = *o;
            if (want != pinned) researchPins = false;
        }
        if (got != want)
            fail(kExitValidation, "evidence.validation.sha256_mismatch",
                 std::string(key) + " sha256 " + got + " differs from the pinned " + want);
        inputs[key] = got;
    };
    pin("csv", csvPath, giga::kCsvSha256, "expect-csv-sha256");
    pin("genre_map", mapPath, giga::kMapSha256, "expect-map-sha256");
    pin("rules", rulesPath, giga::kRulesSha256, "expect-rules-sha256");
    giga::GenreMap map;
    {
        std::string error;
        if (!giga::parseGenreMap(readOrFail(mapPath), map, error)) fail(kExitValidation, "evidence.validation.genre_map", error);
    }

    // Lakh: every LMD-full md5 (corpus + rest), the corpus files' content hashes and artist keys, and the MSD-wide
    // T1/T2 labels per artist key (amendment 10 rule 5: G3 uses level A/B labels of both sources plus MSD-wide CD2C/CD2).
    const fs::path cd2cPath = lakhRoot / "msd_tagtraum_cd2c.cls", cd2Path = lakhRoot / "tagtraum-cd2" / "msd_tagtraum_cd2.cls";
    std::map<std::string, std::string> t1, t2;
    for (auto [path, out] : {std::pair{cd2cPath, &t1}, std::pair{cd2Path, &t2}}) {
        const std::string text = readOrFail(path);
        inputs[path == cd2cPath ? "lakh_cd2c" : "lakh_cd2"] = sha256(text);
        forLines(text, [&](std::string_view l) {
            const auto f = splitTabs(l);
            if (f.size() >= 2) out->emplace(std::string(f[0]), std::string(f[1]));
        });
    }
    std::unordered_set<std::string> lakhMd5;
    std::vector<std::string> lakhFiles, lakhKeysOfFiles;
    std::vector<std::vector<std::string>> lakhRows;  // the corpus cells, for combined_corpus.tsv
    std::map<std::string, std::map<std::string, int>> artistCounts;
    std::int64_t lakhLabelled = 0;
    {
        const std::string corpus = readOrFail(lakhCorpus);
        inputs["lakh_corpus"] = sha256(corpus);
        forLines(corpus, [&](std::string_view l) {
            const auto f = splitTabs(l);
            if (f.size() < 6) fail(kExitValidation, "evidence.validation.lakh_corpus", "a Lakh corpus row has fewer than 6 cells");
            lakhMd5.insert(std::string(f[1]));
            lakhFiles.emplace_back(f[0]);
            lakhKeysOfFiles.emplace_back(f[5]);
            lakhRows.emplace_back(f.begin(), f.end());
        });
        const std::string keysText = readOrFail(lakhKeys);
        inputs["lakh_artist_keys"] = sha256(keysText);
        forLines(keysText, [&](std::string_view l) {
            const auto f = splitTabs(l);
            if (f.size() < 2 || f[1].empty() || (f[0] == "track" && f[1] == "artist_key")) return;
            const std::string track(f[0]);
            const auto a1 = t1.find(track);
            const auto a2 = a1 == t1.end() ? t2.find(track) : t2.end();
            const std::string* label = a1 != t1.end() ? &a1->second : a2 != t2.end() ? &a2->second : nullptr;
            if (label) {
                ++artistCounts[lakh::artistGroup(f[1])][*label];  // amendment 12: a variant group is one artist
                ++lakhLabelled;
            }
        });
        const std::string rest = readOrFail(lakhRest);
        inputs["lakh_rest"] = sha256(rest);
        forLines(rest, [&](std::string_view l) {
            const auto f = splitTabs(l);
            if (f.size() >= 2) lakhMd5.insert(std::string(f[1]));
        });
    }
    // Amendment 16: the Last.fm industrial tag of the Lakh corpus tracks (rule 2.3), streamed (track, tag, value lines).
    std::set<std::string> lakhIndustrialTracks;
    {
        inputs["lakh_lastfm"] = streamSha256(lakhLastfm);
        std::set<std::string> tracks;
        for (const auto& r : lakhRows) tracks.insert(r[2]);
        std::map<std::string, std::vector<std::pair<double, std::string>>> tags;
        std::ifstream in(lakhLastfm, std::ios::binary);
        if (!in) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(lakhLastfm));
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const std::size_t t1p = line.find('\t');
            if (t1p == std::string::npos || !tracks.count(line.substr(0, t1p))) continue;
            const std::size_t t2p = line.find('\t', t1p + 1);
            if (t2p == std::string::npos) continue;
            double v = 0;
            if (!giga::matchScore(std::string_view(line).substr(t2p + 1), v))
                fail(kExitValidation, "evidence.validation.lakh_lastfm", "a Last.fm tag value is not a number");
            tags[line.substr(0, t1p)].emplace_back(v, line.substr(t1p + 1, t2p - t1p - 1));
        }
        for (auto& [track, list] : tags)
            if (lakh::lastfmSet(std::move(list)) == "industrial") lakhIndustrialTracks.insert(track);
    }

    std::vector<std::string> lakhHashes(lakhFiles.size()), lakhFileSha(lakhFiles.size());
    parallelFor(lakhFiles.size(), jobs, [&](std::size_t i) {
        const auto b = readBytes(pathFromUtf8(lakhFiles[i]));
        if (!b) return;
        lakhFileSha[i] = sha256(*b);
        lakhHashes[i] = lakh::fileFactsAndHash(std::vector<std::uint8_t>(b->begin(), b->end())).contentHash;
    });
    std::unordered_set<std::string> lakhContent;
    std::int64_t lakhUnhashed = 0;
    for (const auto& h : lakhHashes) {
        if (h.empty()) ++lakhUnhashed;
        else lakhContent.insert(h);
    }

    // The CSV, twice: pass 1 the G1/G2 labels per artist key (G3) and the md5 check, pass 2 the eligibility decision.
    struct Columns {
        std::size_t path, md5, curated, tagtraum, artist, title, sid, score, discogs, lastfm, width;
    };
    auto openCsv = [&](std::ifstream& in) {
        in.open(csvPath, std::ios::binary);
        if (!in) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(csvPath));
    };
    auto columns = [&](std::vector<std::string> header) {
        if (!header.empty() && header[0].rfind("\xEF\xBB\xBF", 0) == 0) header[0].erase(0, 3);
        auto col = [&](const char* name) {
            const auto it = std::find(header.begin(), header.end(), name);
            if (it == header.end()) fail(kExitValidation, "evidence.validation.csv_column", std::string("the CSV has no column ") + name);
            return static_cast<std::size_t>(it - header.begin());
        };
        Columns c{col("file_path"), col("md5"), col("music_styles_curated"), col("music_style_audio_text_Tagtraum"), col("artist"),
                  col("title"), col("audio_text_matches_sid"), col("audio_text_matches_score"), col("music_style_audio_text_Discogs"),
                  col("music_style_audio_text_Lastfm"), header.size()};
        return c;
    };
    auto rowOf = [](const std::vector<std::string>& f, const Columns& c) {
        return giga::Row{f[c.curated], f[c.tagtraum], f[c.artist], f[c.title], f[c.sid], f[c.score], f[c.discogs], f[c.lastfm]};
    };
    std::int64_t rows = 0, gigaLabelled = 0;
    {
        std::ifstream in;
        std::vector<std::string> header;
        openCsv(in);
        giga::CsvReader csv(in);
        if (!csv.next(header)) fail(kExitValidation, "evidence.validation.csv", "the CSV is empty");
        const Columns c = columns(header);
        std::vector<std::array<char, 32>> md5s;
        std::vector<std::string> f;
        const std::map<std::string, std::string> none;
        while (csv.next(f)) {
            if (f.size() == 1 && f[0].empty()) continue;
            if (f.size() != c.width) fail(kExitValidation, "evidence.validation.csv", "CSV record " + std::to_string(rows + 1) + " has " + std::to_string(f.size()) + " fields");
            ++rows;
            const std::string& m = f[c.md5];
            if (m.size() != 32) fail(kExitValidation, "evidence.validation.csv", "CSV record " + std::to_string(rows) + " has an md5 that is not 32 characters");
            std::array<char, 32> k{};
            std::copy(m.begin(), m.end(), k.begin());
            md5s.push_back(k);
            const auto e = giga::eligibility(rowOf(f, c), map, none);  // G1/G2 only: no majorities yet
            if (!e.genre.empty() && !e.artistKey.empty()) {
                ++artistCounts[lakh::artistGroup(e.artistKey)][e.genre];
                ++gigaLabelled;
            }
        }
        if (csv.malformed()) fail(kExitValidation, "evidence.validation.csv", "the CSV ends inside a quoted field");
        std::sort(md5s.begin(), md5s.end());
        if (std::adjacent_find(md5s.begin(), md5s.end()) != md5s.end())
            fail(kExitValidation, "evidence.validation.repeated_md5", "the CSV repeats an md5");
    }
    const auto majorities = giga::artistMajorities(artistCounts);

    Counts counts;
    for (const char* r : giga::kReasons) counts.removed[r] = 0;
    std::vector<Candidate> cand;
    {
        std::ifstream in;
        std::vector<std::string> header;
        openCsv(in);
        giga::CsvReader csv(in);
        csv.next(header);
        const Columns c = columns(header);
        std::vector<std::string> f;
        while (csv.next(f)) {
            if (f.size() == 1 && f[0].empty()) continue;
            auto e = giga::eligibility(rowOf(f, c), map, majorities);
            if (!e.reason.empty()) {
                counts.drop(e.reason, e.genre);
                continue;
            }
            if (lakhMd5.count(f[c.md5])) {
                counts.drop("dup_md5_lakh", e.genre);
                continue;
            }
            Candidate k;
            k.md5 = f[c.md5];
            k.rel = giga::relativeMidiPath(f[c.path]);
            k.artistKey = std::move(e.artistKey);
            k.genre = std::move(e.genre);
            k.tier = std::move(e.tier);
            k.score = e.score;
            k.industrial = giga::industrialTag(rowOf(f, c));
            cand.push_back(std::move(k));
        }
    }
    std::sort(cand.begin(), cand.end(), [](const Candidate& x, const Candidate& y) { return x.md5 < y.md5; });

    // Read and hash the candidates (one parse each).
    parallelFor(cand.size(), jobs, [&](std::size_t i) {
        Candidate& k = cand[i];
        const auto b = k.rel.empty() ? std::nullopt : readBytes(midiRoot / pathFromUtf8(k.rel));
        if (!b) {
            k.reason = "missing_file";
            return;
        }
        const auto fh = lakh::fileFactsAndHash(std::vector<std::uint8_t>(b->begin(), b->end()));
        k.fileSha256 = sha256(*b);
        k.contentHash = fh.contentHash;
        k.reason = lakh::validityReason(fh.facts);  // "parse" here drops before de-duplication
    });

    // De-duplication by content (Lakh first, then the lowest md5), then section 1.4.
    std::int64_t dupMd5 = counts.removed["dup_md5_lakh"];
    std::unordered_set<std::string> seen;
    std::vector<std::size_t> kept;
    for (std::size_t i = 0; i < cand.size(); ++i) {
        const Candidate& k = cand[i];
        if (k.reason == "missing_file" || k.reason == "parse") {
            counts.drop(k.reason, k.genre);
            continue;
        }
        if (!k.contentHash.empty()) {
            if (lakhContent.count(k.contentHash)) {
                counts.drop("dup_content_lakh", k.genre);
                continue;
            }
            if (!seen.insert(k.contentHash).second) {
                counts.drop("dup_content_giga", k.genre);
                continue;
            }
        }
        if (!k.reason.empty()) {
            counts.drop(k.reason, k.genre);
            continue;
        }
        kept.push_back(i);
    }

    // Lead lanes of the kept files.
    std::vector<lakh::Lead> leads(kept.size());
    parallelFor(kept.size(), jobs, [&](std::size_t j) { leads[j] = lakh::leadOf(midiRoot / pathFromUtf8(cand[kept[j]].rel)); });

    // Amendment 12: one fold per artist variant group over the Lakh corpus and the kept Giga rows together.
    std::set<std::string> allKeys(lakhKeysOfFiles.begin(), lakhKeysOfFiles.end());
    for (const std::size_t i : kept) allKeys.insert(cand[i].artistKey);
    const auto foldOf = lakh::variantFolds(allKeys);
    JsonObject variant;
    {
        std::map<std::string, std::set<std::string>> groups;  // variant -> keys
        for (const auto& k : allKeys)
            if (const auto v = lakh::artistVariant(k); !v.empty()) groups[v].insert(k);
        std::int64_t nGroups = 0, nKeys = 0, splitBefore = 0, splitAfter = 0, nonAscii = 0;
        for (const auto& [v, members] : groups) {
            if (members.size() < 2) continue;
            ++nGroups;
            nKeys += static_cast<std::int64_t>(members.size());
            if (std::any_of(v.begin(), v.end(), [](char ch) { return static_cast<unsigned char>(ch) >= 0x80; })) ++nonAscii;
            std::set<int> before, after;
            for (const auto& k : members) {
                before.insert(lakh::artistFold(k));
                after.insert(foldOf.at(k));
            }
            if (before.size() > 1) ++splitBefore;
            if (after.size() > 1) ++splitAfter;
        }
        std::int64_t movedLakhFiles = 0, movedGigaFiles = 0;
        std::set<std::string> movedLakhKeys, movedGigaKeys;
        for (const auto& k : lakhKeysOfFiles)
            if (foldOf.at(k) != lakh::artistFold(k)) {
                ++movedLakhFiles;
                movedLakhKeys.insert(k);
            }
        for (const std::size_t i : kept)
            if (foldOf.at(cand[i].artistKey) != lakh::artistFold(cand[i].artistKey)) {
                ++movedGigaFiles;
                movedGigaKeys.insert(cand[i].artistKey);
            }
        variant["rule"] = "research-lakh.md amendment 12: leading 'the ' removed, '&' and '+' as 'and', non-letters and non-digits removed";
        variant["groups"] = nGroups;
        variant["keys_in_groups"] = nKeys;
        variant["non_ascii_groups"] = nonAscii;  // amendment 14 rule 6 (no Unicode normalisation)
        variant["separator_table_sha256"] = sha256(lakh::variantSeparatorTable());
        variant["groups_split_across_folds_before"] = splitBefore;
        variant["groups_split_across_folds_after"] = splitAfter;
        variant["moved_lakh_files"] = movedLakhFiles;
        variant["moved_lakh_artists"] = static_cast<std::int64_t>(movedLakhKeys.size());
        variant["moved_giga_files"] = movedGigaFiles;
        variant["moved_giga_artists"] = static_cast<std::int64_t>(movedGigaKeys.size());
    }
    if (variant["groups_split_across_folds_after"].asInt() != 0)
        fail(kExitValidation, "evidence.validation.variant_folds", "a variant group is still split across folds");

    std::string corpus = "# path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name\tsource\tgenre\ttier\tfile_sha256\n";
    std::string gigaCombined;
    std::string leadMap = "# lead rule " + std::string(mg::analysis::kLeadLaneRuleName) + "\n";
    std::map<std::string, std::map<std::string, std::int64_t>> keptByGenre;
    std::array<std::int64_t, 5> folds{};
    std::int64_t leadMapped = 0, leadNone = 0, leadFailed = 0;
    std::set<std::string> keys;
    for (std::size_t j = 0; j < kept.size(); ++j) {
        const Candidate& k = cand[kept[j]];
        const lakh::Lead& lead = leads[j];
        const int fold = foldOf.at(k.artistKey);
        ++folds[static_cast<std::size_t>(fold)];
        keys.insert(k.artistKey);
        ++keptByGenre[k.genre][k.tier];
        if (lead.loadFailed) ++leadFailed;
        else if (lead.track.empty()) ++leadNone;
        else ++leadMapped;
        const std::string path = pathToUtf8(fs::absolute(midiRoot / pathFromUtf8(k.rel)));
        corpus += path + "\t" + k.md5 + "\t\t" + Json(k.score).dump() + "\t" + std::to_string(fold) + "\t" + lakh::escapeCell(k.artistKey) + "\t" +
                  lead.track + "\t" + lead.median + "\t" + lakh::escapeCell(lead.name) + "\tgiga\t" + k.genre + "\t" + k.tier + "\t" + k.fileSha256 + "\n";
        if (!lead.track.empty()) leadMap += path + "\t#" + lead.track + "\n";
        gigaCombined += path + "\t" + k.md5 + "\t\t" + Json(k.score).dump() + "\t" + std::to_string(fold) + "\t" + lakh::escapeCell(k.artistKey) +
                        "\t" + lead.track + "\t" + lead.median + "\t" + lakh::escapeCell(lead.name) + "\tgiga\t" + k.genre + "\t" + k.tier + "\t" +
                        k.fileSha256 + "\t" + (k.industrial ? "1" : "0") + "\t" + lakh::escapeCell(lakh::artistGroup(k.artistKey)) + "\n";
    }

    // combined_corpus.tsv (amendment 12 rule 3): the Lakh corpus with its labels (T1 CD2C, T2 CD2, T3 the combined
    // majority of its variant group) and the kept Giga rows, with the final folds, Lakh first, each in md5 order.
    std::string combinedCorpus =
        "# path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name\tsource\tgenre\ttier\tfile_sha256\tindustrial_tag\tartist_group\n";
    std::array<std::int64_t, 5> combinedFolds{};
    std::int64_t industrialLakh = 0, industrialGiga = 0;
    std::set<std::string> industrialArtists;  // artist groups (amendment 12)
    {
        std::vector<std::size_t> order(lakhRows.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return lakhRows[x][1] < lakhRows[y][1]; });
        for (const std::size_t i : order) {
            const auto& r = lakhRows[i];
            std::string genre, tier;
            if (auto x1 = t1.find(r[2]); x1 != t1.end()) {
                genre = x1->second;
                tier = "T1";
            } else if (auto x2 = t2.find(r[2]); x2 != t2.end()) {
                genre = x2->second;
                tier = "T2";
            } else if (auto x3 = majorities.find(lakh::artistGroup(r[5])); !r[5].empty() && x3 != majorities.end()) {
                genre = x3->second;
                tier = "T3";
            }
            const int fold = foldOf.at(r[5]);
            ++combinedFolds[static_cast<std::size_t>(fold)];
            auto cell = [&](std::size_t n) { return n < r.size() ? r[n] : std::string(); };
            combinedCorpus += r[0] + "\t" + r[1] + "\t" + r[2] + "\t" + cell(3) + "\t" + std::to_string(fold) + "\t" + r[5] + "\t" + cell(6) + "\t" +
                              cell(7) + "\t" + cell(8) + "\tlakh\t" + genre + "\t" + tier + "\t" + lakhFileSha[i] + "\t" +
                              (lakhIndustrialTracks.count(r[2]) ? "1" : "0") + "\t" + lakh::escapeCell(lakh::artistGroup(r[5])) + "\n";
            if (lakhIndustrialTracks.count(r[2])) {
                ++industrialLakh;
                industrialArtists.insert(lakh::artistGroup(r[5]));
            }
        }
        for (std::size_t f = 0; f < 5; ++f) combinedFolds[f] += folds[f];
        combinedCorpus += gigaCombined;
        for (const std::size_t i : kept)
            if (cand[i].industrial) {
                ++industrialGiga;
                industrialArtists.insert(lakh::artistGroup(cand[i].artistKey));
            }
    }

    JsonObject removed, byGenre, keptGenre, dedup, lead, lakhInfo;
    std::int64_t dropped = 0;
    for (const char* r : giga::kReasons) {
        removed[r] = counts.removed[r];
        dropped += counts.removed[r];
        JsonObject g;
        for (const auto& [genre, n] : counts.byGenre[r]) g[genre] = n;
        byGenre[r] = Json(std::move(g));
    }
    for (const auto& [genre, tiers] : keptByGenre) {
        JsonObject t;
        for (const char* tier : {"G1", "G2", "G3"}) t[tier] = tiers.count(tier) ? tiers.at(tier) : 0;
        keptGenre[genre] = Json(std::move(t));
    }
    dedup["md5_lakh"] = dupMd5;
    dedup["content_lakh"] = counts.removed["dup_content_lakh"];
    dedup["content_giga"] = counts.removed["dup_content_giga"];
    lead["rule"] = mg::analysis::kLeadLaneRuleName;
    lead["mapped"] = leadMapped;
    lead["no_lead"] = leadNone;
    lead["load_failed"] = leadFailed;
    lakhInfo["md5s"] = static_cast<std::int64_t>(lakhMd5.size());
    lakhInfo["corpus_files"] = static_cast<std::int64_t>(lakhFiles.size());
    lakhInfo["corpus_unhashed"] = lakhUnhashed;
    lakhInfo["msd_labelled_t1_t2"] = lakhLabelled;
    JsonArray foldList;
    for (auto n : folds) foldList.emplace_back(n);
    JsonObject doc;
    doc["schema"] = "mg.giga.selection.v1";
    doc["set"] = "known released songs";
    doc["rows"] = rows;
    doc["kept"] = static_cast<std::int64_t>(kept.size());
    doc["removed_total"] = dropped;
    doc["removed"] = Json(std::move(removed));
    doc["removed_by_genre"] = Json(std::move(byGenre));
    doc["kept_by_genre"] = Json(std::move(keptGenre));
    doc["dedup"] = Json(std::move(dedup));
    doc["candidates_read"] = static_cast<std::int64_t>(cand.size());
    doc["folds"] = Json(std::move(foldList));
    doc["artist_keys"] = static_cast<std::int64_t>(keys.size());
    doc["artist_majorities"] = static_cast<std::int64_t>(majorities.size());
    doc["giga_labelled_g1_g2_with_artist"] = gigaLabelled;
    doc["lakh"] = Json(std::move(lakhInfo));
    doc["lead"] = Json(std::move(lead));
    JsonArray combinedFoldList;
    for (auto n : combinedFolds) combinedFoldList.emplace_back(n);
    doc["combined_rows"] = static_cast<std::int64_t>(lakhRows.size() + kept.size());
    doc["combined_folds"] = Json(std::move(combinedFoldList));
    doc["artist_variants"] = Json(std::move(variant));
    JsonObject industrial;
    industrial["rule"] = "amendment 16: Lakh Last.fm rule 2.3; GigaMIDI Discogs, Last.fm or tagtraum field containing 'industrial'; "
                         "descriptive reference only, never a genre, selection or fold";
    industrial["lakh_files"] = industrialLakh;
    industrial["giga_files"] = industrialGiga;
    industrial["files"] = industrialLakh + industrialGiga;
    industrial["artists"] = static_cast<std::int64_t>(industrialArtists.size());
    doc["industrial_tag"] = Json(std::move(industrial));
    doc["combined_corpus_sha256"] = sha256(combinedCorpus);
    doc["corpus_sha256"] = sha256(corpus);  // amendment 10 rule 7: the selection is hashed before any score is read
    doc["lead_map_sha256"] = sha256(leadMap);
    doc["inputs"] = Json(std::move(inputs));
    doc["research_pins"] = researchPins;
    doc["attribution"] = giga::kAttribution;
    Json d(std::move(doc));
    if (dropped + static_cast<std::int64_t>(kept.size()) != rows)
        fail(kExitValidation, "evidence.validation.count", "drops plus kept rows differ from the CSV rows");

    std::error_code ec;
    fs::create_directories(outDir, ec);
    writeOrFail(outs[0], corpus);
    writeOrFail(outs[1], leadMap);
    writeOrFail(outs[3], combinedCorpus);
    writeOrFail(outs[2], d.dump(2) + "\n");
    return Outcome::ok(d);
}

}  // namespace

std::vector<Command> gigaCommands() {
    Command sel;
    sel.name = "giga-select";
    sel.summary = "MG-3709: select GigaMIDI's known released songs, de-duplicated against Lakh, with drop counts (files stay outside repositories)";
    sel.schema = "mg.giga.selection.v1";
    sel.usage = "--csv <metadata csv> --midi-root <folder> --map <genre map> --rules <research-lakh.md> --lakh-root <lakh folder> "
                "--lakh-corpus <corpus.tsv> --lakh-rest <rest.tsv> --lakh-artist-keys <artist_keys.tsv> --lakh-lastfm <lastfm_tags.tsv> --out-dir <folder> [--jobs N] [--overwrite]";
    sel.valueOptions = {"csv", "midi-root", "map", "rules", "lakh-root", "lakh-corpus", "lakh-rest", "lakh-artist-keys", "lakh-lastfm", "out-dir", "jobs",
                        "expect-csv-sha256", "expect-map-sha256", "expect-rules-sha256"};
    sel.flagOptions = {"overwrite"};
    sel.run = runSelect;
    return {sel};
}

}  // namespace mgevidence
