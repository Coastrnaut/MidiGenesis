#pragma once
// MG-3799 (R8-350, AC-3 and AC-4): what each provider route did with the requests of this program run. Three separate
// figures per route (texts replaced, bind check, network requests started) and, per model, how many requests
// were prepared and how many were refused because a text was too long (MG-4314; no text is ever cut). Nothing is added up over routes or models. Counts, route names and model names only: no text,
// address or key. In memory only. Pure C++20, Qt-free.
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"

namespace mg::ai {

inline constexpr const char* kSendReportSchema = "mg.ai.send_report/2";

enum class SendRoute { ClaudeApi, LocalServer, ClaudeCode };                 // order of the report
enum class BindCheck { NotApplicable, ThisComputer, NotThisComputer };       // the later (worse) finding wins

// What one send did.
struct SendObservation {
    SendRoute route = SendRoute::ClaudeApi;
    std::string model;
    bool prepared = false;  // the request passed the privacy step
    bool tooLong = false;   // refused by the privacy step: a text was over the limit (never together with prepared)
    int replacements = 0;
    BindCheck bind = BindCheck::NotApplicable;
    std::uint64_t networkRequests = 0;  // started by this program; ignored for ClaudeCode, which cannot be counted
};

class SendReport {
public:
    // Thread-safe. A send that was neither prepared, too long nor started a request changes nothing.
    void add(const SendObservation& o);
    Json toJson() const;
    std::string text() const;  // one line per used route, for the provider window

private:
    struct ModelCount {
        std::int64_t prepared = 0, tooLong = 0;
    };
    struct Route {
        std::map<std::string, ModelCount> models;
        std::int64_t replacements = 0;
        BindCheck bind = BindCheck::NotApplicable;
        std::optional<std::uint64_t> networkRequests;  // empty: not counted
    };
    mutable std::mutex m_;
    std::map<SendRoute, Route> routes_;
};

}  // namespace mg::ai
