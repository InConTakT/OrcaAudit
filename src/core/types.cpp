// Подключаем описания наших типов.
#include "types.h"

// Подключаем математические функции: exp() и ceil().
#include <cmath>

// Разрешаем писать string, vector и другие имена без префикса std::.
using namespace std;

// Открываем наше пространство имён.
namespace pt {

// Возвращаем название важности для показа человеку.
const char* severityName(Severity level) {
    // Смотрим, какая важность пришла.
    switch (level) {
    // Информация — самый слабый уровень.
    case Severity::Info: return "Инфо";
    // Низкий уровень.
    case Severity::Low: return "Низкий";
    // Средний уровень.
    case Severity::Medium: return "Средний";
    // Высокий уровень.
    case Severity::High: return "Высокий";
    // Самый опасный уровень.
    case Severity::Critical: return "Критический";
    // На всякий случай ничего не забыли — вернём запасной текст.
    default: return "INFO";
    }
}

// Возвращаем короткий код важности для JSON и отчётов.
const char* severityCode(Severity level) {
    // Смотрим, какая важность пришла.
    switch (level) {
    // Критический код.
    case Severity::Critical: return "critical";
    // Высокий код.
    case Severity::High: return "high";
    // Средний код.
    case Severity::Medium: return "medium";
    // Низкий код.
    case Severity::Low: return "low";
    // Информационный код.
    case Severity::Info: return "info";
    // Запасной вариант на случай неизвестного значения.
    default: return "info";
    }
}

// Возвращаем название состояния порта.
const char* stateName(PortState state) {
    // Смотрим, какое состояние пришло.
    switch (state) {
    // Порт отвечает.
    case PortState::Open: return "open";
    // Порт явно закрыт.
    case PortState::Closed: return "closed";
    // Ответа нет, порт отфильтрован.
    case PortState::Filtered: return "filtered";
    // Не понятно: открыт или отфильтрован.
    case PortState::OpenFiltered: return "open|filtered";
    // Состояние определить не удалось.
    case PortState::Unknown: return "unknown";
    // Запасной вариант.
    default: return "unknown";
    }
}

// Считаем простую сумму баллов за все находки.
int riskRawScore(const ScanResult& result) {
    // Начинаем с нуля.
    int sum = 0;
    // Проходим по всем находкам сканирования.
    for (const Finding& f : result.findings) {
        // Каждая важность добавляет своё число баллов.
        switch (f.severity) {
        // Критическая находка даёт сорок баллов.
        case Severity::Critical: sum += 40; break;
        // Высокая даёт двадцать.
        case Severity::High: sum += 20; break;
        // Средняя даёт восемь.
        case Severity::Medium: sum += 8; break;
        // Низкая даёт три.
        case Severity::Low: sum += 3; break;
        // Информация баллов не добавляет.
        case Severity::Info: break;
        }
    }
    // Отдаём получившуюся сумму.
    return sum;
}

// Переводим сумму баллов в оценку от нуля до ста.
int riskScore(const ScanResult& result) {
    // Сначала получаем сумму баллов.
    int raw = riskRawScore(result);
    // Если находок нет, оценка равна нулю.
    if (raw <= 0) return 0;
    // Используем плавную кривую: одна критическая находка даёт около 49 баллов,
    // две — около 74, три — около 86. Так оценки не слипаются на ста.
    double value = 100.0 * (1.0 - exp(-static_cast<double>(raw) / 60.0));
    // Округляем вверх, но не даём числу выйти за сто.
    int score = static_cast<int>(ceil(value - 1e-9));
    // Защищаемся от округления выше ста.
    if (score > 100) score = 100;
    // Возвращаем готовую оценку.
    return score;
}

// Даём текстовый уровень по числовой оценке.
const char* riskLevel(int score) {
    // Очень высокая оценка — критический уровень.
    if (score >= 75) return "критический";
    // От сорока — высокий уровень.
    if (score >= 40) return "высокий";
    // От пятнадцати — средний уровень.
    if (score >= 15) return "средний";
    // Любая положительная оценка — низкий уровень.
    if (score > 0) return "низкий";
    // Нуль означает, что данных нет.
    return "нет данных";
}

// Закрываем наше пространство имён.
} // namespace pt
