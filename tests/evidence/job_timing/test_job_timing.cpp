// MG-1326 backlog.cap_0040.ac01_job_interval_contains_provider and
// backlog.cap_0040.ac02_provider_source_distinct_when_unavailable: the JobTimer with an injected clock (no sleeping, no
// provider, no mock provider, no file). Usage: mg_evidence_job_timing_test ac01|ac02. Prints "job timing: OK".
//   ac01  independent injected delays (queue 300 ms, provider 1200 ms, write 50 ms) each appear exactly in their own
//         field; changing only the provider delay changes only the provider fields and job_ms; several calls give a
//         span from the first send to the last answer; zero queue and a sub-millisecond call give 0.
//   ac02  unknown provider timing is `unavailable` with null provider fields (never 0, never job_ms); per-call
//         durations only are `audit_duration` (busy filled, span null); no call is `none_sent`; a mock is labelled; a
//         cancelled job has no write time; a record whose provider fields contradict its source is refused.
#include "job_timing.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

void checkInt(const mg::Json& rec, const char* field, std::int64_t want, const std::string& label) {
    const mg::Json& v = rec[field];
    const bool good = v.isInt() && v.asInt() == want;
    check(good, label + ": " + field + " is " + (v.isNull() ? std::string("null") : v.dump()) + ", want " +
                    std::to_string(want));
}

void checkNull(const mg::Json& rec, const char* field, const std::string& label) {
    check(rec[field].isNull(), label + ": " + field + " should be null (unknown), is " + rec[field].dump());
}

// One job on an injected clock: queue wait, then each provider call (with `gap` ms between calls), then the write.
struct Plan {
    std::int64_t queue = 0;
    std::vector<std::int64_t> calls;  // provider delays in ms
    std::int64_t gap = 0;             // ms between one answer and the next send
    std::int64_t lead = 0;            // ms between the start and the first send
    std::int64_t write = 0;
    bool cancel = false;
};

mg::Json runJob(const Plan& p, bool providerCalled = true, bool mock = false) {
    std::int64_t t = 100000;  // arbitrary origin
    JobTimer timer([&t] { return t; });
    timer.queued();
    t += p.queue;
    timer.started();
    t += p.lead;
    for (std::size_t i = 0; i < p.calls.size(); ++i) {
        if (i > 0) t += p.gap;
        timer.providerSend();
        t += p.calls[i];
        timer.providerAnswer();
    }
    if (p.cancel) {
        timer.cancelled();
    } else {
        timer.writeStarted();
        t += p.write;
        timer.written();
    }
    return timer.record("song-01", 1, mock, providerCalled);
}

