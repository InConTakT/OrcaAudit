// Защищаем файл от повторного подключения.
#pragma once

// Подключаем базовый класс объектов Qt.
#include <QObject>
// Подключаем строку.
#include <QString>
// Подключаем список.
#include <QVector>
// Подключаем функцию для правила проверки.
#include <functional>
// Подключаем перенос значений.
#include <utility>
// Подключаем список находок.
#include <vector>

// Подключаем интерфейс проверки.
#include "checkplugin.h"
// Подключаем описание загруженного плагина.
#include "plugins.h"

// Встроенные проверки: живут внутри программы, но используют тот же интерфейс,
// что и плагины из DLL. Благодаря этому они видны в разделе «Плагины» и
// запускаются общей кнопкой «Применить к скану».
namespace pt::builtin {

// Одна встроенная проверка: идентификатор, название и функция с находками.
class BuiltinPlugin final : public QObject, public CheckPluginInterface {
    Q_OBJECT
    Q_INTERFACES(CheckPluginInterface)
public:
    // Тип функции проверки.
    using CheckFn = std::function<std::vector<pt::Finding>(const pt::ScanResult&)>;

    // Создаём проверку с готовой функцией.
    BuiltinPlugin(QString id, QString title, CheckFn fn, QObject* parent = nullptr)
        : QObject(parent), id_(std::move(id)), title_(std::move(title)), fn_(std::move(fn)) {}

    // Возвращаем устойчивый идентификатор проверки.
    QString id() const override { return id_; }
    // Возвращаем название для списка плагинов.
    QString title() const override { return title_; }
    // Выполняем проверку.
    std::vector<pt::Finding> check(const pt::ScanResult& scan) override { return fn_(scan); }

private:
    // Храним идентификатор.
    QString id_;
    // Храним название.
    QString title_;
    // Храним функцию проверки.
    CheckFn fn_;
};

// Создаём все встроенные проверки.
QVector<pt::plugins::Loaded> all();

// На этом группа заканчивается.
} // namespace pt::builtin
