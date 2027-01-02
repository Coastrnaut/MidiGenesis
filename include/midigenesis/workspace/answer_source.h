#pragma once
// MG-4968: the bars a motif answer (MG-4151) was made from. They are part of the scope text that is stored with the answer's version, so an answer
// stored earlier has them too. An answer whose source bars have other notes in the current song is out of date: it is not accepted, not prepared
// again, and named when its draft is promoted. Contract: specs/4968-mg-4968-answer-remembers-its-source/contracts/answer-source.md. Qt-free.
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr const char* kAnswerRole = "arranger";  // the role that stores answers

// "answer of bars 1-2 at bar 9 (real +5)": bars from 1, the last one included.
std::string answerScope(int firstBar, int lastBar, int atBar, const std::string& relation);
// First and last source bar, from 1; nullopt when the version is not a stored motif answer.
std::optional<std::pair<int, int>> answerSourceBars(const RevisionMetadata& version);

// `the answer was made from bars 1-2 of "Lead", and bar 1 has changed since`; "" when the notes of `source` are the same in both songs.
std::string changedAnswerSource(const Composition& madeOn, const Composition& now, const edit::RegenScope& source);
// The same for a stored version against the song `now`; "" also when the version is not an answer. Reads only.
std::string changedAnswerSource(WorkspaceService& service, std::string_view version, const Composition& now);

}  // namespace mg::ws
