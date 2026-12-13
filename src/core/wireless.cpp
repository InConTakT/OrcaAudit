// Подключаем описание сканера беспроводных сетей.
#include "wireless.h"

// Подключаем строковые функции.
#include <QByteArray>
// Подключаем словарь для проверки известных имён сетей.
#include <QHash>
// Подключаем разбор XML профиля Wi-Fi.
#include <QXmlStreamReader>

// В Windows сканирование идёт через системный WLAN API и Winsock/Bluetooth.
#ifdef Q_OS_WIN

// Сначала подключаем Winsock, затем остальные заголовки Windows:
// так не возникает конфликт между старым winsock.h и winsock2.h.
#include <winsock2.h>
#include <ws2bth.h>
#include <windows.h>
#include <wlanapi.h>
#include <bluetoothapis.h>

// Подключаем алгоритмы сортировки и поиска.
#include <algorithm>
// Подключаем смещение поля в структуре.
#include <cstddef>
// Подключаем сравнение блоков памяти.
#include <cstring>
// Подключаем буфер для ответов Bluetooth.
#include <vector>

#endif

// В Linux сканирование идёт через NetworkManager (nmcli), iw и BlueZ
// (bluetoothctl) — это системные средства самого дистрибутива.
#ifdef Q_OS_LINUX

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>
#include <unistd.h>

#endif

// Собираем код в пространство имён ядра.
namespace pt::wireless {
namespace {

// Записываем текст ошибки, если вызывающий попросил её получить.
void setError(QString* error, const QString& text) {
    if (error) *error = text;
}

#ifdef Q_OS_WIN

// Переводим системный код ошибки Windows в читаемую строку.
QString systemError(DWORD code) {
    if (code == 0) return QString();
    // Просим Windows саму подобрать русский (или системный) текст.
    LPWSTR text = nullptr;
    const DWORD length = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&text), 0, nullptr);
    QString result;
    if (length > 0 && text) result = QString::fromWCharArray(text, int(length)).trimmed();
    if (text) LocalFree(text);
    if (result.isEmpty()) result = QStringLiteral("Код ошибки %1").arg(code);
    return result;
}

// Некоторые коды Bluetooth лучше объяснить простыми словами.
QString bluetoothError(DWORD code) {
    if (code == WSASERVICE_NOT_FOUND || code == WSAEPFNOSUPPORT ||
        code == ERROR_INVALID_HANDLE || code == ERROR_SERVICE_NOT_ACTIVE) {
        return QStringLiteral("Bluetooth недоступен: включите адаптер и службу Bluetooth");
    }
    return systemError(code);
}

// Делаем из шести байт строку вида AA:BB:CC:DD:EE:FF.
QString macFromBytes(const UCHAR* bytes) {
    return QString::asprintf("%02X:%02X:%02X:%02X:%02X:%02X",
                             bytes[0], bytes[1], bytes[2],
                             bytes[3], bytes[4], bytes[5]);
}

// Bluetooth хранит адрес как 48-битное число: старший байт — первый.
QString macFromBthAddr(BTH_ADDR address) {
    return QString::asprintf("%02X:%02X:%02X:%02X:%02X:%02X",
                             int((address >> 40) & 0xff), int((address >> 32) & 0xff),
                             int((address >> 24) & 0xff), int((address >> 16) & 0xff),
                             int((address >> 8) & 0xff), int(address & 0xff));
}

// Достаём имя сети из структуры WLAN. Имена бывают не в UTF-8,
// поэтому при битых символах берём однобайтовую кодировку.
QString ssidText(const DOT11_SSID& ssid) {
    const int length = qMin<int>(int(ssid.uSSIDLength), 32);
    const QByteArray raw(reinterpret_cast<const char*>(ssid.ucSSID), length);
    QString result = QString::fromUtf8(raw);
    if (result.contains(QChar(0xFFFD))) result = QString::fromLatin1(raw);
    return result;
}

// По частоте канала определяем диапазон и номер канала.
void bandAndChannel(ULONG frequencyKhz, QString* band, int* channel) {
    const int mhz = int(frequencyKhz / 1000);
    if (mhz >= 2401 && mhz <= 2490) {
        *band = QStringLiteral("2.4");
        *channel = (mhz == 2484) ? 14 : qBound(1, (mhz - 2407) / 5, 13);
    } else if (mhz >= 4910 && mhz < 5900) {
        *band = QStringLiteral("5");
        *channel = qBound(1, (mhz - 5000) / 5, 196);
    } else if (mhz >= 5900 && mhz <= 7125) {
        *band = QStringLiteral("6");
        *channel = qBound(1, (mhz - 5950) / 5, 233);
    } else {
        // Частота неизвестна — оставляем поля пустыми.
        *band = QString();
        *channel = 0;
    }
}

// Читаем information elements точки доступа и определяем тип защиты.
// Указатель listBegin и размер нужны, чтобы не выйти за выделенную память.
QString securityFromIe(const WLAN_BSS_ENTRY& entry,
                       const quint8* listBegin, DWORD listSize) {
    const quint8* entryBytes = reinterpret_cast<const quint8*>(&entry);
    const qint64 offsetFromList = entryBytes - listBegin;
    if (offsetFromList < 0 || offsetFromList >= qint64(listSize)) {
        return entry.usCapabilityInformation & 0x0010
                   ? QStringLiteral("wep") : QStringLiteral("open");
    }
    // Сколько байтов осталось в выделенном блоке от этой записи.
    const quint32 available = quint32(listSize - quint64(offsetFromList));
    const quint32 start = qMin(entry.ulIeOffset, available);
    const quint32 length = qMin(entry.ulIeSize, available - start);
    const quint8* p = entryBytes + start;
    const quint8* end = p + length;

    bool wpaVendor = false;
    while (p + 2 <= end) {
        const int id = p[0];
        const int len = p[1];
        if (p + 2 + len > end) break;
        // RSN (ID 0x30) — это WPA2/WPA3 или Enterprise.
        if (id == 0x30 && len >= 6) {
            const quint8* q = p + 2;
            int pos = 2; // пропускаем версию RSN
            pos += 4;    // и групповой шифр
            if (pos + 2 > len) break;
            const int pairCount = q[pos] | (q[pos + 1] << 8);
            pos += 2 + pairCount * 4;
            if (pos + 2 > len) break;
            const int akmCount = q[pos] | (q[pos + 1] << 8);
            pos += 2;
            bool sae = false, psk = false, enterprise = false;
            for (int i = 0; i < akmCount && pos + 4 <= len; ++i) {
                // Байты идут от младшего к старшему, поэтому собираем число
                // в обратном порядке — получится привычный код 00:0F:AC:xx.
                const quint32 suite = (quint32(q[pos]) << 24) | (quint32(q[pos + 1]) << 16) |
                                      (quint32(q[pos + 2]) << 8) | quint32(q[pos + 3]);
                pos += 4;
                // AKM-наборы кодируются с OUI 00:0F:AC: SAE и OWE — WPA3,
                // PSK — WPA2, 802.1X — Enterprise.
                if (suite == 0x000fac08 || suite == 0x000fac12) sae = true;
                else if (suite == 0x000fac02 || suite == 0x000fac03) psk = true;
                else if (suite == 0x000fac01 || suite == 0x000fac05) enterprise = true;
            }
            if (sae) return QStringLiteral("wpa3");
            if (psk) return QStringLiteral("wpa2");
            if (enterprise) return QStringLiteral("enterprise");
        }
        // Старый WPA пакуют в vendor-элемент 00:50:F2:01.
        if (id == 0xDD && len >= 8 &&
            std::memcmp(p + 2, "\x00\x50\xF2\x01", 4) == 0) {
            wpaVendor = true;
        }
        p += 2 + len;
    }
    // Бит конфиденциальности в capability означает шифрование.
    const bool privacy = (entry.usCapabilityInformation & 0x0010) != 0;
    if (!privacy) return QStringLiteral("open");
    return wpaVendor ? QStringLiteral("wpa") : QStringLiteral("wep");
}

