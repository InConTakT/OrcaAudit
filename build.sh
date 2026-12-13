#!/usr/bin/env bash
# Собирает программу OrcaAudit.
# Готовый файл и все нужные ему библиотеки лежат в папке bin.
set -euo pipefail
cd "$(dirname "$0")"
export PATH=/mingw64/bin:/usr/bin:$PATH

mkdir -p build bin

# Сборка идёт в отдельной папке, чтобы в корне не появлялись мусорные файлы.
cd build
qmake6 ../OrcaAudit.pro -o Makefile
mingw32-make -f Makefile -j"$(nproc 2>/dev/null || echo 4)"
cd ..

# windeployqt кладёт рядом с программой библиотеки Qt и их папки плагинов.
if command -v windeployqt6 >/dev/null 2>&1; then
    windeployqt6 --release --no-translations --dir bin bin/OrcaAudit.exe || true
fi

# Эти три библиотеки относятся к MinGW, windeployqt их не копирует.
for dll in libwinpthread-1.dll libgcc_s_seh-1.dll libstdc++-6.dll; do
    cp -f "/mingw64/bin/$dll" bin/ 2>/dev/null || true
done

echo "Готово: bin/OrcaAudit.exe"
