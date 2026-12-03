#!/usr/bin/env python3
"""Static and dry-run checks of the owner validation scripts in scripts/owner/ (CTest governance.owner_scripts).

1. Every .ps1 parses without errors (Windows PowerShell language parser).
2. Policy rules: no Invoke-Expression, no user-profile paths; gpu-console-check refuses a
   Remote Desktop session before any benchmark and forces the installed GPU driver; hyperv-clean-vm downloads only
   behind -AcceptDownload, requires -AcceptEvaluationLicense, removes the VM network adapter, cuts power with
   Stop-VM -TurnOff and routes every VM/disk/download action through its Step wrapper.
3. Behaviour without side effects: each script's -DryRun prints its plan and writes nothing; hyperv-clean-vm without
   its required switches stops at the precondition list (exit 2) and creates nothing.
Usage: python -I scripts/owner_scripts_check.py [--self-test]
Exit 0 prints "owner_scripts_check: OK"; 1 lists the problems.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OWNER = ROOT / "scripts" / "owner"
SCRIPTS = ("owner-common.ps1", "gpu-console-check.ps1", "hyperv-clean-vm.ps1", "midi-device-check.ps1")
DOC = ROOT / "docs" / "lab" / "engineering" / "reports" / "owner-validation.md"
# Actions in hyperv-clean-vm.ps1 that change the host or the VM; each must sit inside a Step { ... } block.
GUARDED = ("New-VHD", "Mount-VHD", "New-VM", "Remove-VM", "Start-VM", "Stop-VM", "Start-BitsTransfer",
           "Expand-WindowsImage", "Initialize-Disk", "Copy-Item -ToSession", "Set-VMFirmware", "Remove-VMNetworkAdapter")
COMMON_RULES = (
    (re.compile(r"(?i)\bInvoke-Expression\b|(^|[\s;|])iex\s"), "uses Invoke-Expression"),
    (re.compile(r"(?i)[a-z]:\\users\\[a-z0-9_.-]+"), "contains a user-profile path"),
)


def strip_comments(text):
    text = re.sub(r"<#.*?#>", "", text, flags=re.S)
    return "\n".join("" if line.lstrip().startswith("#") else line for line in text.splitlines())


def policy_problems(name, text):
    out = [f"{name}: {msg}" for rx, msg in COMMON_RULES if rx.search(text)]
    code = strip_comments(text)
    if name == "gpu-console-check.ps1":
        refuse, bench = code.find("REFUSED"), code.find("Invoke-OwnerRenderBenchmarks")
        if "Test-OwnerRemoteSession" not in code or refuse < 0 or bench < 0 or refuse > bench:
            out.append(f"{name}: must refuse a Remote Desktop session before running any benchmark")
        if "'QT_OPENGL' = 'desktop'" not in code:
            out.append(f"{name}: must set QT_OPENGL=desktop (no silent software OpenGL)")
    if name == "hyperv-clean-vm.ps1":
        if "[switch]$AcceptDownload" not in code or "elseif ($AcceptDownload)" not in code:
            out.append(f"{name}: download must depend on -AcceptDownload")
        if "-AcceptEvaluationLicense given" not in code:
            out.append(f"{name}: -AcceptEvaluationLicense must be a precondition")
        if "Remove-VMNetworkAdapter" not in code or "Stop-VM -Name $VmName -TurnOff" not in code:
            out.append(f"{name}: must remove the network adapter and cut power with Stop-VM -TurnOff")
        if "[switch]$DryRun" not in code:
            out.append(f"{name}: must offer -DryRun")
        out.extend(f"{name}: '{a}' outside a Step block (line {n})" for a, n in unguarded_actions(code))
    if name == "midi-device-check.ps1" and "ValidateSet('physical', 'virtual')" not in code:
        out.append(f"{name}: runs must be labelled physical or virtual")
    return out


def unguarded_actions(code):
    """(action, line) for guarded actions not inside the braces of a `Step "..." {` block or a helper function that
    is only called from Step blocks (Wait-Guest, Resolve-OfficialUrl)."""
    spans, i = [], 0
    for m in re.finditer(r'(?m)^\s*(\$\w+\s*=\s*)?Step\s+"[^\n]*\{\s*$|^function (Wait-Guest|Resolve-OfficialUrl)\b[^\n]*\{\s*$', code):
        depth, j = 0, m.end() - 1
        while j < len(code):
            depth += {"{": 1, "}": -1}.get(code[j], 0)
            if depth == 0:
                break
            j += 1
        spans.append((m.start(), j))
    bad = []
    for action in GUARDED:
        for m in re.finditer(re.escape(action) + r"\b", code):
            if not any(a <= m.start() <= b for a, b in spans):
                bad.append((action, code.count("\n", 0, m.start()) + 1))
    return bad


def powershell():
    return shutil.which("powershell") or shutil.which("pwsh")


def ps_env(ps, **extra):
    """Environment for a PowerShell child. Windows PowerShell 5.1 started from PowerShell 7 (a pwsh terminal, the CI
    runner's pwsh steps) inherits PowerShell 7 module folders in PSModulePath, so its autoloading picks the Core-only
    Microsoft.PowerShell.Utility/Security modules and cmdlets such as Get-FileHash or ConvertTo-SecureString are not
    found. Without PSModulePath, Windows PowerShell rebuilds its own default module path, as when an owner starts it."""
    env = dict(os.environ, **extra)
    if Path(ps).stem.lower() == "powershell":
        for key in [k for k in env if k.upper() == "PSMODULEPATH"]:
            del env[key]
    return env


def parse_problems(ps):
    files = ";".join(str(OWNER / s) for s in SCRIPTS)
    cmd = ("$bad=0; foreach($f in $env:MG_OWNER_FILES -split ';'){ $t=$null; $e=$null; "
           "[void][System.Management.Automation.Language.Parser]::ParseFile($f,[ref]$t,[ref]$e); "
           "foreach($x in $e){ $bad++; Write-Output (\"PARSE \" + (Split-Path $f -Leaf) + ':' + $x.Extent.StartLineNumber + ' ' + $x.Message) } }; exit $bad")
    r = subprocess.run([ps, "-NoProfile", "-NonInteractive", "-Command", cmd], capture_output=True, text=True,
                       env=ps_env(ps, MG_OWNER_FILES=files), timeout=120)
    found = [line for line in r.stdout.splitlines() if line.startswith("PARSE")]
    if r.returncode != 0 and not found:
        found.append(f"parser exit {r.returncode}: {r.stderr.strip()}")
    return found


def run_ps(ps, script, args, timeout=180):
    r = subprocess.run([ps, "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", str(OWNER / script)] + args,
                       capture_output=True, text=True, timeout=timeout, stdin=subprocess.DEVNULL, env=ps_env(ps))
    return r.returncode, r.stdout + r.stderr


def behaviour_problems(ps):
    out = []
    with tempfile.TemporaryDirectory(prefix="mg-owner-check-") as tmp:
        tmp = Path(tmp)
        evidence, vmroot, build = tmp / "evidence", tmp / "vmroot-must-not-exist", tmp / "build"
        evidence.mkdir()
        build.mkdir()
        zip_path = tmp / "MidiGenesis-0.0.0-win64.zip"
        zip_path.write_bytes(b"PK\x05\x06" + b"\x00" * 18)  # empty ZIP: only hashed in a dry run
        common = ["-EvidenceRoot", str(evidence), "-BuildDir", str(build)]
        cases = (
            ("gpu-console-check.ps1", ["-DryRun"] + common, 0, "gpu-console-check: DRY RUN OK"),
            ("midi-device-check.ps1", ["-DryRun", "-Kind", "virtual", "-RoundTrip"] + common, 0, "midi-device-check: DRY RUN OK"),
            ("hyperv-clean-vm.ps1", ["-DryRun", "-AcceptDownload", "-AcceptEvaluationLicense", "-ZipPath", str(zip_path),
                                     "-VmRoot", str(vmroot), "-PowerCycles", "2"] + common, 0, "hyperv-clean-vm: DRY RUN OK"),
            ("hyperv-clean-vm.ps1", ["-ZipPath", str(zip_path), "-VmRoot", str(vmroot)] + common, 2, "Stopping: fix the MISSING items"),
        )
        for script, args, want_rc, want_text in cases:
            rc, text = run_ps(ps, script, args)
            if rc != want_rc or want_text not in text:
                out.append(f"{script} {' '.join(a for a in args if a.startswith('-'))}: exit {rc}, expected {want_rc} and '{want_text}'\n{text[-1500:]}")
        if "DRY RUN: MG-351 cycle 2" not in run_ps(ps, "hyperv-clean-vm.ps1", cases[2][1])[1]:
            out.append("hyperv-clean-vm.ps1 -DryRun: the plan does not list every power-cut cycle")
        if vmroot.exists():
            out.append("hyperv-clean-vm.ps1 created its VM folder in a dry run or a refused run")
        if any(evidence.rglob("*")):
            out.append("a dry run or a refused run wrote evidence")
    return out


def self_test():
    bad = 'Step "x" {\n  New-VM -Name a\n}\nRemove-VM -Name a\nInvoke-Expression $x\n# C:\\Users\\someone\\x\n'
    probs = policy_problems("hyperv-clean-vm.ps1", bad)
    need = ("Invoke-Expression", "user-profile path", "'Remove-VM' outside a Step block", "-AcceptDownload", "-DryRun")
    missing = [n for n in need if not any(n in p for p in probs)]
    if missing or any("'New-VM' outside" in p for p in probs):
        print("owner_scripts_check self-test FAILED:", missing, probs)
        return 1
    if not policy_problems("gpu-console-check.ps1", "Invoke-OwnerRenderBenchmarks\nREFUSED\n"):
        print("owner_scripts_check self-test FAILED: late refusal not detected")
        return 1
    print("owner_scripts_check: self-test OK")
    return 0


def main():
    if "--self-test" in sys.argv[1:]:
        return self_test()
    problems = []
    for s in SCRIPTS:
        p = OWNER / s
        if not p.is_file():
            problems.append(f"missing scripts/owner/{s}")
            continue
        problems += policy_problems(s, p.read_text(encoding="utf-8-sig"))
    if not DOC.is_file():
        problems.append("missing docs/lab/engineering/reports/owner-validation.md")
    else:
        doc = DOC.read_text(encoding="utf-8")
        problems += [f"owner-validation.md does not describe {s}" for s in SCRIPTS[1:] if s not in doc]
    ps = powershell()
    if not ps:
        problems.append("Windows PowerShell not found")
    elif not problems:
        problems += parse_problems(ps)
        if not problems:
            problems += behaviour_problems(ps)
    for p in problems:
        print("ERROR", p)
    if problems:
        return 1
    print(f"owner_scripts_check: OK ({len(SCRIPTS)} scripts parsed, policy rules and dry runs passed)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
