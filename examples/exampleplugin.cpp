// Подключаем заголовок этого плагина.
#include "exampleplugin.h"

// Подключаем алгоритм поиска по условию.
#include <algorithm>
// Подключаем работу со строками.
#include <string>
// Подключаем перенос значений.
#include <utility>

// Вызываем ExamplePlugin::ExamplePlugin — делаем нужное действие.
ExamplePlugin::ExamplePlugin(QObject* parent) : QObject(parent) {}

// Делаем следующую маленькую часть работы.
QString ExamplePlugin::id() const {
// Возвращаем результат тому, кто вызвал функцию.
    return QStringLiteral("EXAMPLE-PLUGIN");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
QString ExamplePlugin::title() const {
// Возвращаем результат тому, кто вызвал функцию.
    return QStringLiteral("Пример: открытый порт 1337");
// На этом блок заканчивается.
}

// Проверяем результаты сканирования и готовим находки.
std::vector<pt::Finding> ExamplePlugin::check(const pt::ScanResult& scan) {
    // Хост берём от первого открытого порта; если открытых нет — "unknown".
    // Пока считаем, что хост неизвестен.
    std::string host = "unknown";
// Функция for: выполняет свою часть работы.
    for (const pt::PortResult& port : scan.ports) {
        // Проверяем, открыт ли текущий порт.
        if (port.state == pt::PortState::Open) {
            // Запоминаем адрес хоста.
            host = port.host;
            // Останавливаем перебор.
            break;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Проверяем, открыт ли порт 1337.
    const bool port1337Open =
        // Ищем подходящий порт среди всех портов.
        std::any_of(scan.ports.begin(), scan.ports.end(), [](const pt::PortResult& port) {
            // Сравниваем состояние и номер порта.
            return port.state == pt::PortState::Open && port.port == 1337;
// На этом запись заканчивается.
        });

    // Готовим новую находку.
    pt::Finding finding;
    // Выбираем важность в зависимости от открытого порта.
    finding.severity = port1337Open ? pt::Severity::Low : pt::Severity::Info;
    // Записываем идентификатор находки.
    finding.id = "EXAMPLE-1337";
    // Записываем название находки.
    finding.title = "Пример: открытый порт 1337";
    // Записываем адрес хоста.
    finding.host = host;
    // Проверяем, найден ли открытый порт.
    if (port1337Open) {
        // Записываем подтверждение для открытого порта.
        finding.evidence = "Обнаружен открытый порт 1337/tcp";
        // Даём совет, что сделать с открытым портом.
        finding.recommendation = "Закрыть порт 1337 или ограничить доступ к сервису фаерволом";
    // Если порт не открыт, заполняем другие поля.
    } else {
        // Записываем подтверждение для закрытого порта.
        finding.evidence = "Открытый порт 1337 не обнаружен";
        // Даём совет проверить порт.
        finding.recommendation = "Проверить, не открыт ли сервис на порту 1337 без необходимости";
// На этом блок заканчивается.
    }

    // Готовим список находок.
    std::vector<pt::Finding> out;
    // Добавляем находку в список.
    out.push_back(std::move(finding));
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}