// Говорим компилятору: включать этот файл только один раз.
#pragma once

// Подключаем типы с точным размером.
#include <cstdint>
// Подключаем работу со строками.
#include <string>
// Подключаем работу со списками.
#include <vector>

// Открываем наше пространство имён pt.
namespace pt {

// Открываем пространство имён с ограничениями.
namespace limits {
// Записываем, сколько HTTP-запросов можно сделать за один проход.
constexpr int kMaxHttpProbesPerScan = 8;
// Записываем, сколько адресов можно взять из одной цели.
constexpr size_t kMaxHostsPerTarget = 4096;
// Записываем порог, при котором порт проверяем ещё раз.
constexpr size_t kConfirmPortThreshold = 20000;
// На этом группа заканчивается.
} // namespace limits

// Описываем Severity: что в нём лежит и что он делает.
enum class Severity { Info, Low, Medium, High, Critical };

// Описываем PortState: что в нём лежит и что он делает.
enum class PortState { Open, Closed, Filtered, OpenFiltered, Unknown };

// Описываем HostResult: что в нём лежит и что он делает.
struct HostResult {
    // Записываем адрес хоста.
    std::string host;
    // Помечаем, отвечает ли хост.
    bool alive = false;
    // Записываем время жизни пакета.
    int ttl = 0;
    // Записываем предполагаемую систему.
    std::string os;
// На этом описание заканчивается.
};

// Описываем PortResult: что в нём лежит и что он делает.
struct PortResult {
    // Записываем адрес хоста.
    std::string host;
    // Записываем номер порта.
    uint16_t port = 0;
    // Записываем имя протокола.
    std::string protocol = "tcp";
    // Записываем состояние порта.
    PortState state = PortState::Unknown;
    // Записываем имя сервиса.
    std::string service;
    // Записываем версию сервиса.
    std::string version;
    // Записываем приветствие сервиса.
    std::string banner;
// На этом описание заканчивается.
};

// Описываем Finding: что в нём лежит и что он делает.
struct Finding {
    // Записываем важность находки.
    Severity severity = Severity::Info;
    // Записываем короткий номер находки.
    std::string id;
    // Записываем название находки.
    std::string title;
    // Записываем адрес хоста.
    std::string host;
    // Записываем доказательство.
    std::string evidence;
    // Записываем совет, как исправить.
    std::string recommendation;
// На этом описание заканчивается.
};

// Описываем ScanOptions: что в нём лежит и что он делает.
struct ScanOptions {
    // Записываем список целей.
    std::vector<std::string> targets;
    // Записываем список портов.
    std::vector<uint16_t> ports;
    // Записываем время ожидания ответа.
    int timeoutMs = 800;
    // Записываем число одновременных проверок.
    int concurrency = 64;
    // Помечаем, нужно ли сначала проверять ответ ICMP.
    bool pingFirst = true;
    // Помечаем, нужно ли сканировать SYN-пакетами.
    bool synScan = false;
    // Помечаем, нужно ли сканировать UDP.
    bool udpScan = false;
    // Помечаем, нужно ли смотреть сервисы.
    bool serviceScan = true;
    // Помечаем, нужно ли определять систему.
    bool osDetect = true;
    // Помечаем, нужно ли запускать проверки.
    bool checks = true;
    // Безопасный режим: только TCP connect / ICMP, без зондирования сервисов
    // (баннеры, HTTP-запросы, FTP/Redis/Memcached-проверки).
    // Помечаем безопасный режим без лишних запросов.
    bool safeMode = false;
    // Записываем адреса, которые нужно пропустить.
    std::string exclude;
// На этом описание заканчивается.
};

// Описываем ScanResult: что в нём лежит и что он делает.
struct ScanResult {
    // Записываем номер запуска.
    std::string id;          // стабильный идентификатор запуска
    // Записываем время начала.
    std::string startedAt;   // ISO 8601 UTC
    // Записываем время окончания.
    std::string finishedAt;  // ISO 8601 UTC
    // Собираем результаты по хостам.
    std::vector<HostResult> hosts;
    // Собираем результаты по портам.
    std::vector<PortResult> ports;
    // Собираем все находки.
    std::vector<Finding> findings;
// На этом описание заканчивается.
};

// Запоминаем значение «severityName».
const char* severityName(Severity s);   // для UI
// Запоминаем значение «severityCode».
const char* severityCode(Severity s);   // стабильный机器-readable код для JSON
// Запоминаем значение «stateName».
const char* stateName(PortState s);

// Сумма весов находок без ограничения (для диагностики и отчётов).
// Складываем веса всех находок без ограничения.
int riskRawScore(const ScanResult& r);
// Сводная оценка риска 0..100 и её текстовый уровень.
// Нелинейное отображение raw -> score: три Critical больше не схлопываются в 100.
int riskScore(const ScanResult& r);
// Запоминаем значение «riskLevel».
const char* riskLevel(int score);

// На этом группа заканчивается.
} // namespace pt