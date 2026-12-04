"""MG-313: the trust-language checker refuses every seeded false claim and missing part (temp copies)."""
import io
import json
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import ux_trust_check as tc  # noqa: E402


class TrustLanguageTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg313_"))
        shutil.copytree(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux", self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux")
        self.msgs = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "messages.json"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def mutate(self, fn, render=True):
        d = json.loads(self.msgs.read_text(encoding="utf-8"))
        fn(d)
        self.msgs.write_text(json.dumps(d, indent=1, ensure_ascii=False), encoding="utf-8")
        if render:
            with redirect_stdout(io.StringIO()):
                tc.main(["render", "--root", str(self.tmp)])

    def msg(self, d, mid):
        return next(m for m in d["messages"] if m["id"] == mid)

    def run_check(self):
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = tc.main(["check", "--root", str(self.tmp)])
        return rc, buf.getvalue()

    def assertFails(self, needle):
        rc, out = self.run_check()
        self.assertEqual(rc, 1, out)
        self.assertIn(needle, out)

    def test_baseline_passes(self):
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("trust language:", out)

    def test_missing_part(self):
        self.mutate(lambda d: self.msg(d, "provider-timeout").update(notSaved=""))
        self.assertFails("ERROR parts provider-timeout")

    def test_no_actions(self):
        self.mutate(lambda d: self.msg(d, "provider-timeout").update(actions=[]))
        self.assertFails("ERROR actions provider-timeout")

    def test_too_many_actions(self):
        a = {"label": "Retry now", "effect": "x"}
        self.mutate(lambda d: self.msg(d, "provider-timeout").update(actions=[a, a, a, a]))
        self.assertFails("ERROR actions provider-timeout")

    def test_action_without_verb(self):
        self.mutate(lambda d: self.msg(d, "provider-timeout")["actions"].__setitem__(0, {"label": "OK", "effect": "x"}))
        self.assertFails("ERROR actions provider-timeout")

    def test_saved_claim_without_commit(self):
        self.mutate(lambda d: self.msg(d, "save-failed-disk-full").update(safe="All changes saved."))
        self.assertFails("ERROR saved-claim save-failed-disk-full")

    def test_not_saved_is_not_a_claim(self):
        self.mutate(lambda d: self.msg(d, "save-failed-disk-full").update(notSaved="Your last edit is not saved yet."))
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)

    def test_done_claim_on_uncertain(self):
        self.mutate(lambda d: self.msg(d, "uncertain-dispatch").update(happened="The bass task completed."))
        self.assertFails("ERROR done-claim uncertain-dispatch")

    def test_listen_claim(self):
        self.mutate(lambda d: self.msg(d, "candidate-failed-checks").update(happened="The role listened to the chorus."))
        self.assertFails("ERROR listen-claim candidate-failed-checks")

    def test_money_without_reported_usage(self):
        self.mutate(lambda d: self.msg(d, "uncertain-dispatch").update(safe="This request cost $0.12."))
        self.assertFails("ERROR cost-claim uncertain-dispatch")

    def test_money_without_estimate(self):
        def f(d):
            m = self.msg(d, "budget-reached")
            m["state"]["usage"] = "reported"
            m["happened"] = "This session used $1.20."
        self.mutate(f)
        self.assertFails("ERROR cost-claim budget-reached")

    def test_free_claim_remote(self):
        self.mutate(lambda d: self.msg(d, "provider-timeout").update(safe="Retrying is free."))
        self.assertFails("ERROR free-claim provider-timeout")

    def test_deletion_promise(self):
        self.mutate(lambda d: self.msg(d, "consent-declined").update(safe="The provider deleted your data."))
        self.assertFails("ERROR deletion-claim consent-declined")

    def test_local_privacy_promise(self):
        self.mutate(lambda d: self.msg(d, "local-endpoint-warning").update(safe="Your data never leaves this computer."))
        self.assertFails("ERROR local-claim local-endpoint-warning")

    def test_offline_contact_claim(self):
        self.mutate(lambda d: self.msg(d, "offline-mode").update(happened="The request was sent to Claude."))
        self.assertFails("ERROR offline-claim offline-mode")

    def test_blame(self):
        self.mutate(lambda d: self.msg(d, "invalid-response").update(happened="You made an error in the brief."))
        self.assertFails("ERROR blame invalid-response")

    def test_auto_resend(self):
        self.mutate(lambda d: self.msg(d, "provider-unreachable").update(safe="We will retry automatically in a minute."))
        self.assertFails("ERROR resend provider-unreachable")

    def test_no_auto_resend_is_fine(self):
        self.mutate(lambda d: self.msg(d, "provider-unreachable").update(safe="The studio will not retry automatically."))
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)

    def test_glossary_avoided_word(self):
        self.mutate(lambda d: self.msg(d, "stale-proposal").update(title="The suggestion is out of date"))
        self.assertFails("ERROR glossary stale-proposal")

    def test_missing_required_message(self):
        self.mutate(lambda d: d.__setitem__("messages", [m for m in d["messages"] if m["id"] != "export-failed"]))
        self.assertFails("ERROR coverage export-failed")

    def test_missing_label(self):
        self.mutate(lambda d: d.__setitem__("labels", [x for x in d["labels"] if x["label"] != "Cost unknown"]))
        self.assertFails("ERROR coverage Cost unknown")

    def test_secret_shapes(self):
        self.mutate(lambda d: self.msg(d, "auth-failed").update(happened="Key sk-ant-fake-key-abcdef was rejected for name@example.com."))
        self.assertFails("ERROR secret auth-failed")

    def test_user_path(self):
        self.mutate(lambda d: self.msg(d, "export-failed").update(happened="Could not write C:\\Users\\someone\\song.mid."))
        self.assertFails("ERROR secret export-failed")

    def test_stale_render(self):
        self.mutate(lambda d: self.msg(d, "export-failed").update(title="Export did not finish"), render=False)
        self.assertFails("ERROR stale trust-language.md")


if __name__ == "__main__":
    unittest.main(verbosity=1)
