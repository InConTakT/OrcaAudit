#!/usr/bin/env bash
# Собирает OrcaAudit в Linux (ROSA, Fedora, Mageia, Debian/Ubuntu и т.п.).
# Результат — bin/OrcaAudit, запускается без установки.
set -euo pipefail
cd "$(dirname "$0")"

if ! command -v cmake >/dev/null 2>&1; then
    echo "Не найден cmake. Установите его:" >&2
    echo "  ROSA/Fedora: sudo dnf install cmake gcc-c++ make qt6-qtbase-devel" >&2
    echo "  Debian/Ubuntu: sudo apt install cmake g++ make qt6-base-dev" >&2
    exit 1
fi

BUILD_DIR=build-linux
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc 2>/dev/null || echo 4)"

mkdir -p bin
cp -f "$BUILD_DIR/bin/OrcaAudit" bin/OrcaAudit
chmod +x bin/OrcaAudit

echo
echo "Готово: bin/OrcaAudit"
echo "Запуск: ./bin/OrcaAudit"
echo
echo "Часть проверок (SYN-скан, трассировка, пароли Wi-Fi) требует root:"
echo "  sudo ./bin/OrcaAudit"