// Тип защиты для сети из кэша профилей (там нет information elements).
QString securityFromProfile(const WLAN_AVAILABLE_NETWORK& network) {
    if (!network.bSecurityEnabled) return QStringLiteral("open");
    switch (network.dot11DefaultAuthAlgorithm) {
    case DOT11_AUTH_ALGO_80211_SHARED_KEY:
        return QStringLiteral("wep");
    case DOT11_AUTH_ALGO_WPA:
        return QStringLiteral("wpa");
    case DOT11_AUTH_ALGO_WPA_PSK:
    case DOT11_AUTH_ALGO_RSNA:
    case DOT11_AUTH_ALGO_RSNA_PSK:
        return QStringLiteral("wpa2");
    case DOT11_AUTH_ALGO_WPA_NONE:
        return QStringLiteral("enterprise");
    default:
        return QStringLiteral("unknown");
    }
}

// Добавляем сеть в список, не допуская дублей по BSSID или имени.
void addNetwork(QVector<WifiNetwork>& list, const WifiNetwork& network) {
    for (WifiNetwork& existing : list) {
        const bool sameBssid = !network.bssid.isEmpty() &&
                               network.bssid == existing.bssid;
        const bool sameName = network.bssid.isEmpty() && existing.bssid.isEmpty() &&
                              network.ssid == existing.ssid &&
                              network.adapter == existing.adapter;
        if (!sameBssid && !sameName) continue;
        // Оставляем запись с более сильным сигналом.
        if (network.signal > existing.signal) {
            existing = network;
        } else {
            // Но имя из профиля может пригодиться даже слабой записи.
            if (existing.ssid.isEmpty() && !network.ssid.isEmpty()) {
                existing.ssid = network.ssid;
            }
        }
        return;
    }
    list.push_back(network);
}

// Название класса Bluetooth-устройства по классу устройства (COD).
QString bluetoothClass(DWORD cod) {
    switch (GET_COD_MAJOR(cod)) {
    case COD_MAJOR_COMPUTER:   return QStringLiteral("computer");
    case COD_MAJOR_PHONE:      return QStringLiteral("phone");
    case COD_MAJOR_LAN_ACCESS: return QStringLiteral("lan");
    case COD_MAJOR_AUDIO:      return QStringLiteral("audio");
    case COD_MAJOR_PERIPHERAL: return QStringLiteral("peripheral");
    case COD_MAJOR_IMAGING:    return QStringLiteral("imaging");
    case COD_MAJOR_WEARABLE:   return QStringLiteral("wearable");
    case COD_MAJOR_TOY:        return QStringLiteral("toy");
    case COD_MAJOR_HEALTH:     return QStringLiteral("health");
    default:                   return QStringLiteral("other");
    }
}

// Добавляем устройство в список, объединяя данные запроса и списка пар.
void addDevice(QVector<BluetoothDevice>& list, const BluetoothDevice& device) {
    for (BluetoothDevice& existing : list) {
        if (existing.address != device.address) continue;
        if (existing.name.isEmpty()) existing.name = device.name;
        if (existing.deviceClass == QStringLiteral("other")) {
            existing.deviceClass = device.deviceClass;
        }
        existing.paired = existing.paired || device.paired;
        existing.connected = existing.connected || device.connected;
        if (existing.source != device.source) existing.source = QStringLiteral("both");
        return;
    }
    list.push_back(device);
}

#endif // Q_OS_WIN

#ifdef Q_OS_LINUX

// Убираем цветовые управляющие последовательности из вывода программ.
QString stripAnsi(const QString& text) {
    static const QRegularExpression ansi(QStringLiteral("\\x1B\\[[0-9;]*[A-Za-z]"));
    QString copy = text;
    copy.remove(ansi);
    return copy;
}

// Есть ли программа в PATH.
bool toolExists(const QString& name) {
    return !QStandardPaths::findExecutable(name).isEmpty();
}

// Запускаем системную программу и забираем её обычный вывод.
// Возвращаем пустую строку, если запустить не удалось.
QString runTool(const QString& program, const QStringList& args, int timeoutMs,
                int* exitCode = nullptr) {
    QProcess process;
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(program, args);
    if (!process.waitForStarted(timeoutMs)) {
        if (exitCode) *exitCode = -1;
        return QString();
    }
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(2000);
    }
    if (exitCode) *exitCode = process.exitCode();
    return QString::fromLocal8Bit(process.readAllStandardOutput());
}

// Разбираем строку nmcli: поля разделены двоеточиями, а сами двоеточия
// внутри значений экранированы обратной косой чертой.
QStringList splitNmFields(const QString& line) {
    QStringList parts;
    QString current;
    bool escaped = false;
    for (const QChar ch : line) {
        if (escaped) {
            current += ch;
            escaped = false;
        } else if (ch == QLatin1Char('\\')) {
            escaped = true;
        } else if (ch == QLatin1Char(':')) {
            parts << current;
            current.clear();
        } else {
            current += ch;
        }
    }
    parts << current;
    return parts;
}

