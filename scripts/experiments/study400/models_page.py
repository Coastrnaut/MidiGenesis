"""400 USD study, design v7.1 L6 and section 23a (b183-G6): EL's model-id read at H1. Reader: EL (never RT or PM).

Run once at H1, by hand. It downloads the provider's published models overview page once, saves the exact bytes,
and appends one log line with the final URL after redirects, the sha256 of the saved bytes and the EST read time
(research ruling 137 item 5). Those values go beside the lock-block field "model id". The docs.claude.com
models-overview address below is the one research confirmed. It also lists every "claude-opus-..." id found in the page, so the reader can name the
newest Opus id; the choice of id stays the reader's, checked by RT and PM against the saved page.

It sends one HTTPS GET to the given address and nothing else: no key, no cookie, no provider API call.
Nothing in the product or the study runs it. The saved page's sha256 comes from `mg_evidence sha256 <file>`;
MG_EVIDENCE names that program or its folder.

Usage: MG_EVIDENCE=<mg_evidence> python -I models_page.py --out-dir DIR [--url URL]
Exit: 0 saved and logged; 1 the request failed (nothing logged as a read); 2 usage error.
"""
import argparse
import datetime
import os
import re
import subprocess
import sys
import urllib.request

DEFAULT_URL = "https://docs.claude.com/en/docs/about-claude/models/overview"
EST = datetime.timezone(datetime.timedelta(hours=-5), "EST")


def evidence_tool():
    """The mg_evidence program (MG_EVIDENCE: the program or its folder); exit 2 when it is not found."""
    tool = os.environ.get("MG_EVIDENCE", "")
    if os.path.isdir(tool):
        tool = os.path.join(tool, "mg_evidence.exe" if os.name == "nt" else "mg_evidence")
    if not os.path.isfile(tool):
        print("set MG_EVIDENCE to the mg_evidence program or its folder")
        sys.exit(2)
    return tool


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--url", default=DEFAULT_URL)
    a = ap.parse_args()
    if not a.url.startswith("https://"):
        sys.exit("--url must be https")
    tool = evidence_tool()  # before anything is sent

    request = urllib.request.Request(a.url, headers={"User-Agent": "study400-model-id-read"})
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            body = response.read()
            status, final_url = response.status, response.geturl()
    except Exception as error:
        print("read failed: %s" % error)
        return 1
    read_time = datetime.datetime.now(EST)

    stamp = read_time.strftime("%Y%m%dT%H%M%S")
    os.makedirs(a.out_dir, exist_ok=True)
    page = os.path.join(a.out_dir, "models-overview-%s-EST.html" % stamp)
    with open(page, "wb") as f:
        f.write(body)
    sha = subprocess.run([tool, "sha256", page], capture_output=True, check=True).stdout.decode("utf-8").strip()
    ids = sorted(set(re.findall(rb"claude-opus-[0-9a-z.-]*[0-9a-z]", body)))
    line = ("reader EL | read %s EST | url %s | final url after redirects %s | http %d | bytes %d | sha256 %s | file %s | opus ids in page: %s"
            % (read_time.strftime("%Y-%m-%d %H:%M:%S"), a.url, final_url, status, len(body), sha,
               os.path.basename(page), ", ".join(i.decode() for i in ids) or "none"))
    with open(os.path.join(a.out_dir, "model-id-read.log"), "a", encoding="utf-8", newline="\n") as f:
        f.write(line + "\n")
    print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
