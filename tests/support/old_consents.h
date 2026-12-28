#pragma once
// MG-4365, MG-4353: the text of a consent store that grew for weeks: 272 song grants for mock and replay from several versions of
// the program (with and without a place, with and without a file hash) and one provider grant to a host that doesn't exist.
// Everything in it is made up.
#include <string>

#include "midigenesis/core/json.h"

namespace mg::testsupport {

struct OldConsents {
    std::string text;
    int songs = 0;       // song grants that this version reads
    int unreadable = 0;  // song grants with a place and no file hash, or the other way round: never a consent
};

inline OldConsents oldConsents(bool withProvider = true) {
    const auto digits = [](int n, std::size_t length) {
        std::string s = std::to_string(n);
        return std::string(length - s.size(), '0') + s;
    };
    OldConsents old;
    Json grants = Json::array();
    for (int i = 0; i < 272; ++i) {
        Json g = Json::object();
        g["kind"] = "song";
        g["project"] = "00000000-0000-4000-8000-" + digits(i / 2, 12);
        g["anchor"] = digits(i / 2, 32);
        g["scope"] = i % 2 ? "replay" : "mock";
        const bool place = i % 8 >= 4, file = i % 8 >= 6 || i % 8 == 3;
        if (place) g["place"] = digits(i, 64);
        if (file) g["file"] = digits(i, 64);
        g["actor"] = "cli";
        g["recorded_at"] = "2026-01-01T00:00:00.000Z";
        g["source"] = "recorded";
        ++(place == file ? old.songs : old.unreadable);
        grants.push(g);
    }
    if (withProvider) {
        Json g = Json::object();
        g["kind"] = "provider";
        g["provider"] = "openai-compatible@example.invalid";
        g["destination"] = "https://example.invalid:443";
        g["model"] = "made-up";
        g["actor"] = "studio";
        g["recorded_at"] = "2026-01-01T00:00:00.000Z";
        g["source"] = "recorded";
        grants.push(g);
    }
    Json store = Json::object();
    store["schema"] = "mg.consent.store/1";
    store["grants"] = grants;
    store["imports"] = Json::array();
    old.text = store.dump() + "\n";
    return old;
}

}  // namespace mg::testsupport
