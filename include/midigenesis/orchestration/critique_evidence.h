#pragma once
// MG-2705: what stands behind a critique check. Three read-only views over the MG-747 check:
// - sources: per statement the measured fact, its value and the bars of the section it was measured in;
// - citations: which statements name a recorded tool result, which name none and which name an unknown one;
// - rates: how often the checker is wrong on statements whose right label is known (false accept, false reject, abstain).
// Nothing here changes a label, and nothing is part of a check unless a caller asks for it. The rates describe the checker on
// one labelled set, not musical quality. Deterministic, Qt-free, offline.
// Contract: specs/2705-mg-2705-extends-mg-747-critique-check-studio-command-mcp-tool-and-co/contracts/critique-sources.md.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/critique_check_guard.h"

namespace mg::orch {

inline constexpr const char* kCritiqueSourcesSchema = "mg.critique.sources/1";
inline constexpr const char* kCritiqueCitationsSchema = "mg.critique.citations/1";
inline constexpr const char* kCritiqueRatesSchema = "mg.critique.rates/1";
inline constexpr const char* kOutsideTheScore = "outside_the_score";
inline constexpr std::size_t kMaxResultIds = 4096;
inline constexpr std::size_t kMaxResultIdBytes = 128;

struct CritiqueSource {
    std::size_t statement = 0;
    std::string label, reason;
    std::string factId, metric, kind;  // empty when no fact was matched
    std::optional<double> measured;
    std::string section;               // empty for a fact about the whole song
    std::optional<int> firstBar, lastBar;
    std::string note;                  // kOutsideTheScore: an audio production claim, which a score cannot show
    std::string text;                  // one plain sentence
};

// One entry per statement, in order.
std::vector<CritiqueSource> critiqueSources(const CritiqueCheck& check, const CritiqueFactSet& facts);
Json critiqueSourcesJson(const std::vector<CritiqueSource>& sources);

// True when the text speaks about audio production (reverb, compression, mastering, ...).
bool namesAudioProduction(const std::string& text);

struct StatementCitations {
    std::size_t statement = 0;
    std::vector<std::string> cited;    // recorded ids named in the statement, in recorded order
    std::vector<std::string> unknown;  // ids written as [result:ID] that were never recorded, in text order
};
struct CritiqueCitations {
    std::size_t recorded = 0;
    std::size_t cited = 0;    // statements naming at least one recorded id
    std::size_t uncited = 0;  // statements naming no id at all
    std::size_t unknown = 0;  // statements naming at least one unknown id
    std::vector<StatementCitations> statements;
};

// A JSON list of ids, or of objects with a string "id". Error critique.result_ids: not such a list, more than 4096 ids, a
// repeated id, or an id that is not 1 to 128 characters of letters, digits, '_', '-', '.' and ':'.
Result<std::vector<std::string>> resultIdsFromJson(const Json& list);
CritiqueCitations critiqueCitations(const CritiqueCheck& check, const std::vector<std::string>& recordedIds);
Json critiqueCitationsJson(const CritiqueCitations& citations);

struct LabelledStatement {
    std::string id, song, text;
    std::string label;  // supported | contradicted | unsupported | not_checkable
};
struct CritiqueErrorRate {
    std::size_t count = 0, total = 0;
    std::vector<std::string> ids;        // the statements counted
    std::optional<double> rate() const;  // nothing when total is 0
};
struct CritiqueErrorRates {
    CritiqueErrorRate falseAccept;  // right label contradicted or unsupported, given supported
    CritiqueErrorRate falseReject;  // right label supported, given contradicted or unsupported
    CritiqueErrorRate abstain;      // right label checkable, given not_checkable
    std::map<std::string, std::map<std::string, std::size_t>> labels;  // right label -> given label -> count
    std::size_t statements = 0;
};

// One labelled statement per line (MG-701 statements.jsonl; other members are ignored). Error critique.labelled names the line.
Result<std::vector<LabelledStatement>> labelledStatementsFromJsonl(const std::string& text);
// The label the check gives a whole text: the most serious one of its statements (contradicted, unsupported, supported,
// not_checkable), and not_checkable for a text without statements.
std::string overallLabel(const CritiqueCheck& check);
// Error critique.labelled: a statement of a song that has no facts.
Result<CritiqueErrorRates> critiqueErrorRates(const std::vector<LabelledStatement>& set, const std::map<std::string, CritiqueFactSet>& songs);
Json critiqueErrorRatesJson(const CritiqueErrorRates& rates);

}  // namespace mg::orch
