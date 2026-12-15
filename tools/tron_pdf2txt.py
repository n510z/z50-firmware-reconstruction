"""Extract text of every PDF under <root>/pdf and <root>/pdf_extra into <root>/txt, plus an index.

usage: pdf2txt.py <tron_forum dir>
"""
import sys
from pathlib import Path

from pypdf import PdfReader

root = Path(sys.argv[1])
out = root / "txt"
out.mkdir(exist_ok=True)
rows = []
for pdf in sorted(list((root / "pdf").glob("*.pdf")) + list((root / "pdf_extra").rglob("*.pdf"))):
    dst = out / (pdf.stem + ".txt")
    try:
        if not dst.exists() or dst.stat().st_mtime < pdf.stat().st_mtime:
            r = PdfReader(str(pdf))
            parts = []
            for i, p in enumerate(r.pages):
                try:
                    parts.append(f"\n=== page {i + 1} ===\n" + (p.extract_text() or ""))
                except Exception as e:  # broken page streams
                    parts.append(f"\n=== page {i + 1} === [extract error {type(e).__name__}]\n")
            dst.write_text("".join(parts), encoding="utf-8")
        txt = dst.read_text(encoding="utf-8")
        pages = txt.count("=== page ")
        first = " ".join(l.strip() for l in txt.splitlines() if l.strip() and not l.startswith("=== page"))[:110]
        rows.append(f"| {pdf.relative_to(root).as_posix()} | {pages} | {len(txt)} | {first.replace('|', '/')} |")
    except Exception as e:
        rows.append(f"| {pdf.relative_to(root).as_posix()} | ? | 0 | ERROR {type(e).__name__}: {e} |")
    print(rows[-1][:160], flush=True)

(root / "TXT-INDEX.md").write_text(
    "# Текстовые выжимки PDF TRON Forum\n\nАвтоген `pdf2txt.py`. Колонки: файл · страниц · символов · начало текста.\n\n"
    "| PDF | стр. | симв. | начало |\n|---|---|---|---|\n" + "\n".join(rows) + "\n",
    encoding="utf-8")
print("total", len(rows))
