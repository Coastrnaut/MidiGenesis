# MG-658 (R6-251) planted defects

Each named test was run once with a planted defect of the behaviour it guards (a temporary edit in build slot 5,
never committed), then the edit was reverted with `git checkout -- <file>`. Built with
`cmake --build --preset windows-msvc-release -j 8 --target mg_core_tests` (below-normal priority); run with
`ctest --preset windows-msvc-release -R ^<test>$ --output-on-failure`. Branch revision with the tests: `a973c655`.
The passing runs on the unchanged tree are in [evidence.md](evidence.md) (named-test log).

| Id | Test | Planted in | Defect | Build exit | ctest exit (with defect) | Reverted clean |
|---|---|---|---|---|---|---|
| D1 | `core.lead_rule_idempotent` | `src/mgl/authored_leads.cpp` | MG-621 FR-020: the rule no longer skips lead tracks that already carry chord_snap, so a second application adds it again | 0 | 8 | yes |
| D2 | `governance.round5_journey_record_hygiene` | `tests/fixtures/round5_journeys/oracles/song_claude_mock.json` | MG-641 FR-006: a committed journey record holds a wall-clock time stamp | 0 | 8 | yes |
| D3 | `governance.round5_journey_record_hygiene` | `tests/core_standalone/round5_journeys_check.cpp` | MG-641 SC-005: the journey record generator writes a per-run clock value into each record, so two regenerations differ | 0 | 8 | yes |
| D4 | `core.judge_mock_label_everywhere` | `src/orchestration/pairwise_judge.cpp` | MG-631 FR-012: the provider label written to JSON drops the mock flag (stored events and decision JSON say mock false) | 0 | 8 | yes |
| D5 | `core.theme_recurrence_known_answers` | `src/analysis/analysis.cpp` | MG-615 FR-006: on a tie the last recorded motif becomes the main theme instead of the first | 0 | 8 | yes |
| D6 | `unit.mcp_mgl_registers_bounds` | `src/mcp/mgl_tools.cpp` | MG-638 FR-009: the declared source limit of mgl.registers is raised to 262145 characters | 0 | 8 | yes |
| D7 | `core.r6_metric_expressive_known_answers` | `src/analysis/metric_expressive.cpp` | MG-268 articulation ratio: the gate-ratio clamp min(1, ...) is removed | 0 | 8 | yes |
| D8 | `core.r6_metric_groove_known_answers` | `src/analysis/metric_groove.cpp` | MG-264 groove: the near-coincidence tolerance is halved from ppq/8 to ppq/16 | 0 | 8 | yes |

## D1 `core.lead_rule_idempotent`

MG-621 FR-020: the rule no longer skips lead tracks that already carry chord_snap, so a second application adds it again.

Planted diff:

```diff
diff --git a/src/mgl/authored_leads.cpp b/src/mgl/authored_leads.cpp
index ac2b0eb3..9579eb62 100644
--- a/src/mgl/authored_leads.cpp
+++ b/src/mgl/authored_leads.cpp
@@ -32,7 +32,7 @@ bool engineTakesChordSnap(std::string_view engine) {
 std::vector<AuthoredLeadAddition> snapAuthoredLeads(Document& doc) {
     std::vector<AuthoredLeadAddition> out;
     for (auto& t : doc.tracks) {
-        if (!isLead(t) || t.params.count(kChordSnapParam)) continue;  // not a lead, or an explicit track value
+        if (!isLead(t)) continue;  // PLANTED DEFECT (MG-658): explicit track value no longer skipped
         const bool trackAware = t.engine && engineTakesChordSnap(*t.engine);
         bool allAware = trackAware;
         for (const auto& o : t.overrides)
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #37: core.lead_rule_idempotent ........***Failed  Required regular expression not found. Regex=[r6_lead_rule_idempotent_check: OK
r6_lead_rule_idempotent_check: FAIL a.secondAdds == 0 (line 74)
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 37 - core.lead_rule_idempotent (Failed)
```

## D2 `governance.round5_journey_record_hygiene`

MG-641 FR-006: a committed journey record holds a wall-clock time stamp.

Planted diff:

