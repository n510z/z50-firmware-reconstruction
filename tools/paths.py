"""Paths for optional cross-repository tests. Standalone tests need neither directory."""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EMU = Path(os.environ.get("Z50_EMU_ROOT", ROOT.parent / "z50-qemu-emulator" / "workspace-2026-12-16"))
MSYS_BIN = Path(os.environ.get("Z50_MSYS_BIN", "C:/msys64/mingw64/bin"))