void ac01() {
    const std::string L = "ac01";
    Plan p;
    p.queue = 300;
    p.calls = {1200};
    p.write = 50;
    const mg::Json a = runJob(p);
    check(a["schema"].asString() == kJobTimingSchema, L + ": schema");
    check(a["provider_source"].asString() == "measured", L + ": source measured");
    checkInt(a, "queue_ms", 300, L);
    checkInt(a, "provider_span_ms", 1200, L);
    checkInt(a, "provider_busy_ms", 1200, L);
    checkInt(a, "provider_calls", 1, L);
    checkInt(a, "write_ms", 50, L);
    checkInt(a, "other_ms", 0, L);
    checkInt(a, "job_ms", 1550, L);
    check(a["ended"].asString() == "written", L + ": ended written");
    check(a["provider_mock"].isBool() && !a["provider_mock"].asBool(true), L + ": not a mock");
    check(a.size() == 19, L + ": the record has exactly the 19 fields of data-model.md, has " + std::to_string(a.size()));
    check(checkTiming(a).empty(), L + ": the honest record passes the check, got " + checkTiming(a));

    // Only the provider delay changes: only the provider fields and job_ms move.
    Plan q = p;
    q.calls = {700};
    const mg::Json b = runJob(q);
    checkInt(b, "queue_ms", 300, L + " provider 700");
    checkInt(b, "write_ms", 50, L + " provider 700");
    checkInt(b, "other_ms", 0, L + " provider 700");
    checkInt(b, "provider_span_ms", 700, L + " provider 700");
    checkInt(b, "provider_busy_ms", 700, L + " provider 700");
    checkInt(b, "job_ms", 1050, L + " provider 700");
    for (const char* f : {"queue_entered_ms", "started_ms", "provider_first_send_ms", "queue_ms", "write_ms", "other_ms",
                          "provider_source", "provider_calls"})
        check(a[f] == b[f], L + ": changing the provider delay changed " + f);
    check(checkTiming(b).empty(), L + ": provider 700 passes");

    // Only the queue wait changes, then only the write (SC-002): each moves its own field and job_ms, and no other duration.
    struct Vary {
        const char* what;
        Plan plan;
        const char* field;
        std::int64_t value, job;
    };
    Plan qv = p, wv = p;
    qv.queue = 900;
    wv.write = 400;
    for (const auto& c : {Vary{"queue 900", qv, "queue_ms", 900, 2150}, Vary{"write 400", wv, "write_ms", 400, 1900}}) {
        const std::string l = L + " " + c.what;
        const mg::Json r = runJob(c.plan);
        checkInt(r, c.field, c.value, l);
        checkInt(r, "job_ms", c.job, l);
        for (const char* f : {"queue_ms", "write_ms", "provider_span_ms", "provider_busy_ms", "other_ms", "provider_calls", "provider_source"})
            if (std::string(f) != c.field) check(a[f] == r[f], l + ": it changed " + f);
        check(checkTiming(r).empty(), l + ": passes, got " + checkTiming(r));
    }

    // The provider time and the job total (FR-005): 1 ms apart is still the copied total while the job waited or wrote; a job
    // that did neither has a provider time equal to its total, and that is honest.
    Plan tight;
    tight.queue = 1;
    tight.calls = {1000};
    check(checkTiming(runJob(tight)) == "provider_copied", L + ": provider time 1 ms under the total with a queue wait, got " + checkTiming(runJob(tight)));
    tight.queue = 2;
    check(checkTiming(runJob(tight)).empty(), L + ": 2 ms under the total passes, got " + checkTiming(runJob(tight)));
    tight.queue = 0;
    const mg::Json whole = runJob(tight);
    check(whole["provider_span_ms"] == whole["job_ms"] && checkTiming(whole).empty(),
          L + ": a job that only called the provider passes, got " + checkTiming(whole));

    // Several calls: span from the first send to the last answer, busy the sum of the calls.
    Plan m;
    m.queue = 300;
    m.lead = 10;
    m.calls = {100, 200, 300};
    m.gap = 50;
    m.write = 50;
    const mg::Json c = runJob(m);
    checkInt(c, "provider_calls", 3, L + " three calls");
    checkInt(c, "provider_span_ms", 700, L + " three calls");
    checkInt(c, "provider_busy_ms", 600, L + " three calls");
    check(c["provider_last_answer_ms"].asInt() - c["provider_first_send_ms"].asInt() == 700,
          L + " three calls: span is last answer minus first send");
    check(c["provider_busy_ms"].asInt() <= c["provider_span_ms"].asInt(), L + " three calls: busy <= span");
    checkInt(c, "other_ms", 10, L + " three calls");
    checkInt(c, "job_ms", 1060, L + " three calls");
    check(checkTiming(c).empty(), L + ": three calls pass");

    // No queue wait gives 0, not null.
    Plan z = p;
    z.queue = 0;
    const mg::Json d = runJob(z);
    checkInt(d, "queue_ms", 0, L + " zero queue");
    checkInt(d, "job_ms", 1250, L + " zero queue");
    check(checkTiming(d).empty(), L + ": zero queue passes");

    // A call shorter than the clock's millisecond is measured as 0.
    Plan s = p;
    s.calls = {0};
    const mg::Json e = runJob(s);
    check(e["provider_source"].asString() == "measured", L + " sub-ms: still measured");
    checkInt(e, "provider_span_ms", 0, L + " sub-ms");
    checkInt(e, "provider_busy_ms", 0, L + " sub-ms");
    check(checkTiming(e).empty(), L + ": sub-ms call passes");
}

