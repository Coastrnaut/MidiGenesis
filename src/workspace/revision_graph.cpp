// Revision graph (MG-377). See include/midigenesis/workspace/revision_graph.h and
// specs/377-mg-377-revision-graph/contracts/revision-graph.md.
#include "midigenesis/workspace/revision_graph.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxParents = 8;

void add(GraphReport& r, std::string code, std::string subject, std::string detail) {
    r.findings.push_back({std::move(code), std::move(subject), std::move(detail)});
}

}  // namespace

bool GraphReport::has(const std::string& code) const {
    return std::any_of(findings.begin(), findings.end(), [&](const GraphFinding& f) { return f.code == code; });
}

bool GraphReport::has(const std::string& code, const std::string& subject) const {
    return std::any_of(findings.begin(), findings.end(), [&](const GraphFinding& f) { return f.code == code && f.subject == subject; });
}

RevisionGraph RevisionGraph::fromRecords(std::vector<RevisionRecord> revisions, std::vector<BranchRecord> branches, std::uint64_t maxSequence) {
    RevisionGraph g;
    for (auto& r : revisions) {
        RevisionId id = r.id;
        g.nodes_.insert_or_assign(id, std::move(r));
    }
    g.branches_ = std::move(branches);
    g.maxSequence_ = maxSequence;
    return g;
}

Result<RevisionGraph> RevisionGraph::load(StoreReader& reader) {
    auto branches = reader.branches();
    if (!branches.ok()) return branches.error();
    auto max = reader.maxSequence();
    if (!max.ok()) return max.error();
    std::map<RevisionId, RevisionRecord> found;
    std::set<RevisionId> seen;
    std::vector<RevisionId> stack;
    for (const auto& b : branches.value()) {
        if (b.head) stack.push_back(*b.head);
        if (b.forkedFrom) stack.push_back(*b.forkedFrom);
    }
    while (!stack.empty()) {
        RevisionId id = stack.back();
        stack.pop_back();
        if (!seen.insert(id).second) continue;
        auto r = reader.revision(id);
        if (!r.ok()) return r.error();
        if (!r.value()) continue;  // reported by check()
        for (const auto& p : r.value()->parents) stack.push_back(p);
        found.emplace(id, std::move(*r.value()));
    }
    RevisionGraph g;
    g.nodes_ = std::move(found);
    g.branches_ = std::move(branches).take();
    g.maxSequence_ = max.value();
    // MG-389: sequences of candidates the person removed by an explicit cleanup are recorded, not missing.
    if (auto ws = reader.workspace(); ws.ok() && ws.value()) {
        auto events = reader.eventsFor(ws.value()->id.str());
        if (!events.ok()) return events.error();
        for (const auto& e : events.value()) {
            if (e.kind != "history.cleanup") continue;
            auto j = Json::parse(e.payload);
            if (!j.ok() || !j->isObject() || !j.value()["revisions"].isArray()) continue;
            for (const auto& r : j.value()["revisions"].asArray())
                if (r["sequence"].isInt() && r["sequence"].asInt() > 0) g.removedSequences_.insert(static_cast<std::uint64_t>(r["sequence"].asInt()));
        }
    }
    return g;
}

