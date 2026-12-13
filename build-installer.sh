#!/usr/bin/env bash
# Собирает установщик OrcaAudit-Setup-<версия>.exe (NSIS).
# Если самостоятельный exe ещё не собран — сначала вызывает build-static.sh.
set -euo pipefail
cd "$(dirname "$0")"

NSIS="C:/msys64/ucrt64/bin/makensis.exe"
# Отключаем преобразование «/D...» в пути MSYS — это параметры makensis.
export MSYS2_ARG_CONV_EXCL="*"
if [ ! -x "$NSIS" ]; then
    echo "[!] Не найден makensis: $NSIS"
    echo "    Установите: pacman -S mingw-w64-ucrt-x86_64-nsis"
    exit 1
fi

if [ ! -f bin/OrcaAudit.exe ]; then
    echo "Сначала собираю программу..."
    ./build-static.sh
fi

mkdir -p dist
WIN_DIR="$(cygpath -w "$(pwd)" 2>/dev/null || pwd)"
"$NSIS" /V2 \
    "/DBIN=$WIN_DIR\\bin\\OrcaAudit.exe" \
    "/DOUTFILE=$WIN_DIR\\dist\\OrcaAudit-Setup-1.0.0.exe" \
    installer/OrcaAudit.nsi

echo "Готово: dist/OrcaAudit-Setup-1.0.0.exe"
