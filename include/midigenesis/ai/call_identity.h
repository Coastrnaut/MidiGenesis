#pragma once
// MG-1228: provider call identity. Per provider call, the resolved sampler values the call actually carries and the
// runtime that answers it, written to an append-only JSON-lines log BEFORE the call is sent. Contract:
// specs/1228-mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro/contracts/call-identity.md.
// A sampler field is `requested` (the value sent) or `provider_default` (not sent; the provider's default applied).
// A runtime field is `known` (value; the weights hash also names its source `file` or `server`) or `unavailable` with a
// non-empty reason. Records hold no prompt, system or tool text, no credential and no file path. Values come from the
// request and the route's settings at send time; reading a record never consults current settings. The provider's own name
// is not stored either: it holds the address, and an address typed with a user name and password would carry them along.
// Part of mg_core: no Qt, no network (file I/O only through the durable append, like the budget journal).
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// MG-1693: schema 2 adds the runtime field context_length; writers write 2, readers accept 1 and 2.
inline constexpr const char* kCallIdentitySchema = "mg.provider_call_identity/2";
inline constexpr const char* kCallIdentitySchemaV1 = "mg.provider_call_identity/1";
inline constexpr const char* kContextNotReportedReason = "the runtime did not report a context length";
inline constexpr const char* kSchema1ContextReason = "not recorded by schema 1";
inline constexpr const char* kCloudRuntimeReason = "cloud provider: weights and runtime are not reported";
inline constexpr const char* kServerHashReason = "server hash is not a SHA-256";
// MG-1228: where each product log is kept, in the words of the identity.write_failed message.
inline constexpr const char* kStudioLogPlace = "The studio keeps this file next to the song library.";
inline constexpr const char* kClaudeCodeLogPlace = "The studio keeps this file in its Claude Code data folder, next to proof-budget.jsonl.";
inline constexpr const char* kFactoryRunLogPlace = "The song factory keeps this file in the run folder, next to the cells folder.";
inline constexpr const char* kCliCriticLogPlace = "The command line keeps this file in the MidiGenesis settings folder, next to consent-store.json.";
inline constexpr const char* kRuntimeNotGivenReason = "the runtime identity was not given for this route";

struct SamplerField {
    bool requested = false;  // false: provider_default
    double value = 0.0;      // the value sent (requested only)
    static SamplerField sent(double v) { return {true, v}; }
    static SamplerField providerDefault() { return {}; }
    bool operator==(const SamplerField&) const = default;
};

struct RuntimeField {
    bool known = false;
    std::string value;   // known: the value (weights: 64 lowercase hex)
    std::string source;  // weights only: file | server
    std::string reason;  // unavailable: non-empty reason
    static RuntimeField of(std::string v, std::string src = {}) { return {true, std::move(v), std::move(src), {}}; }
    static RuntimeField unavailable(std::string why) { return {false, {}, {}, std::move(why)}; }
    bool operator==(const RuntimeField&) const = default;
};

// What a route sends besides max tokens (unset = not sent).
struct SamplerSettings {
    std::optional<double> temperature, topP;
    std::optional<std::int64_t> topK, seed;
};
// The local compatible route: temperature and top_p from its settings; top_k and seed not sent unless given.
SamplerSettings compatibleSampler(double temperature, double topP);
// The Claude route: no sampler field is sent (provider defaults).
SamplerSettings claudeSampler();

struct RuntimeIdentity {
    RuntimeField weightsSha256 = RuntimeField::unavailable(kRuntimeNotGivenReason);
    RuntimeField runtimeName = RuntimeField::unavailable(kRuntimeNotGivenReason);
    RuntimeField runtimeVersion = RuntimeField::unavailable(kRuntimeNotGivenReason);
    // MG-1693: known = decimal digits > 0 with source "settings" (the route's connection settings at send time).
    RuntimeField contextLength = RuntimeField::unavailable(kRuntimeNotGivenReason);
};
// All runtime fields unavailable with kCloudRuntimeReason.
RuntimeIdentity cloudRuntime();
// MG-1693: the local compatible route. Weights, name and version are not given; the context length is the one its
// settings hold (known, source settings) when > 0, else unavailable with kContextNotReportedReason.
RuntimeIdentity localRuntime(int contextTokens);
// SHA-256 of the file's bytes (source file); a read failure gives unavailable with the error code. The path is not kept.
RuntimeField weightsFromFile(const std::filesystem::path& path);
// A server-reported hash: 64 hex characters (stored lower case, source server), else unavailable (kServerHashReason).
RuntimeField serverWeights(std::string_view hash);