// Список беспроводных интерфейсов системы.
QStringList wifiInterfaces() {
    QStringList result;
    const QDir net(QStringLiteral("/sys/class/net"));
    const QStringList names = net.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& name : names) {
        if (QFileInfo::exists(QStringLiteral("/sys/class/net/%1/wireless").arg(name))) {
            result << name;
        }
    }
    return result;
}

// Определяем диапазон по частоте в МГц.
QString bandFromMhz(int mhz) {
    if (mhz <= 0) return QString();
    if (mhz < 3000) return QStringLiteral("2.4");
    if (mhz < 5925) return QStringLiteral("5");
    return QStringLiteral("6");
}

// Переводим частоту в номер канала.
int channelFromMhz(int mhz) {
    if (mhz <= 0) return 0;
    if (mhz == 2484) return 14;
    if (mhz >= 2412 && mhz <= 2472) return (mhz - 2407) / 5;
    if (mhz >= 5000 && mhz <= 5925) return (mhz - 5000) / 5;
    if (mhz >= 5955 && mhz <= 7115) return (mhz - 5950) / 5;
    return 0;
}

// Переводим строку защиты NetworkManager в наш код.
QString securityFromNmcli(const QString& value) {
    const QString text = value.trimmed().toUpper();
    // nmcli помечает открытую сеть пустым полем или прочерком «--».
    if (text.isEmpty() || text == QStringLiteral("--")) return QStringLiteral("open");
    if (text.contains(QStringLiteral("WPA3"))) return QStringLiteral("wpa3");
    if (text.contains(QStringLiteral("802.1X")) || text.contains(QStringLiteral("EAP"))) {
        return QStringLiteral("enterprise");
    }
    if (text.contains(QStringLiteral("WPA2"))) return QStringLiteral("wpa2");
    if (text.contains(QStringLiteral("WPA"))) return QStringLiteral("wpa");
    if (text.contains(QStringLiteral("WEP"))) return QStringLiteral("wep");
    return QStringLiteral("unknown");
}

// Читаем список сетей через NetworkManager.
QVector<WifiNetwork> scanWifiNmcli(const QString& iface, bool refresh, QString* firstError) {
    QStringList args{QStringLiteral("-t"), QStringLiteral("-f"),
                     QStringLiteral("IN-USE,SSID,BSSID,CHAN,SIGNAL,SECURITY,FREQ"),
                     QStringLiteral("device"), QStringLiteral("wifi"), QStringLiteral("list")};
    if (!iface.isEmpty()) args << QStringLiteral("ifname") << iface;
    // Свежий эфирный скан запрашиваем только по просьбе вызывающего:
    // иначе NetworkManager отдаёт уже собранный кэш почти мгновенно.
    if (refresh) args << QStringLiteral("--rescan") << QStringLiteral("yes");

    int code = 0;
    const QString output = runTool(QStringLiteral("nmcli"), args, 25000, &code);
    QVector<WifiNetwork> result;
    if (output.trimmed().isEmpty()) {
        if (firstError->isEmpty()) {
            *firstError = code == 0
                              ? QStringLiteral("Wi-Fi сетей не найдено. Включите адаптер и повторите попытку")
                              : QStringLiteral("nmcli не смог прочитать список сетей");
        }
        return result;
    }

    for (const QString& raw : output.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList fields = splitNmFields(raw);
        if (fields.size() < 7) continue;
        WifiNetwork net;
        const QString ssidText = fields.at(1);
        net.hidden = ssidText.isEmpty() || ssidText == QStringLiteral("--");
        net.ssid = net.hidden ? QString() : ssidText;
        net.bssid = fields.at(2).trimmed().toUpper();
        net.channel = fields.at(3).toInt();
        net.signal = qBound(0, fields.at(4).toInt(), 100);
        net.rssi = net.signal > 0 ? net.signal / 2 - 100 : 0;
        net.security = securityFromNmcli(fields.at(5));
        const int mhz = fields.at(6).toInt();
        net.band = bandFromMhz(mhz);
        if (!net.channel) net.channel = channelFromMhz(mhz);
        net.mode = QStringLiteral("infra");
        net.adapter = iface;
        result.push_back(net);
    }
    return result;
}

// Читаем список сетей напрямую через iw (нужны права root).
QVector<WifiNetwork> scanWifiIw(const QString& iface, QString* firstError) {
    int code = 0;
    const QString output =
        runTool(QStringLiteral("iw"), {QStringLiteral("dev"), iface, QStringLiteral("scan")},
                25000, &code);
    if (output.trimmed().isEmpty()) {
        if (firstError->isEmpty()) {
            *firstError = code != 0
                              ? QStringLiteral("iw scan: нужны права root (sudo orcaaudit)")
                              : QStringLiteral("Wi-Fi сетей не найдено");
        }
        return {};
    }

    QVector<WifiNetwork> result;
    WifiNetwork current;
    bool inside = false;
    bool privacy = false;
    bool hasRsn = false;
    bool hasWpa = false;
    bool hasWep = false;
    bool hasSae = false;
    int freqMhz = 0;

    auto flush = [&]() {
        if (!inside) return;
        current.adapter = iface;
        current.mode = QStringLiteral("infra");
        current.hidden = current.ssid.isEmpty();
        if (hasRsn) {
            current.security = hasSae ? QStringLiteral("wpa3") : QStringLiteral("wpa2");
        } else if (hasWpa) {
            current.security = QStringLiteral("wpa");
        } else if (hasWep || privacy) {
            current.security = QStringLiteral("wep");
        } else {
            current.security = QStringLiteral("open");
        }
        if (!current.band.isEmpty() || freqMhz) current.band = bandFromMhz(freqMhz);
        if (!current.channel) current.channel = channelFromMhz(freqMhz);
        result.push_back(current);
    };

    for (const QString& line : output.split(QLatin1Char('\n'))) {
        if (line.startsWith(QStringLiteral("BSS "))) {
            flush();
            current = WifiNetwork();
            inside = true;
            privacy = hasRsn = hasWpa = hasWep = hasSae = false;
            freqMhz = 0;
            const QString rest = line.mid(4).trimmed();
            const int paren = rest.indexOf(QLatin1Char('('));
            current.bssid =
                (paren > 0 ? rest.left(paren) : rest).trimmed().toUpper();
            continue;
        }
        if (!inside) continue;
        const QString text = line.trimmed();
        if (text.startsWith(QStringLiteral("SSID: "))) {
            current.ssid = text.mid(6);
        } else if (text.startsWith(QStringLiteral("signal: "))) {
            const QString value = text.mid(8).section(QLatin1Char(' '), 0, 0);
            current.rssi = qRound(value.toDouble());
            current.signal = qBound(0, 2 * (current.rssi + 100), 100);
        } else if (text.startsWith(QStringLiteral("freq: "))) {
            freqMhz = text.mid(6).toInt();
        } else if (text.startsWith(QStringLiteral("DS Parameter set: channel ")) ||
                   text.startsWith(QStringLiteral("primary channel: "))) {
            current.channel = text.section(QLatin1Char(' '), -1).toInt();
        } else if (text.startsWith(QStringLiteral("RSN:"))) {
            hasRsn = true;
        } else if (text.startsWith(QStringLiteral("WPA:"))) {
            hasWpa = true;
        } else if (text.startsWith(QStringLiteral("WEP:"))) {
            hasWep = true;
        } else if (text.contains(QStringLiteral("Authentication suites: SAE"))) {
            hasSae = true;
        } else if (text.startsWith(QStringLiteral("capability: ")) &&
                   text.contains(QStringLiteral("Privacy"))) {
            privacy = true;
        }
    }
    flush();
    return result;
}

