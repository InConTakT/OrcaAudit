#!/usr/bin/env bash
# OrcaAudit — быстрый старт в Linux (ROSA / Fedora / Mageia, Debian / Ubuntu).
# Ставит зависимости, собирает программу, при желании собирает RPM и запускает.
#
#   bash linux-quickstart.sh              # зависимости + сборка + запуск
#   bash linux-quickstart.sh --no-run     # только зависимости и сборка
#   bash linux-quickstart.sh --rpm        # ещё и RPM-пакет
#   bash linux-quickstart.sh --no-install # без установки пакетов
#   bash linux-quickstart.sh --help
#
set -euo pipefail
cd "$(dirname "$0")"

DO_INSTALL=1
DO_RUN=1
DO_RPM=0

for arg in "$@"; do
    case "$arg" in
        --no-install) DO_INSTALL=0 ;;
        --no-run)     DO_RUN=0 ;;
        --rpm)        DO_RPM=1 ;;
        -h|--help)
            sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'
            exit 0
            ;;
        *)
            echo "Неизвестный параметр: $arg" >&2
            echo "Допустимо: --no-install, --no-run, --rpm, --help" >&2
            exit 2
            ;;
    esac
done

# Для установки пакетов нужен root; если уже root — sudo не требуется.
SUDO=""
if [ "$(id -u)" -ne 0 ]; then
    if command -v sudo >/dev/null 2>&1; then
        SUDO="sudo"
    else
        echo "[!] Нужны права root, но sudo не найден. Запустите скрипт от root." >&2
        exit 1
    fi
fi

install_deps() {
    if command -v dnf >/dev/null 2>&1; then
        echo "==> Установка зависимостей (dnf)"
        # Основной набор: компилятор, CMake, Qt 6 и системные утилиты Wi-Fi/BT.
        if ! $SUDO dnf install -y cmake gcc-c++ make qt6-qtbase-devel \
                NetworkManager iw bluez; then
            echo "[!] Стандартные имена пакетов не подошли." >&2
            echo "    Найдите пакет разработки Qt 6 вручную:" >&2
            echo "    dnf search qt6 | grep -i devel" >&2
            exit 1
        fi
        if [ "$DO_RPM" -eq 1 ]; then
            $SUDO dnf install -y rpm-build
        fi
    elif command -v apt-get >/dev/null 2>&1; then
        echo "==> Установка зависимостей (apt)"
        $SUDO apt-get update
        $SUDO apt-get install -y cmake g++ make qt6-base-dev libgl-dev \
            network-manager iw bluez
        if [ "$DO_RPM" -eq 1 ]; then
            echo "[!] На Debian/Ubuntu RPM этим скриптом не собирается — пропускаю." >&2
            DO_RPM=0
        fi
    else
        echo "[!] Не найден dnf или apt-get." >&2
        echo "    Установите вручную: cmake gcc-c++ make qt6-qtbase-devel" >&2
        echo "    и системные утилиты: NetworkManager iw bluez" >&2
        exit 1
    fi
}

if [ "$DO_INSTALL" -eq 1 ]; then
    install_deps
fi

if ! command -v cmake >/dev/null 2>&1; then
    echo "[!] cmake не найден. Установите его или запустите скрипт без --no-install." >&2
    exit 1
fi

echo
echo "==> Сборка OrcaAudit"
bash build-linux.sh

if [ "$DO_RPM" -eq 1 ]; then
    if command -v rpmbuild >/dev/null 2>&1; then
        echo
        echo "==> Сборка RPM-пакета"
        bash build-rpm.sh
    else
        echo "[!] rpmbuild не найден — сборка RPM пропущена." >&2
    fi
fi

echo
echo "Готово."
echo "  Программа: $(pwd)/bin/OrcaAudit"
echo "  Запуск:    ./bin/OrcaAudit"
if [ "$DO_RPM" -eq 1 ] && [ -d dist ]; then
    echo "  RPM:       $(pwd)/dist"
fi
echo
echo "Для SYN-скана, трассировки и паролей Wi-Fi нужен root или CAP_NET_RAW:"
echo "  sudo setcap cap_net_raw+ep $(pwd)/bin/OrcaAudit"
echo "  sudo ./bin/OrcaAudit"
echo

if [ "$DO_RUN" -eq 1 ]; then
    echo "==> Запуск OrcaAudit"
    exec ./bin/OrcaAudit
fi
