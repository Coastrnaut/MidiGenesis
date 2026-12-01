// Read models (MG-326). See include/midigenesis/workspace/read_model.h.
#include "midigenesis/workspace/read_model.h"

#include <utility>

namespace mg::ws {

ReadModelPtr buildReadModel(const Snapshot& s, UtcTime publishedAt) {
    auto m = std::make_shared<ReadModel>();
    m->workspace = s.workspace;
    m->branch = s.branch;
    m->revision = s.revision.id;
    m->sequence = s.revision.sequence;
    m->token = s.token;
    m->envelope = s.envelope;
    for (const auto& t : s.envelope.score.tracks) {
        TrackSummary ts;
        ts.id = t.id;
        ts.name = t.name;
        ts.role = roleName(t.role);
        ts.channel = t.channel;
        ts.notes = t.notes.size();
        ts.locked = t.locked;
        ts.muted = t.muted;
        m->totalNotes += ts.notes;
        m->tracks.push_back(std::move(ts));
    }
    m->publishedAt = publishedAt;
    return m;  // converted to shared_ptr<const ReadModel>: no one can modify it afterwards
}

bool ReadModelPublisher::publish(ReadModelPtr model) {
    if (!model) return false;
    std::vector<Subscriber> toNotify;
    {
        std::lock_guard lock(mutex_);
        auto it = current_.find(model->branch.name);
        if (it != current_.end() && it->second && it->second->sequence >= model->sequence) return false;
        current_[model->branch.name] = model;
        ++publications_;
        for (const auto& [id, sub] : subscribers_) toNotify.push_back(sub);
    }
    // Outside the lock: subscribers may read the publisher; one failing subscriber does not affect the others.
    for (const auto& sub : toNotify) {
        try {
            sub(model);
        } catch (...) {
        }
    }
    return true;
}

ReadModelPtr ReadModelPublisher::current(std::string_view branch) const {
    std::lock_guard lock(mutex_);
    auto it = current_.find(branch);
    return it == current_.end() ? nullptr : it->second;
}

RenderTicket ReadModelPublisher::beginRender(const ReadModelPtr& model) const {
    if (!model) return {};
    return RenderTicket{model->branch.name, model->token};
}

bool ReadModelPublisher::isCurrent(const RenderTicket& ticket) const {
    auto cur = current(ticket.branch);
    return cur && cur->token == ticket.token;
}

std::uint64_t ReadModelPublisher::subscribe(Subscriber subscriber) {
    std::lock_guard lock(mutex_);
    const std::uint64_t id = nextSubscriber_++;
    subscribers_[id] = std::move(subscriber);
    return id;
}

void ReadModelPublisher::unsubscribe(std::uint64_t id) {
    std::lock_guard lock(mutex_);
    subscribers_.erase(id);
}

std::uint64_t ReadModelPublisher::publications() const {
    std::lock_guard lock(mutex_);
    return publications_;
}

}  // namespace mg::ws
