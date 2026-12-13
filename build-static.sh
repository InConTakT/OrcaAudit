#!/usr/bin/env bash
# Собирает ОДИН самостоятельный OrcaAudit.exe — без Qt DLL и без MinGW DLL рядом.
# Нужен статически собранный Qt 6 из MSYS2 (UCRT64):
#   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make \
#             mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-tools \
#             mingw-w64-ucrt-x86_64-qt6-static
# Результат: bin/OrcaAudit.exe (один файл, только системные DLL Windows).
set -euo pipefail
cd "$(dirname "$0")"

QTS="${QTSTATIC:-C:/msys64/ucrt64/qt6-static}"
BUILD="build-static"

if [ ! -x "$QTS/bin/qmake6.exe" ]; then
    echo "[!] Не найден статический Qt: $QTS/bin/qmake6.exe"
    echo "    Установите: pacman -S mingw-w64-ucrt-x86_64-qt6-static"
    exit 1
fi

export PATH="/c/msys64/ucrt64/bin:/usr/bin:$PATH"
mkdir -p "$BUILD" bin

# Пакет MSYS2 лежит не в стандартном каталоге, поэтому qmake нужно подсказать,
# где искать mkspecs, заголовки и встроенные плагины.
cat > "$BUILD/qt-static.conf" <<EOF
[Paths]
Prefix=$QTS
Headers=include/qt6
ArchData=.
Data=share/qt6
HostPrefix=$QTS
HostData=share/qt6
HostLibraryExecutables=share/qt6/bin
LibraryExecutables=share/qt6/bin
Plugins=share/qt6/plugins
QmlImports=qml
Translations=share/qt6/translations
EOF

cd "$BUILD"
"$QTS/bin/qmake6.exe" -qtconf "$(pwd)/qt-static.conf" ../OrcaAudit.pro -o Makefile
mingw32-make -f Makefile -j"$(nproc 2>/dev/null || echo 4)"
cd ..

echo "Готово: bin/OrcaAudit.exe — один файл, без внешних DLL"
