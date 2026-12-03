"""MG-145: the experimental-protocol checker detects every seeded defect (written before the checker)."""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "protocol_check.py"


def sha(text: str) -> str:
    return hashlib.sha256(text.replace("\r\n", "\n").encode("utf-8")).hexdigest()


def prompts(set_name, start, n):
    return {"schema": "midigenesis.prompts", "set": set_name,
            "prompts": [{"id": f"P{i:03d}", "text": f"original prompt number {i} in a calm modal mood"} for i in range(start, start + n)]}


class ProtocolCheckTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_protocol_"))
        self.write("docs/metrics/metric-registry.json", json.dumps({"metrics": [{"id": "harmony.cadence_strength"}, {"id": "melody.stepwise_ratio"}]}))
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(prompts("tuning", 1, 30), indent=2))
        self.write("docs/lab/engineering/protocol/prompts/holdout.json", json.dumps(prompts("holdout", 31, 10), indent=2))
        self.write("docs/lab/engineering/protocol/tuning/notes.md", "tuning notes for P001 only\n")
        self.write("docs/lab/engineering/protocol/human-evidence.json", json.dumps({"schema": "midigenesis.human-evidence", "status": "pending", "studies": []}))
        self.prereg = {
            "schema": "midigenesis.preregistration", "version": 1, "predecessor": None, "rationale": "initial",
            "hypotheses": [{"id": "H1", "statement": "A1 improves cadence strength over A0", "outcomes": ["O1"]}],
            "outcomes": [{"id": "O1", "kind": "metric", "metric": "harmony.cadence_strength", "primary": True, "direction": "higher"},
                         {"id": "O2", "kind": "human", "scale": "R1", "primary": False}],
            "human_scales": [{"id": "R1", "question": "How coherent is the piece?", "levels": 7}],
            "arms": [{"id": "A0", "kind": "baseline", "description": "reference"},
                     {"id": "A1", "kind": "system", "description": "full"},
                     {"id": "A2", "kind": "ablation", "reference": "A1", "changes": ["no critique"], "description": "ablation"}],
            "blinding": {"anonymisation": "random codes", "ordering": "randomised per rater", "renderer": "fixed"},
            "sample_size": {"min_pairs_per_comparison": 30, "seeds": 3},
            "analysis": {"test": "wilcoxon signed-rank", "alpha": 0.05, "correction": "holm", "effect_size": "rank-biserial", "bootstrap_resamples": 10000},
            "prompts": {"tuning": "prompts/tuning.json", "holdout": "prompts/holdout.json", "min_total": 40, "min_holdout_fraction": 0.25},
            "holdout_sha256": sha((self.root / "docs/lab/engineering/protocol/prompts/holdout.json").read_text(encoding="utf-8")),
            "tuning_paths": ["docs/lab/engineering/protocol/tuning"],
        }
        self.write_prereg()
        self.write("docs/lab/engineering/protocol/index.json", json.dumps({"schema": "midigenesis.protocol-index", "version": 1,
                                                          "versions": [{"version": 1, "file": "preregistration-v1.json", "status": "draft"}]}))
        r = self.run_tool("freeze", "1", "--by", "test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")

    def write_prereg(self, n=1):
        self.write(f"docs/lab/engineering/protocol/preregistration-v{n}.json", json.dumps(self.prereg, indent=2))

    def run_tool(self, *args):
        return subprocess.run([sys.executable, "-I", str(TOOL), *args, "--root", str(self.root)], capture_output=True, text=True)

    def assertFails(self, *needles, args=("check",)):
        r = self.run_tool(*args)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        for n in needles:
            self.assertIn(n, r.stdout)

    def add_version2(self, **overrides):
        """A draft v2 lets defects be seeded without editing frozen v1."""
        v2 = dict(self.prereg, version=2, predecessor=1, rationale="amendment")
        v2.update(overrides)
        self.write("docs/lab/engineering/protocol/preregistration-v2.json", json.dumps(v2, indent=2))
        idx = json.loads((self.root / "docs/lab/engineering/protocol/index.json").read_text(encoding="utf-8"))
        idx["versions"].append({"version": 2, "file": "preregistration-v2.json", "status": "draft"})
        self.write("docs/lab/engineering/protocol/index.json", json.dumps(idx))

    # --- clean / freeze ---
    def test_clean_passes(self):
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("protocol clean", r.stdout)

    def test_freeze_refuses_frozen(self):
        self.assertFails("REFUSED", "already frozen", args=("freeze", "1"))

    # --- SC-001 seeded defects (7) ---
    def test_1_edited_frozen_version(self):
        self.prereg["rationale"] = "changed after freezing"
        self.write_prereg()
        self.assertFails("PROTOCOL v1", "frozen", "sha256")

    def test_2_holdout_hash_mismatch(self):
        h = prompts("holdout", 31, 10)
        h["prompts"][0]["text"] = "a different original prompt in a bright major mood"
        self.write("docs/lab/engineering/protocol/prompts/holdout.json", json.dumps(h, indent=2))
        self.assertFails("holdout", "sha256")

    def test_3a_holdout_id_leak(self):
        self.write("docs/lab/engineering/protocol/tuning/leak.md", "we tuned on P035 by mistake\n")
        self.assertFails("leak", "docs/lab/engineering/protocol/tuning/leak.md", "P035")

    def test_3b_holdout_text_leak(self):
        self.write("docs/lab/engineering/protocol/tuning/leak2.md", "Original   Prompt number 33 in a calm modal mood\n")
        self.assertFails("leak", "docs/lab/engineering/protocol/tuning/leak2.md")

    def test_4_unknown_outcome_metric(self):
        self.add_version2(outcomes=[{"id": "O1", "kind": "metric", "metric": "nope.metric", "primary": True}])
        self.assertFails("v2", "nope.metric")

    def test_5a_overlap_by_id(self):
        t = prompts("tuning", 1, 30)
        t["prompts"][0]["id"] = "P031"
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(t, indent=2))
        self.assertFails("P031", "both")

    def test_5b_overlap_by_text(self):
        t = prompts("tuning", 1, 30)
        t["prompts"][0]["text"] = "ORIGINAL prompt number 31  in a calm modal mood"
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(t, indent=2))
        self.assertFails("text", "both")

    def test_6_incomplete_manifest(self):
        m = {"schema": "midigenesis.repro-manifest", "source_revision": "a" * 40, "preregistration_version": 1,
             "arm": "A1", "prompt_id": "P001", "seed": 1, "engine_versions": {"core": "1"}, "outputs": []}
        self.write("m.json", json.dumps(m))
        self.assertFails("MANIFEST", "metric_registry_version", args=("manifest", str(self.root / "m.json")))

    def test_6b_manifest_unfrozen_or_unknown(self):
        m = {"schema": "midigenesis.repro-manifest", "source_revision": "xyz", "preregistration_version": 9,
             "arm": "A9", "prompt_id": "P999", "seed": "1", "engine_versions": {}, "metric_registry_version": 1,
             "outputs": [{"path": "a.mid"}]}
        self.write("m.json", json.dumps(m))
        self.assertFails("source_revision", "preregistration_version", "arm", "prompt_id", "seed", "sha256",
                         args=("manifest", str(self.root / "m.json")))

    def test_6c_valid_manifest(self):
        m = {"schema": "midigenesis.repro-manifest", "source_revision": "a" * 40, "preregistration_version": 1,
             "arm": "A1", "prompt_id": "P001", "seed": 1, "engine_versions": {"core": "1"}, "metric_registry_version": 1,
             "outputs": [{"path": "a.mid", "sha256": "b" * 64}]}
        self.write("m.json", json.dumps(m))
        r = self.run_tool("manifest", str(self.root / "m.json"))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_7a_machine_human_evidence(self):
        self.write("docs/lab/engineering/protocol/human-evidence.json", json.dumps({"schema": "midigenesis.human-evidence", "status": "collected",
                                                                     "studies": [{"id": "S1", "provenance": "model-generated", "raters": 20, "results": {}}]}))
        self.assertFails("human-evidence", "owner-run")

    def test_7b_pending_with_results(self):
        self.write("docs/lab/engineering/protocol/human-evidence.json", json.dumps({"schema": "midigenesis.human-evidence", "status": "pending",
                                                                     "studies": [{"id": "S1", "provenance": "owner-run", "raters": 20, "results": {}}]}))
        self.assertFails("human-evidence", "pending")

    # --- MG-285 human-study status record ---
    def study_status(self, **fields):
        st = {"schema": "midigenesis.human-study-status", "status": "owner-blocked", "participants": 0, "ratings": 0}
        st.update(fields)
        self.write("docs/lab/engineering/protocol/human-study/status.json", json.dumps(st))

    def test_study_status_blocked_passes(self):
        self.study_status()
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_study_status_blocked_with_data(self):
        self.study_status(participants=12, ratings=480)
        self.assertFails("human-study", "0 participants")

    def test_study_status_blocked_with_results(self):
        self.study_status(results={"A1 vs A0": {"p": 0.01}})
        self.assertFails("human-study", "no results")

    def test_study_status_collected_while_pending(self):
        self.study_status(status="collected", participants=10, ratings=100)
        self.assertFails("human-study", "pending")

    def test_study_status_bad_value(self):
        self.study_status(status="done")
        self.assertFails("human-study", "bad status")

    # --- additional defects ---
    def test_ablation_needs_reference_and_changes(self):
        self.add_version2(arms=[{"id": "A0", "kind": "baseline"}, {"id": "A2", "kind": "ablation", "changes": []}])
        self.assertFails("v2", "A2")

    def test_holdout_fraction_too_small(self):
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(prompts("tuning", 1, 40), indent=2))
        self.write("docs/lab/engineering/protocol/prompts/holdout.json", json.dumps(prompts("holdout", 41, 5), indent=2))
        self.assertFails("fraction")

    def test_too_few_prompts(self):
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(prompts("tuning", 1, 20), indent=2))
        self.assertFails("at least 40")

    def test_empty_prompt(self):
        t = prompts("tuning", 1, 30)
        t["prompts"][3]["text"] = "  "
        self.write("docs/lab/engineering/protocol/prompts/tuning.json", json.dumps(t, indent=2))
        self.assertFails("P004", "empty")

    def test_new_version_needs_predecessor_and_rationale(self):
        self.add_version2(predecessor=None, rationale="")
        self.assertFails("v2", "predecessor", "rationale")

    def test_missing_analysis_field(self):
        a = dict(self.prereg["analysis"])
        del a["correction"]
        self.add_version2(analysis=a)
        self.assertFails("v2", "correction")


if __name__ == "__main__":
    unittest.main()
