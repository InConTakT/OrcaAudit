// Подключаем объявления заданий.
#include "labs.h"

// Подключаем тип строки из standard library.
#include <string>

// Открываем пространство имён учебных заданий.
namespace pt::labs {

// Собираем список всех заданий.
QVector<Lab> all() {
    // Готовим список заданий.
    QVector<Lab> catalogue;
    // Готовим место для шести заданий.
    catalogue.reserve(6);

    // Начинаем описание первого задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("FTP-ANON");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Анонимный FTP-доступ");
        // Задаём текст задания.
        lab.task = QStringLiteral("Обнаружьте FTP-сервер, который допускает вход без пароля.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Проверьте порт 21/tcp и баннер сервера: в результатах должна появиться находка FTP-ANON.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Анонимный вход часто открывает доступ к конфиденциальным файлам. Задание выполнено, когда скан зафиксировал finding FTP-ANON.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }
    // Начинаем описание второго задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("WEB-OLD");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Устаревший веб-сервер");
        // Задаём текст задания.
        lab.task = QStringLiteral("Найдите веб-сервер с устаревшей версией в баннере.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Смотрите порты 80/tcp и 8080/tcp и поле version в результатах сканирования.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Устаревшие сборки веб-серверов содержат известные уязвимости. Ищите находку WEB-OLD.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }
    // Начинаем описание третьего задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("SSH-OLD");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Устаревшая версия OpenSSH");
        // Задаём текст задания.
        lab.task = QStringLiteral("Выявите SSH-сервер с устаревшей версией OpenSSH.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Проверьте баннер, который сервер отдаёт на порту 22/tcp.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Старые версии OpenSSH подвержены известным атакам. Задание считается выполненным при finding SSH-OLD.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }
    // Начинаем описание четвёртого задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("REDIS-NOAUTH");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Redis без аутентификации");
        // Задаём текст задания.
        lab.task = QStringLiteral("Обнаружьте экземпляр Redis, доступный без пароля.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Проверьте порт 6379/tcp и ответ сервера на команду INFO.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Открытый Redis позволяет читать и изменять данные. Ищите находку REDIS-NOAUTH.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }
    // Начинаем описание пятого задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("WEB-HSTS");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Отсутствует HSTS");
        // Задаём текст задания.
        lab.task = QStringLiteral("Найдите HTTPS-сайт, который не возвращает заголовок Strict-Transport-Security.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Проверьте ответ сервера на порту 443/tcp и наличие заголовка Strict-Transport-Security.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Без HSTS браузер может установить незашифрованное соединение. Требуется finding WEB-HSTS.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }
    // Начинаем описание шестого задания.
    {
        // Готовим новое задание.
        Lab lab;
        // Задаём номер задания.
        lab.id = QStringLiteral("SMB-OPEN");
        // Привязываем задание к находке.
        lab.findingId = lab.id;
        // Задаём название задания.
        lab.title = QStringLiteral("Открытый SMB");
        // Задаём текст задания.
        lab.task = QStringLiteral("Обнаружьте хост с доступным сервисом SMB.");
        // Задаём подсказку.
        lab.hint = QStringLiteral("Проверьте порт 445/tcp и баннер сервиса.");
        // Задаём описание задания.
        lab.description = QStringLiteral("Открытый SMB может раскрывать список общих ресурсов. Ищите finding SMB-OPEN.");
        // Добавляем задание в список.
        catalogue.push_back(lab);
// На этом блок заканчивается.
    }

// Возвращаем результат тому, кто вызвал функцию.
    return catalogue;
// На этом блок заканчивается.
}

// Проверяем задание по результатам скана.
Result evaluate(const Lab& lab, const pt::ScanResult& scan) {
    // Готовим результат проверки.
    Result result;
    // Сравнение идентификаторов намеренно регистрочувствительное.
    // Готовим номер находки для сравнения.
    const std::string target = lab.findingId.toStdString();
// Функция for: выполняет свою часть работы.
    for (const pt::Finding& finding : scan.findings) {
        // Проверяем, совпадает ли номер находки.
        if (finding.id == target) {
            // Отмечаем задание как выполненное.
            result.done = true;
            // Сохраняем сообщение об успехе.
            result.message = QStringLiteral("Задание выполнено: Finding найдена");
// Возвращаем результат тому, кто вызвал функцию.
            return result;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
    // Сохраняем сообщение о невыполненном задании.
    result.message = QStringLiteral("Пока не найдено: %1")
// Делаем следующую маленькую часть работы.
                         .arg(lab.findingId.isEmpty() ? lab.id : lab.findingId);
// Возвращаем результат тому, кто вызвал функцию.
    return result;
// На этом блок заканчивается.
}

// Считаем выполненные задания.
int completedCount(const QVector<Lab>& labs, const pt::ScanResult& scan) {
    // Начинаем с нуля.
    int done = 0;
// Функция for: выполняет свою часть работы.
    for (const Lab& lab : labs) {
        // Увеличиваем счётчик для выполненного задания.
        if (evaluate(lab, scan).done) ++done;
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return done;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::labs