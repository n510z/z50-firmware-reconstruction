"""Slow sequential retry of failed tron.org downloads (respects HTTP 429).

usage: tron_fetch_retry.py <tron_forum dir> [--gap SECONDS]
Reads pdf/_manifest_*.tsv FAIL rows and pdf_extra/_download_log.tsv FAIL rows,
retries live first then Wayback, sleeping between requests. English specs
(`*_en.pdf`, pdf_extra/) go first.

[2026-11-10] The log file is opened per row (append + close): a handle kept
open for hours on the VMware share went stale (`OSError: [Errno 9] Bad file
descriptor` on flush), which killed the first run after 5 rows. 429 backoff
is now 5/10/15 min, the gap between files defaults to 120 s.
"""
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36"
root = Path(sys.argv[1])
gap = int(sys.argv[sys.argv.index("--gap") + 1]) if "--gap" in sys.argv else 120
jobs = []
for man in sorted((root / "pdf").glob("_manifest_*.tsv")):
    for line in man.read_text(encoding="utf-8").splitlines():
        p = line.split("\t")
        if p[0] == "FAIL":
            jobs.append((root / "pdf" / p[1], p[4]))
log = root / "pdf_extra" / "_download_log.tsv"
if log.exists():
    raw = log.read_bytes()
    enc = "utf-16" if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig"
    for line in raw.decode(enc, errors="replace").splitlines():
        p = line.split("\t")
        if p[0] == "FAIL":
            jobs.append((root / "pdf_extra" / p[1], p[4]))
jobs.sort(key=lambda j: not j[0].name.endswith("_en.pdf"))


def fetch(url):
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=120) as r:
        return r.read()


def note(row):
    with open(root / "_retry_log.tsv", "a", encoding="utf-8") as out:
        out.write(row)


def say(msg):
    try:
        print(msg, flush=True)
    except OSError:
        pass                        # stdout of a detached run may be gone


ok = fail = 0
for dst, url in jobs:
    if dst.exists() and dst.stat().st_size > 1024:
        continue
    live = url.replace("http://www.tron.org:80/", "https://www.tron.org/")
    cands = [live, f"https://web.archive.org/web/2026id_/{url}"]
    got = None
    err = ""
    for u in cands:
        for attempt in range(3):
            try:
                data = fetch(u)
                if b"%PDF-" in data[:1024]:
                    got = data
                    break
                err = f"not pdf {len(data)}"
                break
            except urllib.error.HTTPError as e:
                err = f"HTTP {e.code}"
                if e.code == 429:
                    time.sleep(300 * (attempt + 1))
                    continue
                break
            except Exception as e:
                err = f"{type(e).__name__}"
                time.sleep(30)
        if got:
            break
        time.sleep(30)
    if got:
        dst.write_bytes(got)
        ok += 1
        note(f"OK\t{dst.name}\t{len(got)}\t{url}\n")
    else:
        fail += 1
        note(f"FAIL\t{dst.name}\t{err}\t{url}\n")
    say(("OK " if got else "FAIL ") + dst.name)
    time.sleep(gap)
say(f"DONE ok={ok} fail={fail} of {len(jobs)}")
