"""research.r7_equiv_e65 (MG-949): the E65 step list plus `mg_evidence entry analyze --entry E65` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-studio case of the old test (research.r6_e65, two briefs: clean, a silent fallback, an announced
fallback, a preset below the default's pass rate, no genre block, a crashed realisation, no song create) plus a
refused realisation (observed, counts against the pass rate), a timed-out adherence call, a probe without a preset
list and the re-targeted brief files byte for byte. D: the bounded entry (BRIEFS main-01 and main-02, PRESET_LIMIT 1)
on a planted root whose songs are development stand-ins (the genre fixtures pop.mgl and rock.mgl under the brief
names) and whose sidecars are constructed from each stand-in's own header (key, tempo, metre, sections), through the runner with the slot's binaries
(offline, 0 USD; never registered), compared with `mg_evidence equiv compare`, the run files and the call log. R:
MG-909 refusals, a missing required key (a catalog entry without `id`), override refusals, the result check, the
describe census and the source check. Never the main set's registered songs, never the holdout.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e65 as OLD  # noqa: E402  (the old test's simulated studio)

TWO = {"BRIEFS": ["main-01", "main-02"]}  # the old test's size: two briefs (it sets mod.BRIEFS the same way)
GENRES = M8.REPO / "tests/fixtures/mgl/genres"
STAND_INS = {"main-01": "pop.mgl", "main-02": "rock.mgl"}


class Sim(OLD.Sim):
    """The old simulated studio plus a refused realisation, a timed-out adherence call and a probe without presets."""

    def __init__(self, tmp, refuse=None, adherence_timeout=None, no_presets=False, **kw):
        super().__init__(tmp, **kw)
        self.refuse, self.adherence_timeout, self.no_presets = refuse, adherence_timeout, no_presets

    def studio(self, config, program, args, request=None, timeout=300):
        code, env = super().studio(config, program, args, request, timeout)
        if args == ["--help"]:
            return code, env
        brief = json.loads(Path(args[args.index("--brief") + 1]).read_text(encoding="utf-8"))
        unit = f"{(brief.get('hints') or {}).get('genre') or 'pop'}|{brief['brief_id']}"
        if args[0] == "adherence":
            return (None, None) if unit == self.adherence_timeout else (code, env)
        if unit == self.refuse and env:
            return 2, dict(env, ok=False, error={"code": "studio.refused", "message": "planted"})
        if self.no_presets and env and "genre" in (env.get("result") or {}):
            env["result"]["genre"].pop("available")
        return code, env


def scenarios(_old):
    def mk(**kw):
        return lambda d, mod: Sim(d, **kw)
    return [("clean", mk(), TWO),
            ("silent-fallback", mk(silent="lofi|main-02"), TWO),
            ("announced-fallback", mk(announced="lofi|main-01"), TWO),
            ("below-default", mk(fail="progressive_trance|main-01"), TWO),
            ("no-genre-block", mk(no_block=True), TWO),
            ("crashed-realisation", mk(crash="lofi|main-01"), TWO),
            ("no-song-create", mk(create=False), TWO),
            ("refused-realisation", mk(refuse="lofi|main-02"), TWO),
            ("adherence-timeout", mk(adherence_timeout="progressive_trance|main-02"), TWO),
            ("probe-without-presets", mk(no_presets=True), TWO)]


def missing_id(run_dir, lines):
    """The catalog reply with a command entry without `id`: required (src/cli/studio/studio_catalog.cpp:95)."""
    line = next(x for x in lines if x["argv"][2:] == ["--help"])
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["commands"][0].pop("id")
    return line["path"], json.dumps(env).encode("utf-8"), "id"


def sidecar(brief, mgl):
    """A brief-targets sidecar constructed from the stand-in song's own header (key, tempo, metre, sections)."""
    head = {}
    sections = []
    for line in mgl.splitlines():
        w = line.split()
        if len(w) >= 2 and w[0] in ("KEY", "TEMPO", "METER"):
            head[w[0]] = w[1]
        elif len(w) >= 4 and w[0] == "SECTION" and w[3] == "BARS":
            sections.append({"name": w[1].title(), "bars": int(w[2])})
    tonic, mode = head["KEY"].split("_")
    val = lambda v: {"value": v, "stated_in_text": True}  # noqa: E731
    return {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": brief, "tempo_bpm": val(int(head["TEMPO"])),
            "metre": val(head["METER"]), "key": val(f"{tonic} {mode.lower()}"),
            "length_bars": val(sum(s["bars"] for s in sections)), "sections": val(sections), "hints": {}}


def d_files():
    """The D stand-ins: genre fixture songs and sidecars constructed from them under the two brief names."""
    files = {}
    for brief, song in STAND_INS.items():
        mgl = (GENRES / song).read_text(encoding="utf-8")
        files[f"tests/fixtures/r6/main/songs/{brief}.mgl"] = mgl
        files[f"{OLD.SIDECARS}/{brief}.targets.json"] = json.dumps(sidecar(brief, mgl), indent=1)
    return files


E65 = M8.Entry("E65", OLD, scenarios, files=["per-preset.json", "briefs/"],
               banned=("discover", "retarget", "realise", "rate"), frozen="PRESETS_EXPECTED",
               bounds=(OLD.BOUNDS, {"BRIEFS": ["main-01", "main-02"], "PRESET_LIMIT": 1}), d_files=d_files)

if __name__ == "__main__":
    sys.exit(M8.entry_main(E65, klass="D", missing_key=missing_id))
