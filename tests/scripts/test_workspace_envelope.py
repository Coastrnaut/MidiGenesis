"""MG-320: independent hash oracle for the canonical revision envelope.

Runs workspace_envelope_core_check with a dump directory, then recomputes every component name with Python's hashlib
(an implementation independent of the core SHA-256) over "mgblob1 <kind> <size>\\0" + bytes, and checks that the
envelope object names exactly the dumped components. Usage: test_workspace_envelope.py <path-to-check-exe> <work-dir> [--program NAME]
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main(argv):
    program = take_program(argv)
    exe, work = Path(argv[1]), Path(argv[2])
    shutil.rmtree(work, ignore_errors=True)
    r = subprocess.run([str(exe), *program, str(work)], capture_output=True, text=True, timeout=120)
    if r.returncode != 0 or "workspace_envelope_check: OK" not in r.stdout:
        print(r.stdout + r.stderr)
        print("workspace_envelope_oracle: FAIL (check executable failed)")
        return 1
    files = sorted(work.glob("*.bin"))
    errors, by_kind = [], {}
    for f in files:
        kind, _, rest = f.name.partition("-")
        name = rest[:-4]
        data = f.read_bytes()
        digest = hashlib.sha256(b"mgblob1 " + kind.encode() + b" " + str(len(data)).encode() + b"\0" + data).hexdigest()
        if digest != name:
            errors.append(f"{f.name}: oracle hash {digest}")
        by_kind.setdefault(kind, []).append((name, data))
    if len(by_kind.get("envelope", [])) != 1:
        errors.append("expected exactly one envelope component")
    else:
        env = json.loads(by_kind["envelope"][0][1])
        if env.get("schema") != "mg.revision.envelope/1":
            errors.append("envelope schema field")
        for field in ("score", "constraints", "locks"):
            if [n for n, _ in by_kind.get(field, [])] != [env.get(field)]:
                errors.append(f"envelope field {field} does not name the dumped component")
        if env.get("plan_state") == "none" and env.get("plan") is not None:
            errors.append("plan hash present with plan state none")
        # Canonical form: no insignificant whitespace, sorted keys.
        canon = json.dumps(env, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()
        if canon != by_kind["envelope"][0][1]:
            errors.append("envelope bytes are not in sorted-key, whitespace-free form")
    for e in errors:
        print("ERROR " + e)
    print(f"verified {len(files)} components with hashlib")
    print("workspace_envelope_oracle: OK" if not errors else "workspace_envelope_oracle: FAIL")
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