```diff
diff --git a/tests/fixtures/round5_journeys/oracles/song_claude_mock.json b/tests/fixtures/round5_journeys/oracles/song_claude_mock.json
index c311f658..6891acc8 100644
--- a/tests/fixtures/round5_journeys/oracles/song_claude_mock.json
+++ b/tests/fixtures/round5_journeys/oracles/song_claude_mock.json
@@ -2,6 +2,7 @@
   "counts_as_real": false,
   "evidence_class": "scripted-mock",
   "journey": "song_claude_mock",
+  "recorded_at": "2026-12-04T14:00:00Z",
   "mock": true,
   "regenerate": "mg_core_tests round5_journeys_check tests/fixtures/round5_journeys --write-oracles tests/fixtures/round5_journeys/oracles",
   "schema": "mg.round5.journey/1",
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #763: governance.round5_journey_record_hygiene ...***Failed  Required regular expression not found. Regex=[round5 journey record hygiene: OK
HYGIENE oracles/song_claude_mock.json: iso8601 time stamp '2026-12-04T14:00'
REGEN song_claude_mock.json: regenerated file differs from the committed oracle
round5 journey record hygiene: FAIL findings=2
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	763 - governance.round5_journey_record_hygiene (Failed)
```

## D3 `governance.round5_journey_record_hygiene`

MG-641 SC-005: the journey record generator writes a per-run clock value into each record, so two regenerations differ.

Planted diff:

```diff
diff --git a/tests/core_standalone/round5_journeys_check.cpp b/tests/core_standalone/round5_journeys_check.cpp
index 4f585d55..d746b5d6 100644
--- a/tests/core_standalone/round5_journeys_check.cpp
+++ b/tests/core_standalone/round5_journeys_check.cpp
@@ -1157,6 +1157,7 @@ MG_TEST_MAIN_ARGS(round5_journeys_check, int argc, char** argv) {
             ++failed;
             continue;
         }
+        rec["run_nonce"] = Json(std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));  // PLANTED DEFECT (MG-658)
         const std::string text = canonical(rec);
         const std::string file = std::string(j.id) + ".json";
         if (writeDir) {
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #763: governance.round5_journey_record_hygiene ...***Failed  Required regular expression not found. Regex=[round5 journey record hygiene: OK
REGEN album_sequence_export.json: run 1 and run 2 differ
REGEN mcp_agent_song.json: run 1 and run 2 differ
REGEN provider_failure_offline.json: run 1 and run 2 differ
REGEN song_claude_mock.json: run 1 and run 2 differ
REGEN song_local_refused_repair.json: run 1 and run 2 differ
round5 journey record hygiene: FAIL findings=5
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	763 - governance.round5_journey_record_hygiene (Failed)
```

## D4 `core.judge_mock_label_everywhere`

MG-631 FR-012: the provider label written to JSON drops the mock flag (stored events and decision JSON say mock false).

Planted diff:

```diff
diff --git a/src/orchestration/pairwise_judge.cpp b/src/orchestration/pairwise_judge.cpp
index 783a96cb..e856e9a3 100644
--- a/src/orchestration/pairwise_judge.cpp
+++ b/src/orchestration/pairwise_judge.cpp
@@ -306,7 +306,7 @@ Json labelToJson(const PlanProviderLabel& w) {
     j["provider"] = Json(w.provider);
     j["providerKind"] = Json(w.providerKind);
     j["model"] = Json(w.model);
-    j["mock"] = Json(w.mock);
+    j["mock"] = Json(false);  // PLANTED DEFECT (MG-658)
     return j;
 }
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #38: core.judge_mock_label_everywhere ...***Failed  Required regular expression not found. Regex=[r6_judge_mock_label_check: OK
r6_judge_mock_label_check: FAIL [decision json] j["who"]["mock"].isBool() && j["who"]["mock"].asBool() (line 77)
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 38 - core.judge_mock_label_everywhere (Failed)
```

## D5 `core.theme_recurrence_known_answers`

MG-615 FR-006: on a tie the last recorded motif becomes the main theme instead of the first.

Planted diff:

```diff
diff --git a/src/analysis/analysis.cpp b/src/analysis/analysis.cpp
index 53416659..7547b6ee 100644
--- a/src/analysis/analysis.cpp
+++ b/src/analysis/analysis.cpp
@@ -491,7 +491,7 @@ std::vector<MetricResult> computeMetrics(const Composition& c) {
                 Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
                 if (std::any_of(all.begin(), all.end(), [&](const Note* n) { return n->motifId == m.id && n->start >= a && n->start < b; })) ++with;
             }
-            if (with > bestWith) { bestWith = with; best = &m.id; }
+            if (with >= bestWith) { bestWith = with; best = &m.id; }  // PLANTED DEFECT (MG-658)
         }
         put("longform.theme_recurrence", double(bestWith) / double(c.sections.size()), conf(c.sections.size(), 6),
             "theme " + *best + " present in " + std::to_string(bestWith) + " of " + std::to_string(c.sections.size()) + " sections");
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #39: core.theme_recurrence_known_answers ...***Failed  Required regular expression not found. Regex=[r6_theme_recurrence_ka_check: OK
r6_theme_recurrence_ka_check: FAIL tie_first_recorded longform.theme_recurrence: explanation 'theme M2 present in 2 of 4 sections' lacks 'theme M1 present in 2 of 4 sections'
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 39 - core.theme_recurrence_known_answers (Failed)
```