// Значение ключа из ini-подобного файла NetworkManager.
QString iniValue(const QString& text, const QString& section, const QString& key) {
    bool inside = false;
    for (const QString& raw : text.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            inside = line.mid(1, line.size() - 2) == section;
            continue;
        }
        if (!inside) continue;
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) continue;
        if (line.left(eq).trimmed() == key) return line.mid(eq + 1).trimmed();
    }
    return QString();
}

// Снимаем кавычки и служебные escapes со значения ключа профиля.
QString unquoteValue(const QString& value) {
    QString text = value.trimmed();
    if (text.size() >= 2 && text.startsWith(QLatin1Char('"')) &&
        text.endsWith(QLatin1Char('"'))) {
        text = text.mid(1, text.size() - 2);
        text.replace(QStringLiteral("\\\""), QStringLiteral("\""));
        text.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
    }
    return text;
}

// Класс Bluetooth-устройства по иконке BlueZ.
QString bluetoothClassFromIcon(const QString& icon) {
    if (icon == QStringLiteral("computer")) return QStringLiteral("computer");
    if (icon == QStringLiteral("phone")) return QStringLiteral("phone");
    if (icon == QStringLiteral("network") || icon == QStringLiteral("network-wireless")) {
        return QStringLiteral("lan");
    }
    if (icon.startsWith(QStringLiteral("audio"))) return QStringLiteral("audio");
    if (icon.startsWith(QStringLiteral("input-"))) return QStringLiteral("peripheral");
    if (icon == QStringLiteral("printer") || icon == QStringLiteral("scanner")) {
        return QStringLiteral("imaging");
    }
    if (icon == QStringLiteral("watch") || icon.contains(QStringLiteral("wearable"))) {
        return QStringLiteral("wearable");
    }
    if (icon == QStringLiteral("toy")) return QStringLiteral("toy");
    return QStringLiteral("other");
}

// Разбираем строку «Device AA:BB:... Имя».
bool parseBluetoothLine(const QString& line, QString* address, QString* name) {
    static const QRegularExpression re(
        QStringLiteral("Device\\s+([0-9A-Fa-f]{2}(?::[0-9A-Fa-f]{2}){5})\\s*(.*)"));
    const QRegularExpressionMatch match = re.match(stripAnsi(line));
    if (!match.hasMatch()) return false;
    if (address) *address = match.captured(1).toUpper();
    if (name) *name = match.captured(2).trimmed();
    return true;
}

// Разбираем ответ `bluetoothctl info`.
void readBluetoothInfo(const QString& text, BluetoothDevice* device) {
    for (const QString& raw : stripAnsi(text).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.startsWith(QStringLiteral("Name: "))) {
            device->name = line.mid(6);
        } else if (line.startsWith(QStringLiteral("Icon: "))) {
            device->deviceClass = bluetoothClassFromIcon(line.mid(6));
        } else if (line.startsWith(QStringLiteral("RSSI: "))) {
            device->rssi = line.mid(6).toInt();
        } else if (line.startsWith(QStringLiteral("Paired: "))) {
            device->paired = line.mid(8).startsWith(QStringLiteral("yes"));
        } else if (line.startsWith(QStringLiteral("Connected: "))) {
            device->connected = line.mid(11).startsWith(QStringLiteral("yes"));
        }
    }
}

#endif // Q_OS_LINUX

// На этом блок заканчивается.
} // namespace

#ifdef Q_OS_WIN
// Достаём из XML профиля имя и открытый ключ, если Windows его выдала.
WifiCredential parseProfileXml(const QString& xml, const QString& fallbackName) {
    WifiCredential credential;
    credential.ssid = fallbackName;
    bool inSharedKey = false;
    bool encrypted = false;
    QString keyType;
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            const QString tag = reader.qualifiedName().toString();
            if (tag == QStringLiteral("sharedKey")) {
                inSharedKey = true;
            } else if (tag == QStringLiteral("name") && fallbackName.isEmpty()) {
                credential.ssid = reader.readElementText();
            } else if (inSharedKey && tag == QStringLiteral("keyMaterial")) {
                credential.password = reader.readElementText();
            } else if (inSharedKey && tag == QStringLiteral("protected")) {
                encrypted = reader.readElementText() == QStringLiteral("true");
            } else if (inSharedKey && tag == QStringLiteral("keyType")) {
                keyType = reader.readElementText();
            }
        } else if (reader.isEndElement() &&
                   reader.qualifiedName() == QStringLiteral("sharedKey")) {
            inSharedKey = false;
        }
    }
    if (encrypted) {
        credential.password.clear();
        credential.error = QStringLiteral("Пароль хранится в зашифрованном виде");
    } else if (credential.password.isEmpty()) {
        credential.error = keyType == QStringLiteral("passPhrase")
                               ? QStringLiteral("Пароль не сохранён на этом компьютере")
                               : QStringLiteral("Для этого профиля нет пароля");
    }
    return credential;
}
#endif