const RevisionRecord* RevisionGraph::node(const RevisionId& id) const {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

std::vector<RevisionRecord> RevisionGraph::records() const {
    std::vector<RevisionRecord> out;
    out.reserve(nodes_.size());
    for (const auto& [id, r] : nodes_) out.push_back(r);
    std::sort(out.begin(), out.end(), [](const RevisionRecord& a, const RevisionRecord& b) {
        return a.sequence != b.sequence ? a.sequence < b.sequence : a.id < b.id;
    });
    return out;
}

std::vector<RevisionId> RevisionGraph::topologicalOrder() const {
    std::vector<RevisionId> out;
    for (const auto& r : records()) out.push_back(r.id);
    return out;
}

std::vector<RevisionId> RevisionGraph::children(const RevisionId& id) const {
    std::vector<const RevisionRecord*> kids;
    for (const auto& [cid, r] : nodes_)
        if (std::find(r.parents.begin(), r.parents.end(), id) != r.parents.end()) kids.push_back(&r);
    std::sort(kids.begin(), kids.end(), [](const RevisionRecord* a, const RevisionRecord* b) { return a->sequence < b->sequence; });
    std::vector<RevisionId> out;
    for (const auto* k : kids) out.push_back(k->id);
    return out;
}

namespace {

std::set<RevisionId> ancestorsOf(const std::map<RevisionId, RevisionRecord>& nodes, const RevisionId& start) {
    std::set<RevisionId> out;
    std::vector<RevisionId> stack{start};
    while (!stack.empty()) {
        RevisionId id = stack.back();
        stack.pop_back();
        auto it = nodes.find(id);
        if (it == nodes.end() || !out.insert(id).second) continue;
        for (const auto& p : it->second.parents) stack.push_back(p);
    }
    return out;
}

}  // namespace

bool RevisionGraph::isAncestor(const RevisionId& a, const RevisionId& b) const {
    if (!nodes_.count(a) || !nodes_.count(b)) return false;
    return ancestorsOf(nodes_, b).count(a) > 0;
}

std::optional<RevisionId> RevisionGraph::nearestCommonAncestor(const RevisionId& a, const RevisionId& b) const {
    if (!nodes_.count(a) || !nodes_.count(b)) return std::nullopt;
    const auto left = ancestorsOf(nodes_, a);
    const auto right = ancestorsOf(nodes_, b);
    std::optional<RevisionId> best;
    std::uint64_t bestSeq = 0;
    for (const auto& id : left) {
        if (!right.count(id)) continue;
        const auto seq = nodes_.at(id).sequence;
        if (!best || seq > bestSeq) {
            best = id;
            bestSeq = seq;
        }
    }
    return best;
}

std::vector<RevisionId> RevisionGraph::mergeBases(const RevisionId& a, const RevisionId& b) const {
    if (!nodes_.count(a) || !nodes_.count(b)) return {};
    const auto left = ancestorsOf(nodes_, a);
    const auto right = ancestorsOf(nodes_, b);
    std::vector<RevisionId> common;
    for (const auto& id : left)
        if (right.count(id)) common.push_back(id);
    // A common ancestor reachable from another (different) common ancestor is not a candidate base.
    std::set<RevisionId> dominated;
    for (const auto& c : common) {
        auto below = ancestorsOf(nodes_, c);
        below.erase(c);
        for (const auto& d : below) dominated.insert(d);
    }
    std::vector<RevisionId> out;
    for (const auto& c : common)
        if (!dominated.count(c)) out.push_back(c);
    std::sort(out.begin(), out.end(), [&](const RevisionId& x, const RevisionId& y) { return nodes_.at(x).sequence < nodes_.at(y).sequence; });
    return out;
}

GraphReport RevisionGraph::check() const {
    GraphReport rep;
    rep.nodes = nodes_.size();
    rep.branches = branches_.size();
    const auto ordered = records();
    for (const auto& r : ordered) rep.edges += r.parents.size();

    std::set<BranchId> branchIds;
    for (const auto& b : branches_) branchIds.insert(b.id);

    // Heads and fork points exist.
    for (const auto& b : branches_) {
        if (!b.head) add(rep, "ws.graph.head_missing", b.id.str(), "branch has no head");
        else if (!nodes_.count(*b.head)) add(rep, "ws.graph.head_missing", b.id.str(), "head " + b.head->str() + " does not exist");
        if (b.forkedFrom && !nodes_.count(*b.forkedFrom))
            add(rep, "ws.graph.fork", b.id.str(), "fork point " + b.forkedFrom->str() + " does not exist");
    }

    // Parents: present, distinct, bounded and saved before the child.
    for (const auto& r : ordered) {
        if (r.parents.size() > kMaxParents)
            add(rep, "ws.graph.parents", r.id.str(), std::to_string(r.parents.size()) + " parents (at most 8)");
        std::set<RevisionId> distinct(r.parents.begin(), r.parents.end());
        if (distinct.size() != r.parents.size()) add(rep, "ws.graph.parent_duplicate", r.id.str(), "a parent is named twice");
        for (const auto& p : r.parents) {
            if (p == r.id) {
                add(rep, "ws.graph.cycle", r.id.str(), "revision is its own parent");
                continue;
            }
            auto it = nodes_.find(p);
            if (it == nodes_.end()) add(rep, "ws.graph.parent_missing", r.id.str(), "parent " + p.str() + " does not exist");
            else if (it->second.sequence >= r.sequence)
                add(rep, "ws.graph.parent_order", r.id.str(),
                    "parent " + p.str() + " (sequence " + std::to_string(it->second.sequence) + ") is not older than sequence " +
                        std::to_string(r.sequence));
        }
        if (!branchIds.count(r.branch)) add(rep, "ws.graph.branch_missing", r.id.str(), "branch " + r.branch.str() + " does not exist");
    }

    // Cycles, independently of the sequence rule (iterative three-colour depth-first search).
    {
        std::map<RevisionId, int> colour;  // 0 white, 1 on stack, 2 done
        std::set<RevisionId> reported;
        for (const auto& r : ordered) {
            if (colour[r.id] != 0) continue;
            std::vector<std::pair<RevisionId, std::size_t>> stack{{r.id, 0}};
            colour[r.id] = 1;
            while (!stack.empty()) {
                auto& [id, next] = stack.back();
                const auto& parents = nodes_.at(id).parents;
                if (next < parents.size()) {
                    const RevisionId p = parents[next++];
                    if (p == id || !nodes_.count(p)) continue;
                    if (colour[p] == 1) {
                        if (reported.insert(p).second) add(rep, "ws.graph.cycle", p.str(), "revision is its own ancestor");
                    } else if (colour[p] == 0) {
                        colour[p] = 1;
                        stack.push_back({p, 0});
                    }
                } else {
                    colour[id] = 2;
                    stack.pop_back();
                }
            }
        }
    }

    // Sequences: unique, contiguous from 1, and every stored version reachable.
    {
        std::map<std::uint64_t, std::size_t> count;
        for (const auto& r : ordered) ++count[r.sequence];
        for (const auto& [seq, n] : count)
            if (n > 1) add(rep, "ws.graph.sequence", "", "sequence " + std::to_string(seq) + " is used " + std::to_string(n) + " times");
        for (std::uint64_t s = 1; s <= maxSequence_ && rep.findings.size() < 10000; ++s)
            if (!count.count(s) && !removedSequences_.count(s))
                add(rep, "ws.graph.sequence", "", "sequence " + std::to_string(s) + " is missing");
        if (!count.empty() && count.rbegin()->first > maxSequence_)
            add(rep, "ws.graph.sequence", "", "sequence above the stored maximum " + std::to_string(maxSequence_));
    }

    // Exactly one root: sequence 1 on the main branch.
    {
        std::vector<const RevisionRecord*> roots;
        for (const auto& r : ordered)
            if (r.parents.empty()) roots.push_back(&r);
        const BranchRecord* main = nullptr;
        for (const auto& b : branches_)
            if (b.kind == BranchKind::Main) main = &b;
        if (roots.size() != 1) {
            for (const auto* r : roots) add(rep, "ws.graph.root", r->id.str(), std::to_string(roots.size()) + " roots");
            if (roots.empty() && !ordered.empty()) add(rep, "ws.graph.root", "", "no root");
        } else if (roots.front()->sequence != 1 || !main || roots.front()->branch != main->id) {
            add(rep, "ws.graph.root", roots.front()->id.str(), "the root must be sequence 1 on the main branch");
        }
    }

    // Branch chains: a branch's own versions are exactly its first-parent chain from the head down to the fork point
    // (main: down to the root).
    for (const auto& b : branches_) {
        if (!b.head || !nodes_.count(*b.head)) continue;
        std::set<RevisionId> chain;
        std::optional<RevisionId> cur = b.head;
        std::optional<RevisionId> stop;
        while (cur) {
            auto it = nodes_.find(*cur);
            if (it == nodes_.end()) break;
            if (it->second.branch != b.id) {
                stop = cur;
                break;
            }
            if (!chain.insert(*cur).second) break;  // cycle, reported above
            cur = it->second.parents.empty() ? std::nullopt : std::optional<RevisionId>(it->second.parents.front());
        }
        if (b.kind == BranchKind::Main) {
            if (stop) add(rep, "ws.graph.fork", b.id.str(), "main's first-parent chain leaves main at " + stop->str());
        } else if (stop != b.forkedFrom) {
            add(rep, "ws.graph.fork", b.id.str(),
                "first-parent chain ends at " + (stop ? stop->str() : std::string("the root")) + " but the fork point is " +
                    (b.forkedFrom ? b.forkedFrom->str() : std::string("unset")));
        }
        for (const auto& r : ordered)
            if (r.branch == b.id && !chain.count(r.id))
                add(rep, "ws.graph.orphan", r.id.str(), "not on the first-parent chain of branch " + b.id.str());
    }
    return rep;
}

Result<GraphReport> verifyRevisionGraph(StoreReader& reader, bool content) {
    auto g = RevisionGraph::load(reader);
    if (!g.ok()) return g.error();
    GraphReport rep = g->check();
    rep.contentChecked = content;
    if (!content) return rep;
    const BlobStore& blobs = reader.blobs();
    for (const auto& r : g->records()) {
        auto bytes = blobs.get(r.envelopeHash, BlobKind::Envelope);
        if (!bytes.ok()) {
            add(rep, "ws.graph.content", r.id.str(), "envelope: " + bytes.error().code);
            continue;
        }
        std::string blobError;
        auto env = decodeEnvelope(bytes.value(), [&](const std::string& h) -> std::optional<std::string> {
            auto b = blobs.get(h);
            if (b.ok()) return b.value();
            if (blobError.empty()) blobError = b.error().code;
            return std::nullopt;
        });
        if (!env.ok()) {
            add(rep, "ws.graph.content", r.id.str(), "decode: " + (blobError.empty() ? env.error().code : blobError));
            continue;
        }
        auto enc = encodeEnvelope(env.value());
        if (!enc.ok()) {
            add(rep, "ws.graph.content", r.id.str(), "encode: " + enc.error().code);
            continue;
        }
        const auto& e = enc.value();
        if (e.envelope.hash != r.envelopeHash) add(rep, "ws.graph.content", r.id.str(), "envelope hash differs");
        if (e.score.hash != r.scoreHash) add(rep, "ws.graph.content", r.id.str(), "score hash differs");
        if (e.constraints.hash != r.constraintHash) add(rep, "ws.graph.content", r.id.str(), "constraint hash differs");
        if (e.locks.hash != r.lockHash) add(rep, "ws.graph.content", r.id.str(), "lock hash differs");
        if (env->planState != r.planState) add(rep, "ws.graph.content", r.id.str(), "plan state differs");
        const std::optional<std::string> plan = e.plan ? std::optional<std::string>(e.plan->hash) : std::nullopt;
        if (plan != r.planHash) add(rep, "ws.graph.content", r.id.str(), "plan hash differs");
    }
    return rep;
}

}  // namespace mg::ws
