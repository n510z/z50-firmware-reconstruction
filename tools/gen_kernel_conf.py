#!/usr/bin/env python3
"""gen_kernel_conf.py — конвертация SYSCONF/DEVCONF в C (замена perl-генератора
T-Kernel; формат вывода ИДЕНТИЧЕН config/src/Makefile.common::CONV_CONF):

    EXPORT UB <basename> [] = { "<строка>\n", ... };

Запуск: python tools/gen_kernel_conf.py <in.conf> <out.c>
"""
import sys
from pathlib import Path


def convert(src: Path, dst: Path) -> None:
    lines = []
    for raw in src.read_text(encoding="utf-8", errors="replace").splitlines():
        s = raw.split("#", 1)[0]        # срез комментариев
        s = " ".join(s.split())         # схлопывание пробелов
        if s:
            lines.append(s)
    out = ["#include <basic.h>", f"EXPORT UB {src.name} [] = {{"]
    out += [f'\t"{l}\\n"' for l in lines]
    out += ["};", ""]
    dst.write_text("\n".join(out), encoding="utf-8")
    print(f"{src.name} -> {dst.name}: {len(lines)} строк конфигурации")


def main() -> int:
    convert(Path(sys.argv[1]), Path(sys.argv[2]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
