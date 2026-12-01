#include "midigenesis/shell/presentation.h"

#include <utility>

namespace mg::shell {

namespace {
constexpr std::string_view kWsIds[] = {"compose", "edit", "arrange", "analyze", "history"};
constexpr std::string_view kWsLabels[] = {"Compose", "Edit", "Arrange", "Analyze", "History"};
}  // namespace

std::string_view workspaceId(Workspace w) { return kWsIds[static_cast<std::size_t>(w)]; }
std::string_view workspaceLabel(Workspace w) { return kWsLabels[static_cast<std::size_t>(w)]; }
std::optional<Workspace> parseWorkspace(std::string_view id) {
    for (Workspace w : kWorkspaces)
        if (workspaceId(w) == id) return w;
    return std::nullopt;
}
std::string_view levelId(Level l) { return l == Level::Simple ? "simple" : "professional"; }
std::string_view levelLabel(Level l) { return l == Level::Simple ? "Simple" : "Professional"; }
std::optional<Level> parseLevel(std::string_view id) {
    if (id == "simple") return Level::Simple;
    if (id == "professional") return Level::Professional;
    return std::nullopt;
}

Status PresentationModel::publish(std::string revision, const Composition* song, bool readOnly) {
    if (!song) return Status::fail("shell.publish.no_song", "nothing to publish: the song owner gave no song");
    if (view_.serial > 0 && view_.revision == revision && view_.song == song && view_.readOnly == readOnly) return okStatus();
    view_.revision = std::move(revision);
    view_.song = song;
    view_.readOnly = readOnly;
    ++view_.serial;
    notifySong();
    return okStatus();
}

PresentationModel::ViewId PresentationModel::attachView(Workspace workspace, std::string name) {
    const ViewId id = nextView_++;
    attached_[id] = Attached{workspace, std::move(name), {}, 0, nullptr};
    return id;
}

void PresentationModel::detachView(ViewId id) { attached_.erase(id); }

const SongView& PresentationModel::read(ViewId id) {
    if (auto it = attached_.find(id); it != attached_.end()) {
        it->second.revision = view_.revision;
        it->second.serial = view_.serial;
        it->second.song = view_.song;
    }
    return view_;
}

std::vector<ViewReport> PresentationModel::views() const {
    std::vector<ViewReport> out;
    out.reserve(attached_.size());
    for (const auto& [id, a] : attached_) out.push_back({id, a.workspace, a.name, a.revision, a.serial, a.song});
    return out;
}

bool PresentationModel::allViewsCurrent() const {
    for (const auto& [id, a] : attached_)
        if (a.serial != view_.serial) return false;
    return true;
}

std::vector<std::string> PresentationModel::staleViews() const {
    std::vector<std::string> out;
    for (const auto& [id, a] : attached_)
        if (a.serial != view_.serial) out.push_back(a.name);
    return out;
}

bool PresentationModel::setWorkspace(Workspace w) {
    if (w == workspace_) return false;
    workspace_ = w;
    ++viewSerial_;
    notifyViewState();
    return true;
}

bool PresentationModel::setLevel(Level l) {
    if (l == level_) return false;
    level_ = l;
    ++viewSerial_;
    notifyViewState();
    return true;
}

std::size_t PresentationModel::subscribe(SongListener l) {
    const std::size_t t = nextToken_++;
    songListeners_[t] = std::move(l);
    return t;
}

std::size_t PresentationModel::subscribeViewState(ViewStateListener l) {
    const std::size_t t = nextToken_++;
    viewListeners_[t] = std::move(l);
    return t;
}

void PresentationModel::unsubscribe(std::size_t token) {
    songListeners_.erase(token);
    viewListeners_.erase(token);
}

void PresentationModel::notifySong() {
    std::vector<std::size_t> tokens;
    for (const auto& [t, l] : songListeners_) tokens.push_back(t);
    for (auto t : tokens) {
        auto it = songListeners_.find(t);  // a listener may have unsubscribed itself or another
        if (it == songListeners_.end()) continue;
        auto l = it->second;  // copy: the listener may erase its own entry while running
        l(view_);
    }
}

void PresentationModel::notifyViewState() {
    std::vector<std::size_t> tokens;
    for (const auto& [t, l] : viewListeners_) tokens.push_back(t);
    for (auto t : tokens) {
        auto it = viewListeners_.find(t);
        if (it == viewListeners_.end()) continue;
        auto l = it->second;
        l(workspace_, level_);
    }
}

}  // namespace mg::shell
