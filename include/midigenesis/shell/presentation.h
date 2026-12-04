#pragma once
// Studio 2.0 shared presentation model (MG-392). Qt-free, network-free (mg_core).
//
// One song, many views (docs/lab/engineering/rounds/round3/ux/information-architecture.md section 1): the studio document / song workspace
// owns the music; this model holds only view state and a NON-OWNING reference to the owner's current song together
// with its revision token. Every workspace view reads the song through read(), which records the revision it saw, so a
// check can prove that all five workspaces show the same revision (allViewsCurrent / staleViews). The model never
// stores a copy of the score, plan, locks or track list and is never saved in the song.
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg {
struct Composition;
}

namespace mg::shell {

enum class Workspace : std::uint8_t { Compose, Edit, Arrange, Analyze, History };
inline constexpr std::array<Workspace, 5> kWorkspaces{Workspace::Compose, Workspace::Edit, Workspace::Arrange,
                                                      Workspace::Analyze, Workspace::History};
std::string_view workspaceId(Workspace w);     // "compose", "edit", "arrange", "analyze", "history"
std::string_view workspaceLabel(Workspace w);  // "Compose", "Edit", "Arrange", "Analyze", "History" (MG-310 glossary)
std::optional<Workspace> parseWorkspace(std::string_view id);  // exact ids only

enum class Level : std::uint8_t { Simple, Professional };
std::string_view levelId(Level l);     // "simple", "professional"
std::string_view levelLabel(Level l);  // "Simple", "Professional"
std::optional<Level> parseLevel(std::string_view id);

// The published view of the song. `song` is the owner's object (non-owning) and is valid until the next publish.
struct SongView {
    std::string revision;              // owner's revision token ("legacy-<n>" or "w1-<seq>-<hash>")
    std::uint64_t serial = 0;          // advances on every changed publish (0 = nothing published yet)
    const Composition* song = nullptr; // non-owning
    bool readOnly = false;             // the song workspace is held by another instance (MG-327 lock)
};

struct ViewReport {
    std::size_t id = 0;
    Workspace workspace = Workspace::Compose;
    std::string name;
    std::string revision;  // last revision read ("" = never read)
    std::uint64_t serial = 0;
    const Composition* song = nullptr;  // song reference seen at the last read
};

class PresentationModel {
public:
    using ViewId = std::size_t;
    using SongListener = std::function<void(const SongView&)>;
    using ViewStateListener = std::function<void(Workspace, Level)>;

    // Owner only. Errors: shell.publish.no_song (null song; the current view is kept). Publishing the same revision,
    // song and read-only flag again is a no-op (no serial change, no notification).
    Status publish(std::string revision, const Composition* song, bool readOnly = false);
    const SongView& current() const { return view_; }

    ViewId attachView(Workspace workspace, std::string name);
    void detachView(ViewId id);
    // The view's read of the current song view; records the revision, serial and song reference it saw.
    const SongView& read(ViewId id);
    std::vector<ViewReport> views() const;
    bool allViewsCurrent() const;            // every attached view read the current serial (vacuously true with none)
    std::vector<std::string> staleViews() const;  // names of views behind the current serial

    // View state (never music). setX returns true and notifies once when the value changed.
    Workspace workspace() const { return workspace_; }
    bool setWorkspace(Workspace w);
    Level level() const { return level_; }
    bool setLevel(Level l);
    std::uint64_t viewSerial() const { return viewSerial_; }

    std::size_t subscribe(SongListener l);
    std::size_t subscribeViewState(ViewStateListener l);
    void unsubscribe(std::size_t token);

private:
    SongView view_;
    struct Attached {
        Workspace workspace;
        std::string name;
        std::string revision;
        std::uint64_t serial = 0;
        const Composition* song = nullptr;
    };
    std::map<ViewId, Attached> attached_;
    ViewId nextView_ = 1;
    Workspace workspace_ = Workspace::Compose;
    Level level_ = Level::Simple;
    std::uint64_t viewSerial_ = 0;
    std::size_t nextToken_ = 1;
    std::map<std::size_t, SongListener> songListeners_;
    std::map<std::size_t, ViewStateListener> viewListeners_;
    void notifySong();
    void notifyViewState();
};

}  // namespace mg::shell
