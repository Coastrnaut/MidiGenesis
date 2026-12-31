#pragma once
// Locks in a composer session (MG-3947). Contract: specs/3947-mg-3947-composer-session-song-locks/contracts/session-locks.md.
//
// A session works on a score of its own, made from its own plan. These functions give that score the locks of the open song,
// tell the roles what is locked, and give the score the locks that the song has by now (MG-4044). Whether a
// result may be stored is not decided here but by the lock rule (lock_check.h, workspace/lock_rule.h). Part of mg_core: no Qt,
// no files, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"

namespace mg::orch {

struct SongCompile {
    mgl::CompileResult made;
    std::string lockReason;  // why a lock of the song is in the way; then there is no composition
};
// Compiles the plan over the locks of `song`; without locks as mgl::compile. `options.base` is set here. A plan that does not
// compile alone either has an error of its own: then `lockReason` stays empty and the diagnostics say what is wrong.
SongCompile compileOverSong(const mgl::Document& plan, mgl::CompileOptions options, const Composition& song);

inline constexpr std::size_t kMaxLockNote = 1500;
// The paragraph that tells a role what is locked, at most kMaxLockNote characters; empty when nothing is locked.
std::string lockNote(const Composition& song);

// Adds the paragraph to the system text of each request. Everything else passes through.
class LockNotedProvider : public ai::ModelProvider {
public:
    LockNotedProvider(ai::ModelProvider& inner, std::string note) : inner_(inner), note_(std::move(note)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override;
    std::optional<ai::ProviderFailure> refusalBeforeSend(const ai::StructuredRequest& req) const override;  // MG-4314: with the paragraph
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    ai::StructuredRequest noted(ai::StructuredRequest req) const;
    ai::ModelProvider& inner_;
    std::string note_;
};

// `result` with exactly the locks of `song` that have their counterpart there (MG-4044: every lock of a session comes from the
// open song, so any other lock was taken away since). A track is found by its number, else by a name that only one
// track has; a note by its number in that track; a chord by its place, start and symbol; a section by its name and first bar;
// region locks are taken as stored. A lock without a counterpart stays missing, and the lock rule names it.
Composition withLocksOf(const Composition& song, Composition result);

// MG-4044: true when the two songs differ in nothing but their locks; also when they are equal.
bool onlyLocksDiffer(const Composition& before, const Composition& after);

}  // namespace mg::orch
