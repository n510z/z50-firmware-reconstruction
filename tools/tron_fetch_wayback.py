"""Fetch tron.org specs that are still missing from the Wayback Machine.

usage: tron_fetch_wayback.py <tron_forum dir> [--en-only] [--gap SECONDS]

tron.org answers HTTP 429 to every request, and the fixed `2026id_` snapshot
used by tron_fetch_retry.py often does not exist. This script asks the CDX API
which snapshots really exist (any year, any scheme, with and without the `/ja`
and `en_US/` path parts) and downloads the raw bytes (`<ts>id_/`) of the newest
one that is a PDF. Missing files = FAIL rows of the manifests and of the extra
download log whose target is absent, < 1 KiB or not a PDF.
Results are appended to _wayback_log.tsv.  [2026-11-10]
"""
import json
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36"
root = Path(sys.argv[1])
gap = int(sys.argv[sys.argv.index("--gap") + 1]) if "--gap" in sys.argv else 8
en_only = "--en-only" in sys.argv


def read_tsv(path):
    raw = path.read_bytes()
    enc = "utf-16" if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig"
    return [l.split("\t") for l in raw.decode(enc, errors="replace").splitlines()]


jobs = {}
for man in sorted((root / "pdf").glob("_manifest_*.tsv")):
    for p in read_tsv(man):
        if p[0] == "FAIL":
            jobs[root / "pdf" / p[1]] = p[4]
if (root / "pdf_extra" / "_download_log.tsv").exists():
    for p in read_tsv(root / "pdf_extra" / "_download_log.tsv"):
        if p[0] in ("FAIL", "OK") and len(p) > 4:
            jobs.setdefault(root / "pdf_extra" / p[1], p[4])


def have(dst):
    if not dst.exists() or dst.stat().st_size < 1024:
        return False
    with open(dst, "rb") as f:
        return b"%PDF-" in f.read(1024)


todo = [(d, u) for d, u in jobs.items() if not have(d)]
if en_only:
    todo = [j for j in todo if j[0].name.endswith("_en.pdf")]
todo.sort(key=lambda j: not j[0].name.endswith("_en.pdf"))


def get(url, timeout=120):
    for attempt in range(4):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code in (429, 502, 503, 504):
                time.sleep(60 * (attempt + 1))
                continue
            raise
        except (urllib.error.URLError, TimeoutError, ConnectionError):
            time.sleep(30 * (attempt + 1))
    raise RuntimeError("retries exhausted")


def variants(url):
    """host+path variants without scheme: the /ja prefix and en_US/ dir both vary."""
    path = urllib.parse.urlsplit(url).path
    bases = [path]
    if "/ja/wp-content/" in path:
        bases.append(path.replace("/ja/wp-content/", "/wp-content/"))
    else:
        bases.append(path.replace("/wp-content/", "/ja/wp-content/", 1))
    out = []
    for p in bases:
        out.append(p)
        if "/specifications/en_US/" in p:
            out.append(p.replace("/specifications/en_US/", "/specifications/"))
        elif "/specifications/" in p and p.endswith("_en.pdf"):
            out.append(p.replace("/specifications/", "/specifications/en_US/"))
    seen = []
    for p in out:
        if p not in seen:
            seen.append(p)
    return ["www.tron.org" + p for p in seen]


def snapshots(hostpath):
    q = urllib.parse.urlencode({"url": hostpath, "output": "json",
                                "fl": "timestamp,original,statuscode,mimetype",
                                "filter": "statuscode:200"})
    data = get("https://web.archive.org/cdx/search/cdx?" + q, timeout=90)
    rows = json.loads(data or b"[]")
    return rows[1:] if rows else []


def note(row):
    with open(root / "_wayback_log.tsv", "a", encoding="utf-8") as out:
        out.write(row)


def say(msg):
    try:
        print(msg, flush=True)
    except OSError:
        pass


ok = fail = 0
say(f"{len(todo)} files to fetch")
for dst, url in todo:
    got = None
    err = "no snapshot"
    src = ""
    for hp in variants(url):
        try:
            snaps = snapshots(hp)
        except Exception as e:
            err = f"cdx {type(e).__name__}"
            time.sleep(gap)
            continue
        time.sleep(gap)
        for ts, orig, _code, _mime in sorted(snaps, reverse=True)[:4]:
            src = f"https://web.archive.org/web/{ts}id_/{orig}"
            try:
                data = get(src)
            except Exception as e:
                err = f"{type(e).__name__} {getattr(e, 'code', '')}".strip()
                time.sleep(gap)
                continue
            if b"%PDF-" in data[:1024] and len(data) > 1024:
                got = data
                break
            err = f"not pdf {len(data)}"
            time.sleep(gap)
        if got:
            break
    if got:
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(got)
        ok += 1
        note(f"OK\t{dst.name}\t{len(got)}\t{src}\n")
    else:
        fail += 1
        note(f"FAIL\t{dst.name}\t{err}\t{url}\n")
    say(("OK " if got else "FAIL ") + f"{dst.name} {len(got) if got else err}")
    time.sleep(gap)
say(f"DONE ok={ok} fail={fail} of {len(todo)}")
