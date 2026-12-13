// Защищаем файл от повторного подключения.
#pragma once

// Подключаем базовый класс объектов Qt.
#include <QObject>
// Подключаем тип, следящий за временем жизни объекта.
#include <QPointer>
// Подключаем тип строки.
#include <QString>
// Подключаем тип списка строк.
#include <QStringList>
// Подключаем тип списка.
#include <QVector>

// Подключаем тип списка из standard library.
#include <vector>

// Подключаем интерфейс проверки.
#include "checkplugin.h"
// Подключаем общие типы проекта.
#include "types.h"

// Открываем пространство имён плагинов.
namespace pt::plugins {

// Сведения об одном плагине: валиден он или нет, и почему.
struct Loaded {
    // Сохраняем путь к файлу плагина.
    QString path;                            // путь к файлу плагина
    // Сохраняем описание ошибки.
    QString error;                           // описание ошибки на русском (пусто при успехе)
    // Следим за временем жизни объекта плагина.
    QPointer<QObject> object;                // отслеживает время жизни экземпляра из QPluginLoader
    // Храним интерфейс проверки.
    CheckPluginInterface* iface = nullptr;   // приведённый интерфейс (nullptr, если несовместим)
    // Включён ли плагин: выключенные проверки пропускаются при запуске.
    bool enabled = true;

    // Проверяем, можно ли использовать плагин.
    bool valid() const { return iface != nullptr; }
// На этом описание заканчивается.
};

// Загружает плагины из каталога; ошибки дублируются в errors, если указатель задан.
// Загружаем все плагины из каталога.
QVector<Loaded> loadAll(const QString& dir, QStringList* errors = nullptr);

// Возвращает встроенные проверки: они работают через тот же интерфейс, что и DLL.
QVector<Loaded> builtinAll();

// Последовательно выполняет все валидные плагины и собирает их находки вместе.
// Запускаем все подходящие плагины.
std::vector<pt::Finding> runAll(const QVector<Loaded>& plugins, const pt::ScanResult& scan);

// На этом группа заканчивается.
} // namespace pt::plugins