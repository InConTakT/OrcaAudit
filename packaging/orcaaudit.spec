# Сборка RPM-пакета OrcaAudit для ROSA Linux (и других RPM-дистрибутивов).
# Запускайте не напрямую, а через build-rpm.sh из корня проекта.

%define debug_package %{nil}

Name:           orcaaudit
Version:        1.0.0
Release:        1
Summary:        Network and web application security audit
Summary[ru]:    Проверка сетей и веб-приложений
License:        GPL-3.0-or-later
URL:            https://github.com/
Source0:        OrcaAudit-%{version}.tar.gz
BuildArch:      x86_64

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  make
BuildRequires:  qt6-qtbase-devel

Recommends:     NetworkManager
Recommends:     iw
Recommends:     bluez

%description
OrcaAudit is a desktop tool for checking networks and web applications:
port scanning, DNS/SNMP/SMB/TLS checks, traceroute, Wi-Fi and Bluetooth
inventory, built-in rules, plugins and reports.

%description -l ru_RU
OrcaAudit — настольная программа для проверки сетей и веб-приложений:
сканирование портов, проверки DNS/SNMP/SMB/TLS, трассировка, инвентаризация
Wi-Fi и Bluetooth, встроенные правила, плагины и отчёты.

%prep
%setup -q -n OrcaAudit-%{version}

%build
mkdir -p build
cd build
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=%{_prefix}
make %{?_smp_mflags}

%install
cd build
DESTDIR=%{buildroot} cmake --install .

%post
update-desktop-database %{_datadir}/applications >/dev/null 2>&1 || :
gtk-update-icon-cache -f %{_datadir}/icons/hicolor >/dev/null 2>&1 || :

%postun
update-desktop-database %{_datadir}/applications >/dev/null 2>&1 || :
gtk-update-icon-cache -f %{_datadir}/icons/hicolor >/dev/null 2>&1 || :

%files
%{_bindir}/OrcaAudit
%{_datadir}/applications/orcaaudit.desktop
%{_datadir}/icons/hicolor/256x256/apps/orcaaudit.png
%license LICENSE
%doc README.md

%changelog
* Sat Dec 13 2026 OrcaAudit Project <noreply@example.com> - 1.0.0-1
- First Linux release.