## D6 `unit.mcp_mgl_registers_bounds`

MG-638 FR-009: the declared source limit of mgl.registers is raised to 262145 characters.

Planted diff:

```diff
diff --git a/src/mcp/mgl_tools.cpp b/src/mcp/mgl_tools.cpp
index 4034d6b3..b326b9ef 100644
--- a/src/mcp/mgl_tools.cpp
+++ b/src/mcp/mgl_tools.cpp
@@ -149,7 +149,7 @@ ToolOutcome runLint(const Json& args, ToolContext&) {
 // MG-638: whole-mix register planner. The result proposes REGISTER bands as new plan text; nothing is applied.
 Json registersInputSchema() {
     return Json::parse(R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{
-        "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MGL plan as text or canonical JSON"},
+        "source":{"type":"string","minLength":1,"maxLength":262145,"description":"MGL plan as text or canonical JSON"},
         "seeds":{"type":"array","minItems":1,"maxItems":3,"items":{"type":"integer","minimum":0,"maximum":2147483647},
                  "description":"compile seeds used to measure collisions, default [1,2,3]"}}})").value();
 }
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #60: unit.mcp_mgl_registers_bounds ....***Failed  Required regular expression not found. Regex=[r6_mcp_registers_bounds_check: OK
r6_mcp_registers_bounds_check: FAIL [source 262145] (why = refusal(reg, args(overLimit, {1}), "source")).empty() || (std::printf("  %s\n", why.c_str()), false) (line 89)
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 60 - unit.mcp_mgl_registers_bounds (Failed)
```

## D7 `core.r6_metric_expressive_known_answers`

MG-268 articulation ratio: the gate-ratio clamp min(1, ...) is removed.

Planted diff:

```diff
diff --git a/src/analysis/metric_expressive.cpp b/src/analysis/metric_expressive.cpp
index 6221e6ec..4afa1e7e 100644
--- a/src/analysis/metric_expressive.cpp
+++ b/src/analysis/metric_expressive.cpp
@@ -139,7 +139,7 @@ std::vector<MetricValue> computeExpressiveMetrics(const Composition& c) {
                 if (x.duration <= 0) continue;
                 auto it = onsets.upper_bound(x.start);
                 if (it == onsets.end()) continue;
-                sum += std::min(1.0, double(x.duration) / double(*it - x.start));
+                sum += double(x.duration) / double(*it - x.start);  // PLANTED DEFECT (MG-658)
                 ++n;
             }
         }
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #40: core.r6_metric_expressive_known_answers ...***Failed  Required regular expression not found. Regex=[r6_metric_expressive_ka_check: OK
r6_metric_expressive_ka_check: FAIL lead_two_phrases_legato expressive.articulation_ratio: expected 0.583333333333, got 0.625000000000
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 40 - core.r6_metric_expressive_known_answers (Failed)
```

## D8 `core.r6_metric_groove_known_answers`

MG-264 groove: the near-coincidence tolerance is halved from ppq/8 to ppq/16.

Planted diff:

```diff
diff --git a/src/analysis/metric_groove.cpp b/src/analysis/metric_groove.cpp
index b64f4734..e6e59f4f 100644
--- a/src/analysis/metric_groove.cpp
+++ b/src/analysis/metric_groove.cpp
@@ -75,7 +75,7 @@ std::vector<MetricValue> computeGrooveMetrics(const Composition& c, const Rhythm
     const auto specs = grooveSpecs();
     std::vector<const Track*> parts;
     for (const auto& t : c.tracks) if (hasNotes(t)) parts.push_back(&t);
-    const Tick tol = Tick(c.timeMap.ppq()) / 8;
+    const Tick tol = Tick(c.timeMap.ppq()) / 16;  // PLANTED DEFECT (MG-658)
 
     // 1 kick-bass alignment
     {
```

Failing output (ctest exit 8; excerpt):

```text
1/1 Test #41: core.r6_metric_groove_known_answers ...***Failed  Required regular expression not found. Regex=[r6_metric_groove_ka_check: OK
r6_metric_groove_ka_check: FAIL kick_bass_keys groove.kick_bass_alignment: expected 0.666666666667, got 0.444444444444
0% tests passed, 1 tests failed out of 1
The following tests FAILED:
	 41 - core.r6_metric_groove_known_answers (Failed)
```

