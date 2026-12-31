#pragma once
// MG-3450: personal details in the free-text brief (the Proof E sentence) before it is sent. scan finds names, health
// details, places and contact details by fixed cues and word lists (no regular expressions, no model, no file, no
// network); each finding has its byte span, the words and a placeholder suggestion. The person chooses Keep, Sanitise,
// Edit or Cancel. Proof E's send step runs checkSend first: a flagged sentence is sent only after the person kept that
// exact sentence (its sha256). Records and log lines hold counts per kind and the choice, never the words.
// The scan looks for common cues only and can miss a detail; the outbound text is still shown before every send.
// Contract: specs/3450-mg-3450-brief-personal-data-flag/contracts/brief-personal.md.
// MG-5360: the writer request carries a whole brief, so Write reviews and cleans every free text of it, not only the
// sentence (specs/5360-mg-5360-clean-brief-every-text/contracts/brief-review.md).
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai::personal {

inline constexpr const char* kUnreviewedCode = "brief.personal_unreviewed";

enum class Kind { Name, Health, Place, Contact };
std::string kindName(Kind k);    // name | health | place | contact
std::string suggestion(Kind k);  // [a name] | [a health detail] | [a place] | [contact details]

struct Finding {
    Kind kind = Kind::Name;
    std::size_t offset = 0;  // bytes into the sentence, or into the text that `field` names
    std::size_t length = 0;
    std::string words;       // the bytes at the span (shown to the person only, never logged)
    std::string suggestion;
    std::string field;       // MG-5360: "" = the sentence, else intent, tuning, feel, sections, lanes or parent
};

struct Review {
    std::string sentenceSha256;     // sha256 of the scanned sentence (64 lower-case hex); see reviewBrief
    std::vector<Finding> findings;  // sorted by offset, never overlapping
    bool flagged() const { return !findings.empty(); }
};

enum class Choice { Keep, Sanitise, Edit, Cancel };
std::string choiceName(Choice c);  // keep | sanitise | edit | cancel

Review scan(std::string_view sentence);

// Every flagged span replaced by its suggestion; every other byte unchanged. Findings of other texts are skipped.
std::string sanitise(std::string_view sentence, const Review& review);

// MG-5360: the sentence with every flagged span replaced, and the same words (or one word of a name) wherever else they stand
// in it as whole words. A sentence without a detail comes back unchanged. What Sanitise sends of a sentence.
std::string cleanSentence(std::string_view sentence);

// MG-5360: the details of every free text of the brief (sentence, intent, tuning, feel, section names, lane roles, and a
// parent that is no checksum), each named once. The findings of the sentence come first; one of another text is added only
// when its words are not part of words already listed. Nothing added: this is scan(sentence), so a Keep of the sentence
// covers the brief. Otherwise sentenceSha256 is the checksum of all these texts, and a Keep covers exactly them.
Review reviewBrief(const brief::Brief& b);

// MG-5360: the brief with every detail of its free texts replaced, also where the same words (or one word of a name) stand
// elsewhere in them as whole words. An intent copied from the sentence is made again from the cleaned one. A brief
// without a detail comes back unchanged.
brief::Brief cleanBrief(brief::Brief b);

// ok when the review is not flagged or its sentence sha256 is in `kept`; else brief.personal_unreviewed.
Status checkSend(const Review& review, const std::vector<std::string>& kept);

// "2 personal details: name 1, health 1; kept" (non-zero kinds only); never the words.
std::string summaryLine(const Review& review, std::string_view choice);

// {"count": N, "kinds": {"name": n, ...}, "choice": "<choice>"}; never the words.
Json rowRecord(const Review& review, std::string_view choice);

// The question shown to the person: each finding with its words and suggestion, the four choices and the limitation.
std::string questionText(const Review& review);

}  // namespace mg::ai::personal
