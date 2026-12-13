// Подключаем файл только один раз.
#pragma once

// Подключаем тип строки.
#include <QString>
// Подключаем список.
#include <QVector>

// Кладём всё в пространство имён ядра программы.
namespace pt::wireless {

// Одна найденная Wi-Fi сеть.
struct WifiNetwork {
    // Имя сети. Пустое, если сеть не широковещает SSID.
    QString ssid;
    // Аппаратный адрес точки доступа (BSSID).
    QString bssid;
    // Качество сигнала от 0 до 100.
    int signal = 0;
    // Уровень сигнала в дБм (отрицательное число).
    int rssi = 0;
    // Номер канала, если удалось определить.
    int channel = 0;
    // Диапазон: "2.4", "5", "6" или пустая строка.
    QString band;
    // Тип защиты: open, wep, wpa, wpa2, wpa3, enterprise, unknown.
    QString security = QStringLiteral("unknown");
    // Сеть не передаёт имя в эфир (приватная).
    bool hidden = false;
    // Режим: infra, adhoc или profile (только сохранённый профиль).
    QString mode = QStringLiteral("infra");
    // Имя сетевого адаптера, который увидел сеть.
    QString adapter;
};

// Сохранённый пароль Wi‑Fi профиля на этом компьютере.
struct WifiCredential {
    // Имя сети из профиля.
    QString ssid;
    // Пароль в открытом виде; пусто, если система его не отдала.
    QString password;
    // Причина, по которой пароль недоступен (или пусто).
    QString error;
};

// Одно найденное Bluetooth-устройство.
struct BluetoothDevice {
    // Имя устройства (может быть пустым).
    QString name;
    // Аппаратный адрес.
    QString address;
    // Класс устройства: computer, phone, lan, audio, peripheral,
    // imaging, wearable, toy, health, other.
    QString deviceClass = QStringLiteral("other");
    // Уровень сигнала; 0, если API его не сообщил.
    int rssi = 0;
    // Устройство уже спарено с этой машиной.
    bool paired = false;
    // Устройство сейчас подключено.
    bool connected = false;
    // Откуда взята запись: inquiry или paired.
    QString source;
};

// Ищет Wi-Fi сети. includeHidden — показывать скрытые (приватные) сети,
// refresh — перед чтением кэша запросить свежее сканирование адаптеров.
// Текст ошибки (если есть) пишется в error.
QVector<WifiNetwork> scanWifi(bool includeHidden, bool refresh, QString* error = nullptr);

// Читает пароли только из сохранённых профилей этого компьютера.
// Для открытого вида ключа нужны права администратора.
QVector<WifiCredential> savedWifiCredentials(QString* error = nullptr);

// Ищет рядом Bluetooth-устройства и добавляет уже спаренные.
// Текст ошибки (если есть) пишется в error.
QVector<BluetoothDevice> scanBluetooth(QString* error = nullptr);

// Поддерживается ли сканирование на этой системе.
bool isAvailable();

// На этом пространство имён заканчивается.
} // namespace pt::wireless
