"""Download tron.org PDFs: live site first, Wayback Machine as fallback.

usage: dl.py links.tsv outdir shard nshards
links.tsv lines: <wayback timestamp>\t<original url>
Writes outdir/<relative path flattened>.pdf and outdir/_manifest_<shard>.tsv
"""
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36"


def fetch(url, timeout=90):
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def name_for(url):
    path = re.sub(r"^https?://www\.tron\.org(:80)?/", "", url)
    path = urllib.parse.unquote(path)
    path = path.replace("ja/wp-content/uploads/sites/2/", "up_")
    path = path.replace("ja/wp-content/themes/dp-magjam/pdf/", "th_")
    path = path.replace("ja/wp-con-tent/themes/dp-magjam/pdf/", "th2_")
    return re.sub(r"[^A-Za-z0-9._-]+", "_", path)


def get_pdf(ts, url):
    live = re.sub(r"^http://www\.tron\.org(:80)?/", "https://www.tron.org/", url)
    tries = [("live", live, 1), ("wayback", f"https://web.archive.org/web/{ts}id_/{url}", 4)]
    last = ""
    for src, u, n in tries:
        for attempt in range(n):
            try:
                data = fetch(u)
                if data[:5] == b"%PDF-" or b"%PDF-" in data[:1024]:
                    return src, data, ""
                last = f"{src}: not a pdf ({len(data)} bytes)"
                break
            except urllib.error.HTTPError as e:
                last = f"{src}: HTTP {e.code}"
                if e.code in (429, 503, 504) and src == "wayback":
                    time.sleep(20 * (attempt + 1))
                    continue
                break
            except Exception as e:  # timeouts, resets
                last = f"{src}: {type(e).__name__} {e}"
                time.sleep(5 * (attempt + 1))
        if src == "wayback":
            time.sleep(2)
    return None, None, last


def main():
    links, outdir, shard, nsh = sys.argv[1], Path(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
    outdir.mkdir(parents=True, exist_ok=True)
    rows = [l.rstrip("\n").split("\t") for l in open(links, encoding="utf-8") if l.strip()]
    rows = [r for i, r in enumerate(rows) if i % nsh == shard]
    ok = fail = skip = 0
    with open(outdir / f"_manifest_{shard}.tsv", "a", encoding="utf-8") as man:
        for ts, url in rows:
            dst = outdir / name_for(url)
            if dst.exists() and dst.stat().st_size > 1024:
                skip += 1
                continue
            src, data, err = get_pdf(ts, url)
            if data is None:
                fail += 1
                man.write(f"FAIL\t{dst.name}\t0\t{err}\t{url}\n")
                print("FAIL", dst.name, err, flush=True)
            else:
                dst.write_bytes(data)
                ok += 1
                man.write(f"OK\t{dst.name}\t{len(data)}\t{src}\t{url}\n")
                print("OK", src, dst.name, len(data), flush=True)
            man.flush()
    print(f"SHARD {shard}/{nsh}: ok={ok} fail={fail} skipped={skip} total={len(rows)}")


if __name__ == "__main__":
    main()
