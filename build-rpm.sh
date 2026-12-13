#!/usr/bin/env bash
# Собирает RPM-пакет OrcaAudit для ROSA Linux.
# Результат — dist/OrcaAudit-<версия>-1.x86_64.rpm
set -euo pipefail
cd "$(dirname "$0")"

NAME=OrcaAudit
VERSION=1.0.0

if ! command -v rpmbuild >/dev/null 2>&1; then
    echo "Не найден rpmbuild. Установите инструменты сборки RPM:" >&2
    echo "  sudo dnf install rpm-build cmake gcc-c++ make qt6-qtbase-devel" >&2
    exit 1
fi

mkdir -p dist build-rpm/BUILD build-rpm/RPMS build-rpm/SOURCES build-rpm/SPECS build-rpm/SRPMS
TARBALL="dist/$NAME-$VERSION.tar.gz"
rm -f "$TARBALL"

# Сначала раскладываем исходники в папку с нужным именем, затем упаковываем:
# так в архиве гарантированно нет лишних файлов и пустых каталогов сборки.
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/$NAME-$VERSION"
tar \
    --exclude-vcs \
    --exclude='./build' \
    --exclude='./build-*' \
    --exclude='./bin' \
    --exclude='./dist' \
    --exclude='./installer' \
    -cf - . | tar -C "$STAGE/$NAME-$VERSION" -xf -
tar -C "$STAGE" -czf "$TARBALL" "$NAME-$VERSION"

rpmbuild -bb packaging/orcaaudit.spec \
    --define "_sourcedir $PWD/dist" \
    --define "_topdir $PWD/build-rpm" \
    --define "_smp_mflags -j$(nproc 2>/dev/null || echo 4)"

RPM=$(find build-rpm/RPMS -name '*.rpm' -type f -print -quit)
if [ -z "$RPM" ]; then
    echo "rpmbuild не создал пакет" >&2
    exit 1
fi

cp -f "$RPM" "dist/$NAME-$VERSION-1.x86_64.rpm"
echo
echo "Готово: dist/$NAME-$VERSION-1.x86_64.rpm"
echo "Установка: sudo dnf install ./dist/$NAME-$VERSION-1.x86_64.rpm"