void ac02() {
    const std::string L = "ac02";
    // A provider was called but no timing was recorded: unknown, never 0 and never the job total.
    Plan p;
    p.queue = 100;
    p.write = 40;
    const mg::Json u = runJob(p, /*providerCalled*/ true);
    check(u["provider_source"].asString() == "unavailable", L + ": no provider marks gives unavailable");
    for (const char* f : {"provider_first_send_ms", "provider_last_answer_ms", "provider_span_ms", "provider_busy_ms",
                          "provider_calls"})
        checkNull(u, f, L + " unavailable");
    checkInt(u, "queue_ms", 100, L + " unavailable");
    checkInt(u, "write_ms", 40, L + " unavailable");
    check(checkTiming(u).empty(), L + ": the unavailable record passes, got " + checkTiming(u));

    // Per-call durations only (audit latency): busy filled, span and its marks unknown.
    std::int64_t t = 5000;
    JobTimer timer([&t] { return t; });
    timer.queued();
    t += 100;
    timer.started();
    timer.providerCall(400);
    timer.providerCall(300);
    t += 900;
    timer.writeStarted();
    t += 40;
    timer.written();
    const mg::Json au = timer.record("song-02", 2, false, true);
    check(au["provider_source"].asString() == "audit_duration", L + ": durations only give audit_duration");
    checkInt(au, "provider_busy_ms", 700, L + " audit");
    checkInt(au, "provider_calls", 2, L + " audit");
    checkNull(au, "provider_span_ms", L + " audit");
    checkNull(au, "provider_first_send_ms", L + " audit");
    checkNull(au, "provider_last_answer_ms", L + " audit");
    checkInt(au, "attempt", 2, L + " audit");
    checkInt(au, "other_ms", 900, L + " audit");
    check(checkTiming(au).empty(), L + ": the audit record passes, got " + checkTiming(au));

    // No provider call at all.
    const mg::Json n = runJob(p, /*providerCalled*/ false);
    check(n["provider_source"].asString() == "none_sent", L + ": no call gives none_sent");
    checkInt(n, "provider_calls", 0, L + " none_sent");
    for (const char* f : {"provider_first_send_ms", "provider_last_answer_ms", "provider_span_ms", "provider_busy_ms"})
        checkNull(n, f, L + " none_sent");
    check(checkTiming(n).empty(), L + ": the none_sent record passes");

    // A mock provider is labelled as such.
    Plan mp = p;
    mp.calls = {200};
    const mg::Json mo = runJob(mp, true, /*mock*/ true);
    check(mo["provider_mock"].asBool(false), L + ": the mock header gives provider_mock true");
    check(mo["provider_source"].asString() == "measured", L + ": the mock calls are measured");

    // A cancelled job has no write time.
    Plan cp;
    cp.queue = 100;
    cp.calls = {300};
    cp.cancel = true;
    const mg::Json ca = runJob(cp);
    check(ca["ended"].asString() == "cancelled", L + ": ended cancelled");
    checkNull(ca, "write_ms", L + " cancelled");
    checkNull(ca, "write_started_ms", L + " cancelled");
    checkInt(ca, "job_ms", 400, L + " cancelled");
    check(checkTiming(ca).empty(), L + ": the cancelled record passes, got " + checkTiming(ca));

    // Cancelled while a call was open: the record is made, the provider time is unknown and the open call is counted.
    std::int64_t now = 1000;
    JobTimer cut([&now] { return now; });
    const auto after = [&now](std::int64_t ms) { now += ms; };
    cut.queued();
    after(100);
    cut.started();
    after(10);
    cut.providerSend();
    after(300);
    cut.providerAnswer();
    after(20);
    cut.providerSend();
    after(70);
    cut.cancelled();
    const mg::Json oc = cut.record("song-03", 1, false, true);
    check(oc["provider_source"].asString() == "open_call", L + ": a send without an answer at the cancel gives open_call");
    checkInt(oc, "provider_calls", 2, L + " open call");
    checkInt(oc, "provider_first_send_ms", 1110, L + " open call");
    for (const char* f : {"provider_last_answer_ms", "provider_span_ms", "provider_busy_ms", "write_ms"}) checkNull(oc, f, L + " open call");
    checkInt(oc, "job_ms", 500, L + " open call");
    checkInt(oc, "other_ms", 400, L + " open call");
    check(oc.size() == 19, L + ": the open-call record has the 19 fields");
    check(checkTiming(oc).empty(), L + ": the open-call record passes, got " + checkTiming(oc));
    mg::Json guessed = oc;
    guessed["provider_busy_ms"] = std::int64_t{300};
    check(checkTiming(guessed) == "source_mismatch", L + ": open_call with a provider time, got " + checkTiming(guessed));
    mg::Json late = oc;
    late["provider_first_send_ms"] = std::int64_t{1600};
    check(checkTiming(late) == "provider_outside_job", L + ": open_call sent after the cancel, got " + checkTiming(late));

    // Provider fields that contradict the source are refused as source_mismatch.
    mg::Json x = u;
    x["provider_calls"] = std::int64_t{1};
    check(checkTiming(x) == "source_mismatch", L + ": unavailable with a call count, got " + checkTiming(x));
    mg::Json y = mo;
    y["provider_first_send_ms"] = nullptr;
    check(checkTiming(y) == "source_mismatch", L + ": measured without its send mark, got " + checkTiming(y));
    mg::Json w = au;
    w["provider_first_send_ms"] = std::int64_t{5100};
    w["provider_last_answer_ms"] = std::int64_t{5200};
    w["provider_span_ms"] = std::int64_t{100};
    w["other_ms"] = std::int64_t{800};
    check(checkTiming(w) == "source_mismatch", L + ": audit_duration with interval marks, got " + checkTiming(w));
    mg::Json v = n;
    v["provider_calls"] = std::int64_t{2};
    check(checkTiming(v) == "source_mismatch", L + ": none_sent with calls, got " + checkTiming(v));

    // Marks that cannot make a record are malformed.
    bool threw = false;
    try {
        (void)buildRecord("{\"attempt\":1,\"job\":\"j\",\"provider_called\":false,\"provider_mock\":false}\n"
                          "{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":1}\n"
                          "{\"mark\":\"provider_call\",\"duration_ms\":5}\n{\"mark\":\"cancelled\",\"t_ms\":9}\n");
    } catch (const JobTimingMalformed&) {
        threw = true;
    }
    check(threw, L + ": provider_called false with provider lines is malformed");
    threw = false;
    try {
        (void)buildRecord("{\"attempt\":1,\"job\":\"j\",\"provider_called\":true,\"provider_mock\":false}\n"
                          "{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":1}\n"
                          "{\"mark\":\"guess\",\"t_ms\":5}\n{\"mark\":\"cancelled\",\"t_ms\":9}\n");
    } catch (const JobTimingMalformed&) {
        threw = true;
    }
    check(threw, L + ": an unknown mark name is malformed");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string name = argv[1];
    try {
        if (name == "ac01") ac01();
        else if (name == "ac02") ac02();
        else return 2;
    } catch (const std::exception& e) {
        std::cout << "FAIL: " << name << " threw: " << e.what() << "\n";
        return 1;
    }
    if (failures == 0) std::cout << "job timing: OK\n";
    return failures == 0 ? 0 : 1;
}