struct CallIdentityRecord {
    std::int64_t call = 0;  // >= 1, order within the log
    std::string providerKind;  // the kind only, never the provider's name or address
    std::string model;
    SamplerField temperature, topP, topK, seed, maxTokens;
    RuntimeField weightsSha256, runtimeName, runtimeVersion;
    RuntimeField contextLength = RuntimeField::unavailable(kRuntimeNotGivenReason);  // MG-1693
    bool operator==(const CallIdentityRecord&) const = default;
};
Json callIdentityToJson(const CallIdentityRecord& r);
// Errors: identity.malformed (missing field, unknown state, value or reason rules broken, bad weights hash).
Result<CallIdentityRecord> callIdentityFromJson(const Json& j);
// The names of the fields that differ (sampler.temperature, runtime.weights_sha256, ...); provider/model/call ignored.
std::vector<std::string> differingIdentityFields(const CallIdentityRecord& a, const CallIdentityRecord& b);

CallIdentityRecord resolveCallIdentity(std::int64_t call, const ModelProvider& provider, const StructuredRequest& req,
                                       const SamplerSettings& sampler, const RuntimeIdentity& runtime);

// A line that is not a readable record: its 1-based line number and why. The line stays in the file as it is.
struct CallIdentityBadLine {
    std::size_t line = 0;
    std::string reason;
};
struct CallIdentityLogContents {
    std::vector<CallIdentityRecord> records;    // every good record, in file order
    std::vector<CallIdentityBadLine> badLines;  // damaged or torn lines
};

// Safe for several threads. Programs that share one log file take turns through a named process lock, so two windows
// never give out the same call number.
class CallIdentityLog {
public:
    explicit CallIdentityLog(std::filesystem::path path) : path_(std::move(path)) {}
    // keptWhere: one sentence that says where this log lives, for the identity.write_failed message (the message names the
    // file, never its folder path). The default is the studio window's: kStudioLogPlace.
    CallIdentityLog(std::filesystem::path path, std::string keptWhere) : path_(std::move(path)), keptWhere_(std::move(keptWhere)) {}
    const std::filesystem::path& path() const { return path_; }
    // One durable line. Error identity.write_failed (the io code in the message). failNextAppend: test switch.
    // Only ever adds to the end: a torn last line is kept and the record starts on a fresh line after it.
    Status append(const CallIdentityRecord& r);
    // Gives `make` the next call number, appends the record it returns and returns that record. The numbering continues
    // from the file: one more than the larger of the highest readable number and the count of lines, so the number a
    // damaged line may have held is not given out again. Error identity.write_failed (also when the log cannot be read, or
    // holds the largest possible number); its message names the log file and says what to do.
    Result<CallIdentityRecord> appendNext(const std::function<CallIdentityRecord(std::int64_t call)>& make);
    // The good records and the list of bad lines. A missing file reads as empty; an error means the file is unreadable.
    Result<CallIdentityLogContents> readAll() const;
    std::atomic<bool> failNextAppend{false};

private:
    struct Scan {
        CallIdentityLogContents contents;
        std::int64_t nextCall = 1;  // 0: the largest call number is already used
    };
    Result<Scan> scan() const;                        // caller holds mutex_
    Result<std::uintmax_t> appendStep(const RecordCheck& check);  // caller holds mutex_; returns the size of the log
    std::string lockName() const;
    Error writeFailed(const std::string& why) const;

    std::filesystem::path path_;
    std::string keptWhere_ = kStudioLogPlace;
    mutable std::mutex mutex_;
    // The next number and the file size it belongs to; another program's append changes the size and forces a new scan.
    std::int64_t nextCall_ = 0;
    std::uintmax_t knownSize_ = 0;
};

// Resolves the record for each call from the route's current settings (read at send time).
using CallIdentityResolver = std::function<CallIdentityRecord(std::int64_t call, const ModelProvider& provider, const StructuredRequest& req)>;
CallIdentityResolver fixedSettingsResolver(SamplerSettings sampler, RuntimeIdentity runtime);

// Writes the record before forwarding the send; when the write fails the inner provider is never called and the answer
// is a failed response (InvalidRequest, identity.write_failed). Safe for several threads when `inner` is: the record is
// written under the log's lock, the send runs outside it. The resolver is called under the log's lock.
class IdentityRecordingProvider final : public ModelProvider {
public:
    IdentityRecordingProvider(ModelProvider& inner, CallIdentityLog& log, CallIdentityResolver resolver);
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    StructuredResponse send(const StructuredRequest& req) override;
    std::int64_t calls() const { return calls_; }  // calls recorded by this provider (the log may hold more)

private:
    ModelProvider& inner_;
    CallIdentityLog& log_;
    CallIdentityResolver resolver_;
    std::atomic<std::int64_t> calls_{0};
};

}  // namespace mg::ai