// Читаем пароли сохранённых профилей этого компьютера.
QVector<WifiCredential> savedWifiCredentials(QString* error) {
    setError(error, QString());
#ifdef Q_OS_WIN
    HANDLE client = nullptr;
    DWORD version = 0;
    DWORD code = WlanOpenHandle(2, nullptr, &version, &client);
    if (code != ERROR_SUCCESS) {
        setError(error, QStringLiteral("WLAN API: ") + systemError(code));
        return {};
    }
    struct ClientGuard {
        HANDLE handle;
        ~ClientGuard() { if (handle) WlanCloseHandle(handle, nullptr); }
    } clientGuard{client};

    PWLAN_INTERFACE_INFO_LIST interfaces = nullptr;
    code = WlanEnumInterfaces(client, nullptr, &interfaces);
    if (code != ERROR_SUCCESS) {
        setError(error, QStringLiteral("Список адаптеров: ") + systemError(code));
        return {};
    }
    struct InterfaceGuard {
        PVOID memory;
        ~InterfaceGuard() { if (memory) WlanFreeMemory(memory); }
    } interfaceGuard{interfaces};

    QVector<WifiCredential> result;
    QHash<QString, int> byName;
    QString firstError;
    for (DWORD i = 0; i < interfaces->dwNumberOfItems; ++i) {
        const GUID& guid = interfaces->InterfaceInfo[i].InterfaceGuid;
        PWLAN_PROFILE_INFO_LIST profiles = nullptr;
        code = WlanGetProfileList(client, &guid, nullptr, &profiles);
        if (code != ERROR_SUCCESS) {
            if (firstError.isEmpty()) firstError = systemError(code);
            continue;
        }
        struct ProfileGuard {
            PVOID memory;
            ~ProfileGuard() { if (memory) WlanFreeMemory(memory); }
        } profileGuard{profiles};

        for (DWORD k = 0; k < profiles->dwNumberOfItems; ++k) {
            const QString name = QString::fromWCharArray(profiles->ProfileInfo[k].strProfileName);
            if (name.isEmpty()) continue;
            // Просим Windows вернуть ключ в открытом виде (нужны права admin).
            DWORD flags = WLAN_PROFILE_GET_PLAINTEXT_KEY;
            DWORD granted = 0;
            LPWSTR xml = nullptr;
            code = WlanGetProfile(client, &guid,
                                  profiles->ProfileInfo[k].strProfileName,
                                  nullptr, &xml, &flags, &granted);
            if (code != ERROR_SUCCESS) {
                WifiCredential failed;
                failed.ssid = name;
                failed.error = code == ERROR_ACCESS_DENIED
                                   ? QStringLiteral("Нужны права администратора")
                                   : systemError(code);
                if (!byName.contains(name)) {
                    byName.insert(name, result.size());
                    result.push_back(failed);
                }
                if (firstError.isEmpty()) firstError = failed.error;
                continue;
            }
            WifiCredential credential = parseProfileXml(QString::fromWCharArray(xml), name);
            WlanFreeMemory(xml);
            const int existing = byName.value(name, -1);
            if (existing >= 0) {
                // Оставляем запись с реальным паролем, если она есть.
                if (!credential.password.isEmpty() && result[existing].password.isEmpty()) {
                    result[existing] = credential;
                }
            } else {
                byName.insert(name, result.size());
                result.push_back(credential);
            }
        }
    }
    std::sort(result.begin(), result.end(),
              [](const WifiCredential& a, const WifiCredential& b) {
                  return a.ssid < b.ssid;
              });
    setError(error, result.isEmpty() ? firstError : QString());
    return result;
#else
    // NetworkManager хранит профили в /etc/NetworkManager/system-connections.
    // Файлы закрыты от обычного пользователя, поэтому без root пароли недоступны.
    const QDir profilesDir(QStringLiteral("/etc/NetworkManager/system-connections"));
    if (!profilesDir.exists()) {
        setError(error, QStringLiteral("Профили NetworkManager не найдены"));
        return {};
    }
    if (!profilesDir.isReadable()) {
        setError(error, QStringLiteral(
                            "Нужны права root: профили NetworkManager доступны только администратору"));
        return {};
    }

    QVector<WifiCredential> result;
    QString firstError;
    bool permissionDenied = false;
    const QStringList files = profilesDir.entryList(
        QDir::Files | QDir::Hidden, QDir::Name);
    for (const QString& file : files) {
        QFile handle(profilesDir.filePath(file));
        if (!handle.open(QIODevice::ReadOnly | QIODevice::Text)) {
            permissionDenied = true;
            continue;
        }
        const QString text = QString::fromUtf8(handle.readAll());
        const QString security = text.section(QStringLiteral("[wifi-security]"), 1, 1);
        const bool hasSecuritySection =
            text.contains(QStringLiteral("[wifi-security]")) && !security.isEmpty();

        WifiCredential credential;
        credential.ssid = unquoteValue(iniValue(text, QStringLiteral("wifi"), QStringLiteral("ssid")));
        if (credential.ssid.isEmpty()) {
            credential.ssid = file;
            if (credential.ssid.endsWith(QStringLiteral(".nmconnection"))) {
                credential.ssid.chop(13); // длина ".nmconnection"
            }
        }

        const QString keyMgmt =
            iniValue(text, QStringLiteral("wifi-security"), QStringLiteral("key-mgmt"));
        const QString psk = unquoteValue(
            iniValue(text, QStringLiteral("wifi-security"), QStringLiteral("psk")));
        const QString wepKey = unquoteValue(
            iniValue(text, QStringLiteral("wifi-security"), QStringLiteral("wep-key0")));

        if (!psk.isEmpty()) {
            credential.password = psk;
        } else if (!wepKey.isEmpty()) {
            credential.password = wepKey;
        } else if (security.contains(QStringLiteral("802-1x"))) {
            credential.error = QStringLiteral("Корпоративная сеть: пароль вводится при подключении");
        } else if (keyMgmt.isEmpty() || keyMgmt == QStringLiteral("none")) {
            credential.error = QStringLiteral("Открытая сеть — пароля нет");
        } else {
            credential.error = QStringLiteral("Пароль не сохранён на этом компьютере");
        }
        if (hasSecuritySection && credential.password.isEmpty() &&
            credential.error.isEmpty()) {
            credential.error = QStringLiteral("Пароль не сохранён на этом компьютере");
        }
        if (credential.password.isEmpty() && !credential.error.isEmpty() &&
            firstError.isEmpty()) {
            firstError = credential.error;
        }
        result.push_back(credential);
    }

    if (result.isEmpty() && permissionDenied) {
        setError(error, QStringLiteral(
                            "Нужны права администратора: запустите программу через sudo "
                            "или откройте доступ к профилям NetworkManager"));
        return {};
    }
    std::sort(result.begin(), result.end(),
              [](const WifiCredential& a, const WifiCredential& b) {
                  return a.ssid < b.ssid;
              });
    setError(error, result.isEmpty() ? firstError : QString());
    return result;
#endif
}

