@echo off
rem Полное доказательство: сборка из исходников + Unicorn (selftest, дифф mem, дифф функций) + QEMU.
python tools\build_image.py || exit /b 1
python tools\verify_recon.py selftest   || exit /b 1
python tools\verify_recon.py diff       || exit /b 1
python tools\verify_recon.py diff-funcs || exit /b 1
python tools\qemu_recon_evidence.py     || exit /b 1
echo VERIFY: ALL PASS
