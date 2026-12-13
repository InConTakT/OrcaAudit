// Подключаем описание вспомогательного класса.
#include "scanworker.h"
// Подключаем функцию проверки сети.
#include "core/scanner.h"
// Подключаем набор подсказок.
#include "core/utils.h"

// Начинаем пространство имён интерфейса.
namespace ui {

// Вызываем ScanWorker::ScanWorker — делаем нужное действие.
ScanWorker::ScanWorker(QObject* parent) : QObject(parent) {}

// Запоминаем, что проверку нужно остановить.
void ScanWorker::cancel() { cancelled_ = true; }

// Выполняем проверку в фоне.
void ScanWorker::start(const pt::ScanOptions& opt) {
    // Сбрасываем признак остановки.
    cancelled_ = false;
    // Готовим функцию для сообщений журнала.
    pt::scan::LogFn log = [this](const std::string& text) {
        // Переводим сообщение в строку Qt.
        QString q = QString::fromStdString(text);
        // По умолчанию сообщение обычное.
        int level = 0;
        // Приводим текст к нижнему регистру.
        std::string low = pt::toLower(text);
        // Помечаем найденную уязвимость.
        if (low.find("уязвим") != std::string::npos || low.find("vuln") != std::string::npos) level = 2;
        // Помечаем удачное действие.
        else if (low.find("[+]") != std::string::npos) level = 1;
        // Помечаем предупреждение.
        else if (low.find("[!]") != std::string::npos) level = 3;
        // Отправляем сообщение в окно.
        emit logMessage(level, q);
// На этом описание заканчивается.
    };
    // Готовим функцию для сообщений о ходе работы.
    pt::scan::ProgressFn onProgress = [this](int v) { emit progress(v); };
    // Готовим функцию, которая проверяет, не пора ли остановиться.
    pt::scan::CancelFn cancelled = [this] { return cancelled_.load(); };
    // Получаем результат проверки.
    pt::ScanResult result = pt::scan::run(opt, log, onProgress, cancelled);
    // Сообщаем готовый результат.
    emit finished(result);
// На этом блок заканчивается.
}
// На этом функция заканчивается.

// На этом группа заканчивается.
} // namespace ui