// Ищем Wi-Fi сети через системный API WLAN.
QVector<WifiNetwork> scanWifi(bool includeHidden, bool refresh, QString* error) {
    setError(error, QString());
#ifdef Q_OS_WIN
    // Открываем клиент WLAN. Версия 2 есть во всех поддерживаемых Windows.
    HANDLE client = nullptr;
    DWORD version = 0;
    DWORD code = WlanOpenHandle(2, nullptr, &version, &client);
    if (code != ERROR_SUCCESS) {
        setError(error, QStringLiteral("WLAN API: ") + systemError(code));
        return {};
    }
    // Закрываем(handle) даже при раннем выходе из функции.
    struct ClientGuard {
        HANDLE handle;
        ~ClientGuard() { if (handle) WlanCloseHandle(handle, nullptr); }
    } clientGuard{client};

    // Перебираем все беспроводные адаптеры.
    PWLAN_INTERFACE_INFO_LIST interfaces = nullptr;
    code = WlanEnumInterfaces(client, nullptr, &interfaces);
    if (code != ERROR_SUCCESS) {
        setError(error, QStringLiteral("Список адаптеров: ") + systemError(code));
        return {};
    }
    struct InterfaceGuard {
        PVOID memory;
        ~InterfaceGuard() { if (memory) WlanFreeMemory(memory); }
    } interfaceGuard{interfaces};

    if (interfaces->dwNumberOfItems == 0) {
        setError(error, QStringLiteral("Wi-Fi адаптеры не найдены"));
        return {};
    }

    QVector<WifiNetwork> result;
    QHash<QString, bool> knownNames;
    for (DWORD i = 0; i < interfaces->dwNumberOfItems; ++i) {
        const WLAN_INTERFACE_INFO& info = interfaces->InterfaceInfo[i];
        const QString adapter = QString::fromWCharArray(info.strInterfaceDescription);

        // Просим обновить кэш: без этого видны только старые сети.
        // WlanScan асинхронна, поэтому даём адаптеру время завершить обзор.
        if (refresh) {
            WlanScan(client, &info.InterfaceGuid, nullptr, nullptr, nullptr);
            Sleep(1200);
        }

        // Список BSS — это реально принятые маяки, включая скрытые точки.
        // Четвёртый аргумент FALSE означает «показать все сети, а не только защищённые».
        PWLAN_BSS_LIST bssList = nullptr;
        code = WlanGetNetworkBssList(client, &info.InterfaceGuid, nullptr,
                                     dot11_BSS_type_any, FALSE, nullptr, &bssList);
        if (code == ERROR_SUCCESS && bssList) {
            const quint8* begin = reinterpret_cast<const quint8*>(bssList);
            for (DWORD k = 0; k < bssList->dwNumberOfItems; ++k) {
                const WLAN_BSS_ENTRY& entry = bssList->wlanBssEntries[k];
                WifiNetwork net;
                net.bssid = macFromBytes(entry.dot11Bssid);
                net.signal = int(entry.uLinkQuality);
                net.rssi = int(entry.lRssi);
                net.hidden = entry.dot11Ssid.uSSIDLength == 0;
                net.ssid = net.hidden ? QString() : ssidText(entry.dot11Ssid);
                net.mode = entry.dot11BssType == dot11_BSS_type_independent
                               ? QStringLiteral("adhoc") : QStringLiteral("infra");
                net.security = securityFromIe(entry, begin, bssList->dwTotalSize);
                net.adapter = adapter;
                bandAndChannel(entry.ulChCenterFrequency, &net.band, &net.channel);
                if (!net.hidden) knownNames.insert(net.ssid, true);
                if (!includeHidden && net.hidden) continue;
                addNetwork(result, net);
            }
            WlanFreeMemory(bssList);
        }

        // Доступные сети дополняют список сохранёнными профилями, в том числе
        // скрытыми (приватными) сетями, которые сейчас не широковещают имя.
        PWLAN_AVAILABLE_NETWORK_LIST available = nullptr;
        const DWORD flags = WLAN_AVAILABLE_NETWORK_INCLUDE_ALL_ADHOC_PROFILES |
                            WLAN_AVAILABLE_NETWORK_INCLUDE_ALL_MANUAL_HIDDEN_PROFILES;
        code = WlanGetAvailableNetworkList(client, &info.InterfaceGuid, flags,
                                           nullptr, &available);
        if (code == ERROR_SUCCESS && available) {
            for (DWORD k = 0; k < available->dwNumberOfItems; ++k) {
                const WLAN_AVAILABLE_NETWORK& item = available->Network[k];
                const bool hidden = item.dot11Ssid.uSSIDLength == 0;
                QString name = ssidText(item.dot11Ssid);
                if (name.isEmpty()) name = QString::fromWCharArray(item.strProfileName);
                if (name.isEmpty()) continue;
                // Обычные сети уже есть в списке BSS — не дублируем их.
                if (!hidden && knownNames.contains(name)) continue;
                if (!includeHidden && hidden) continue;
                WifiNetwork net;
                net.ssid = name;
                net.hidden = hidden;
                net.signal = int(item.wlanSignalQuality);
                net.security = securityFromProfile(item);
                net.mode = hidden ? QStringLiteral("profile")
                                  : (item.dot11BssType == dot11_BSS_type_independent
                                         ? QStringLiteral("adhoc") : QStringLiteral("infra"));
                net.adapter = adapter;
                addNetwork(result, net);
            }
            WlanFreeMemory(available);
        }
    }

    // Сначала идут сети с лучшим сигналом.
    std::sort(result.begin(), result.end(),
              [](const WifiNetwork& a, const WifiNetwork& b) {
                  // Сети только из профиля (без BSSID) идут в конце списка.
                  if (a.bssid.isEmpty() != b.bssid.isEmpty()) return !a.bssid.isEmpty();
                  if (a.signal != b.signal) return a.signal > b.signal;
                  return a.ssid < b.ssid;
              });
    if (result.isEmpty()) {
        setError(error, QStringLiteral("Wi-Fi сетей не найдено. Включите адаптер и повторите попытку"));
    }
    return result;
#else
    QVector<WifiNetwork> result;
    QString firstError;
    const QStringList interfaces = wifiInterfaces();

    // NetworkManager не требует root и отдаёт уже собранный кэш сетей.
    if (toolExists(QStringLiteral("nmcli"))) {
        if (interfaces.isEmpty()) {
            result = scanWifiNmcli(QString(), refresh, &firstError);
        } else {
            for (const QString& iface : interfaces) {
                result += scanWifiNmcli(iface, refresh, &firstError);
            }
        }
    }

    // Если NetworkManager недоступен, читаем эфир напрямую через iw (нужен root).
    if (result.isEmpty() && !interfaces.isEmpty()) {
        for (const QString& iface : interfaces) {
            const QVector<WifiNetwork> part = scanWifiIw(iface, &firstError);
            result += part;
            if (!part.isEmpty()) break;
        }
    }

    if (result.isEmpty()) {
        if (interfaces.isEmpty()) {
            setError(error, QStringLiteral(
                                "Wi-Fi адаптер не найден. Подключите адаптер и повторите попытку"));
        } else {
            setError(error, firstError.isEmpty()
                               ? QStringLiteral("Wi-Fi сетей не найдено. Включите адаптер и повторите попытку")
                               : firstError);
        }
        return {};
    }

    // Один и тот же BSSID мог прийти с нескольких адаптеров — оставляем сильнейший.
    QVector<WifiNetwork> unique;
    QHash<QString, int> byBssid;
    for (const WifiNetwork& net : result) {
        if (net.hidden && !includeHidden) continue;
        const QString key = net.bssid.isEmpty() ? net.ssid : net.bssid;
        const int existing = byBssid.value(key, -1);
        if (existing >= 0) {
            if (unique[existing].signal < net.signal) unique[existing] = net;
            continue;
        }
        byBssid.insert(key, unique.size());
        unique.push_back(net);
    }

    // Сначала идут сети с лучшим сигналом.
    std::sort(unique.begin(), unique.end(),
              [](const WifiNetwork& a, const WifiNetwork& b) {
                  if (a.bssid.isEmpty() != b.bssid.isEmpty()) return !a.bssid.isEmpty();
                  if (a.signal != b.signal) return a.signal > b.signal;
                  return a.ssid < b.ssid;
              });
    if (unique.isEmpty()) {
        setError(error, QStringLiteral(
                            "Wi-Fi сетей не найдено. Включите адаптер и повторите попытку"));
    }
    return unique;
#endif
}

