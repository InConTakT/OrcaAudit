// Говорим, что этот файл подключается только один раз.
#pragma once

// Подключаем базовый класс объекта.
#include <QObject>
// Подключаем работу со строками.
#include <QString>
// Подключаем поддержку плагинов.
#include <QtPlugin>

// Подключаем список находок.
#include <vector>

// Подключаем интерфейс проверки из ядра.
#include "core/checkplugin.h"

// Учебный плагин: пример реализации интерфейса CheckPluginInterface.
// Объявляем класс плагина на основе объекта и интерфейса проверки.
class ExamplePlugin : public QObject, public CheckPluginInterface {
    // Помечаем класс для обработки инструментом moc.
    Q_OBJECT
    // ИД обязан совпадать с Q_DECLARE_INTERFACE в checkplugin.h.
    // Задаём постоянный идентификатор плагина.
    Q_PLUGIN_METADATA(IID "com.orcaaudit.CheckPlugin/1.0")
    // Без Q_INTERFACES moc не сгенерирует приведение через qt_metacast().
    // Указываем, какой интерфейс реализует плагин.
    Q_INTERFACES(CheckPluginInterface)

    // Открываем доступ к членам класса снаружи.
// Дальше идут члены этого класса.
public:
    // Объявляем конструктор плагина.
    explicit ExamplePlugin(QObject* parent = nullptr);

    // Объявляем метод, который вернёт идентификатор.
    QString id() const override;
    // Объявляем метод, который вернёт название.
    QString title() const override;
    // Объявляем метод проверки результатов сканирования.
    std::vector<pt::Finding> check(const pt::ScanResult& scan) override;
// На этом описание заканчивается.
};