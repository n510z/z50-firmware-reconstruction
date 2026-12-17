"""Build and run the reconstruction self-test in a scratch directory."""
from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix="eg-recon-") as temp:
    work = Path(temp)
    for name in ("tools", "image", "include", "src"):
        shutil.copytree(root / name, work / name)
    for args in (["tools/build_image.py"], ["tools/verify_recon.py", "selftest"]):
        subprocess.run([sys.executable, "-B", *args], cwd=work, check=True)
    report = json.loads((work / "build/recon-verify-selftest.json").read_text(encoding="utf8"))
    if report["verdict"] != "PASS":
        raise SystemExit("Unexpected self-test verdict")
    print("EG-RECON-PASS (Unicorn)")
