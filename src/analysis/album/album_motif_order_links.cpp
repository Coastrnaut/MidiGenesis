// MG-1415: adjacent-pair motif links of the album order and a seeded shuffled order. See the header.
#include "midigenesis/analysis/album_motif_order_links.h"

#include <cstdint>
#include <numeric>

#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

bool carries(const AlbumMotifCell& c) {
    if (!c.measured) return false;
    for (const auto& o : c.occurrences)
        if (o.type != "fragmented") return true;
    return false;
}

OrderLinks linksOf(const AlbumMotifResult& m, const std::vector<std::size_t>& order, const std::vector<AlbumSongInput>& songs) {
    OrderLinks l;
    if (m.status != "searched") return l;  // MG-5339: nothing was looked for, so there is nothing to say about a pair
    for (std::size_t i = 0; i + 1 < order.size(); ++i) {
        OrderLinkPair p;
        p.from = songs[order[i]].id;
        p.to = songs[order[i + 1]].id;
        const bool known = order[i] < m.cells.size() && order[i + 1] < m.cells.size();
        p.linked = known && carries(m.cells[order[i]]) && carries(m.cells[order[i + 1]]);
        l.linked += p.linked;
        l.pairs.push_back(std::move(p));
    }
    return l;
}

Json linksJson(const OrderLinks& l) {
    Json j = Json::object();
    Json pairs = Json::array();
    for (const auto& p : l.pairs) {
        Json e = Json::object();
        e["from"] = p.from;
        e["to"] = p.to;
        e["linked"] = p.linked;
        pairs.push(std::move(e));
    }
    j["pairs"] = pairs;
    j["linked"] = static_cast<std::uint64_t>(l.linked);
    return j;
}

Json idsJson(const std::vector<std::string>& ids) {
    Json a = Json::array();
    for (const auto& id : ids) a.push(Json(id));
    return a;
}

}  // namespace

std::optional<std::vector<std::size_t>> shuffledPositions(std::size_t n, std::uint64_t seed) {
    if (n < 2) return std::nullopt;
    RandomStream rng(seed);
    std::vector<std::size_t> perm(n);
    for (int k = 0; k < kOrderLinkDraws; ++k) {
        std::iota(perm.begin(), perm.end(), std::size_t{0});
        rng.shuffle(perm);
        for (std::size_t i = 0; i < n; ++i)
            if (perm[i] != i) return perm;
    }
    // Practically unreachable (n >= 2): reverse the order.
    for (std::size_t i = 0; i < n; ++i) perm[i] = n - 1 - i;
    return perm;
}

AlbumMotifOrderLinks albumMotifOrderLinks(const AlbumMotifMap& map, std::uint64_t seed) {
    AlbumMotifOrderLinks out;
    out.seed = seed;
    std::vector<std::size_t> identity(map.songs.size());
    std::iota(identity.begin(), identity.end(), std::size_t{0});
    for (const auto& s : map.songs) out.albumOrder.push_back(s.id);
    const auto shuffled = shuffledPositions(map.songs.size(), seed);
    if (shuffled) {
        std::vector<std::string> ids;
        for (auto i : *shuffled) ids.push_back(map.songs[i].id);
        out.shuffledOrder = ids;
    }
    for (const auto& m : map.motifs) {
        MotifOrderLinks ml;
        ml.name = m.name;
        ml.status = m.status;
        ml.album = linksOf(m, identity, map.songs);
        if (shuffled) ml.shuffled = linksOf(m, *shuffled, map.songs);
        out.motifs.push_back(std::move(ml));
    }
    return out;
}

Json albumMotifOrderLinksJson(const AlbumMotifOrderLinks& links) {
    Json j = Json::object();
    j["schema"] = kAlbumMotifOrderLinksSchema;
    j["seed"] = links.seed;
    Json album = Json::object();
    album["order"] = idsJson(links.albumOrder);
    j["album"] = album;
    if (links.shuffledOrder) {
        Json sh = Json::object();
        sh["order"] = idsJson(*links.shuffledOrder);
        j["shuffled"] = sh;
    } else {
        j["shuffled"] = Json();
        j["shuffled_note"] = kNoOtherOrderNote;
    }
    Json motifs = Json::array();
    for (const auto& m : links.motifs) {
        Json e = Json::object();
        e["name"] = m.name;
        e["status"] = m.status;
        e["album"] = linksJson(m.album);
        e["shuffled"] = m.shuffled ? linksJson(*m.shuffled) : Json();
        motifs.push(std::move(e));
    }
    j["motifs"] = motifs;
    return j;
}

}  // namespace mg::analysis