// Ищем Bluetooth-устройства запросом neighborhood и списком спаренных.
QVector<BluetoothDevice> scanBluetooth(QString* error) {
    setError(error, QString());
#ifdef Q_OS_WIN
    QVector<BluetoothDevice> result;
    QString firstError;

    // Winsock нужно инициализировать явно: Qt не гарантирует вызов WSAStartup.
    WSADATA wsaData = {};
    const int startup = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (startup != 0) {
        setError(error, QStringLiteral("Winsock: ") + systemError(DWORD(startup)));
        return {};
    }
    struct WsaGuard {
        ~WsaGuard() { WSACleanup(); }
    } wsaGuard;

    // Запрос neighborhood: LUP_FLUSHCACHE заставляет радио сделать inquiry.
    WSAQUERYSETW query = {};
    query.dwSize = sizeof(query);
    query.dwNameSpace = NS_BTH;
    HANDLE lookup = INVALID_HANDLE_VALUE;
    int rc = WSALookupServiceBeginW(&query, LUP_CONTAINERS | LUP_FLUSHCACHE, &lookup);
    if (rc == SOCKET_ERROR) {
        firstError = QStringLiteral("Bluetooth inquiry: ") +
                     bluetoothError(DWORD(WSAGetLastError()));
    } else {
        // Ответ может быть больше 4 КБ — берём запас.
        std::vector<char> buffer(16 * 1024);
        for (;;) {
            std::fill(buffer.begin(), buffer.end(), 0);
            auto* answer = reinterpret_cast<WSAQUERYSETW*>(buffer.data());
            answer->dwSize = sizeof(WSAQUERYSETW);
            DWORD size = DWORD(buffer.size());
            rc = WSALookupServiceNextW(lookup,
                                      LUP_RETURN_NAME | LUP_RETURN_ADDR | LUP_RETURN_BLOB,
                                      &size, answer);
            if (rc == SOCKET_ERROR) {
                const int wsaError = WSAGetLastError();
                if (wsaError != WSA_E_NO_MORE && wsaError != WSAENOMORE &&
                    firstError.isEmpty()) {
                    firstError = QStringLiteral("Bluetooth inquiry: ") +
                                 bluetoothError(DWORD(wsaError));
                }
                break;
            }
            if (!answer->lpcsaBuffer || !answer->lpcsaBuffer->RemoteAddr.lpSockaddr) {
                continue;
            }
            auto* address = reinterpret_cast<SOCKADDR_BTH*>(
                answer->lpcsaBuffer->RemoteAddr.lpSockaddr);
            BluetoothDevice device;
            device.address = macFromBthAddr(address->btAddr);
            if (answer->lpszServiceInstanceName) {
                device.name = QString::fromWCharArray(answer->lpszServiceInstanceName);
            }
            device.source = QStringLiteral("inquiry");
            // В blob Windows прикладывает class of device.
            if (answer->lpBlob && answer->lpBlob->pBlobData &&
                answer->lpBlob->cbSize >=
                    offsetof(BTH_DEVICE_INFO, classOfDevice) + sizeof(BTH_COD)) {
                const auto* info = reinterpret_cast<const BTH_DEVICE_INFO*>(
                    answer->lpBlob->pBlobData);
                device.deviceClass = bluetoothClass(info->classOfDevice);
            }
            addDevice(result, device);
        }
        WSALookupServiceEnd(lookup);
    }

    // Надёжный путь: перебираем радио и явно запрашиваем inquiry.
    // Без hRadio и с fIssueInquiry=FALSE этот API на многих машинах
    // возвращает ERROR_INVALID_HANDLE и не показывает вообще ничего.
    BLUETOOTH_FIND_RADIO_PARAMS radioParams = {};
    radioParams.dwSize = sizeof(radioParams);
    HANDLE radio = nullptr;
    HBLUETOOTH_RADIO_FIND radioFind = BluetoothFindFirstRadio(&radioParams, &radio);
    if (!radioFind) {
        if (firstError.isEmpty()) {
            firstError = QStringLiteral("Bluetooth: ") +
                         bluetoothError(DWORD(GetLastError()));
        }
    } else {
        do {
            BLUETOOTH_DEVICE_SEARCH_PARAMS params = {};
            params.dwSize = sizeof(params);
            params.fReturnAuthenticated = TRUE;
            params.fReturnRemembered = TRUE;
            // Неспаренные соседи — это устройства рядом, а не только свои.
            params.fReturnUnknown = TRUE;
            params.fReturnConnected = TRUE;
            params.fIssueInquiry = TRUE;
            params.cTimeoutMultiplier = 4; // примерно 5 секунд на один радиомодуль
            params.hRadio = radio;
            BLUETOOTH_DEVICE_INFO info = {};
            info.dwSize = sizeof(info);
            HBLUETOOTH_DEVICE_FIND find = BluetoothFindFirstDevice(&params, &info);
            if (!find) {
                if (firstError.isEmpty()) {
                    const DWORD code = GetLastError();
                    if (code != ERROR_NO_MORE_ITEMS) {
                        firstError = QStringLiteral("Bluetooth: ") + bluetoothError(code);
                    }
                }
            } else {
                do {
                    BluetoothDevice device;
                    device.address = macFromBthAddr(info.Address.ullLong);
                    device.name = QString::fromWCharArray(info.szName);
                    device.deviceClass = bluetoothClass(info.ulClassofDevice);
                    device.paired = info.fAuthenticated || info.fRemembered;
                    device.connected = info.fConnected != FALSE;
                    device.source = QStringLiteral("inquiry");
                    addDevice(result, device);
                } while (BluetoothFindNextDevice(find, &info));
                BluetoothFindDeviceClose(find);
            }
            CloseHandle(radio);
        } while (BluetoothFindNextRadio(radioFind, &radio));
        BluetoothFindRadioClose(radioFind);
    }

    // Сначала подключённые и спаренные, потом по имени.
    std::sort(result.begin(), result.end(),
              [](const BluetoothDevice& a, const BluetoothDevice& b) {
                  if (a.connected != b.connected) return a.connected > b.connected;
                  if (a.paired != b.paired) return a.paired > b.paired;
                  return a.name < b.name;
              });
    // Если что-то найдено, мелкие ошибки API не важны.
    setError(error, result.isEmpty() ? firstError : QString());
    return result;
#else
    if (!toolExists(QStringLiteral("bluetoothctl"))) {
        setError(error, QStringLiteral(
                            "BlueZ не найден. Установите пакет bluez и включите службу bluetooth"));
        return {};
    }

    // Включаем адаптер (может потребоваться root) и слушаем эфир несколько секунд.
    runTool(QStringLiteral("bluetoothctl"),
            {QStringLiteral("power"), QStringLiteral("on")}, 4000);
    runTool(QStringLiteral("bluetoothctl"),
            {QStringLiteral("scan"), QStringLiteral("on")}, 9000);

    const QString list = runTool(QStringLiteral("bluetoothctl"),
                                 {QStringLiteral("devices")}, 5000);
    QVector<BluetoothDevice> result;
    QHash<QString, int> byAddress;
    for (const QString& line :
         stripAnsi(list).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        QString address;
        QString name;
        if (!parseBluetoothLine(line, &address, &name)) continue;
        if (byAddress.contains(address)) continue;
        BluetoothDevice device;
        device.address = address;
        device.name = name;
        device.source = QStringLiteral("inquiry");
        byAddress.insert(address, result.size());
        result.push_back(device);
    }

    // Для каждого адреса уточняем имя, иконку, RSSI и признаки пары.
    const int limit = qMin(static_cast<int>(result.size()), 32);
    for (int i = 0; i < limit; ++i) {
        const QString info = runTool(QStringLiteral("bluetoothctl"),
                                     {QStringLiteral("info"), result[i].address}, 2500);
        readBluetoothInfo(info, &result[i]);
        if (result[i].name.isEmpty()) result[i].name = result[i].address;
        result[i].source = result[i].paired
                               ? QStringLiteral("paired")
                               : QStringLiteral("inquiry");
    }

    // Отдельно добираем спаренные устройства: в новых BlueZ это `devices Paired`.
    const QString paired = runTool(
        QStringLiteral("bluetoothctl"),
        {QStringLiteral("devices"), QStringLiteral("Paired")}, 5000);
    for (const QString& line :
         stripAnsi(paired).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        QString address;
        QString name;
        if (!parseBluetoothLine(line, &address, &name)) continue;
        const int existing = byAddress.value(address, -1);
        if (existing >= 0) {
            result[existing].paired = true;
            result[existing].source = QStringLiteral("both");
            if (result[existing].name.isEmpty()) result[existing].name = name;
            continue;
        }
        BluetoothDevice device;
        device.address = address;
        device.name = name;
        device.paired = true;
        device.source = QStringLiteral("paired");
        readBluetoothInfo(runTool(QStringLiteral("bluetoothctl"),
                                  {QStringLiteral("info"), address}, 2500),
                          &device);
        if (device.name.isEmpty()) device.name = name;
        byAddress.insert(address, result.size());
        result.push_back(device);
    }

    // Сначала подключённые и спаренные, потом по имени.
    std::sort(result.begin(), result.end(),
              [](const BluetoothDevice& a, const BluetoothDevice& b) {
                  if (a.connected != b.connected) return a.connected > b.connected;
                  if (a.paired != b.paired) return a.paired > b.paired;
                  return a.name < b.name;
              });
    setError(error, result.isEmpty()
                        ? QStringLiteral("Bluetooth-устройств не найдено. Включите адаптер и повторите попытку")
                        : QString());
    return result;
#endif
}

// Признак поддержки сканирования на текущей системе.
bool isAvailable() {
#ifdef Q_OS_WIN
    return true;
#elif defined(Q_OS_LINUX)
    // На Linux хватает NetworkManager либо прямого доступа к адаптеру через iw.
    return toolExists(QStringLiteral("nmcli")) || toolExists(QStringLiteral("iw")) ||
           !wifiInterfaces().isEmpty();
#else
    return false;
#endif
}

// На этом пространство имён заканчивается.
} // namespace pt::wireless
