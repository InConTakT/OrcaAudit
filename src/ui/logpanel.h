// Подключаем этот файл только один раз.
#pragma once

// Подключаем поле для вывода текста.
#include <QPlainTextEdit>
// Подключаем тип списка.
#include <QVector>
// Подключаем основной класс Qt.
#include <QWidget>

// Подключаем маленькие подсказки языка.
#include <utility>

// Объявляем переключатель.
class QCheckBox;
// Объявляем поле ввода.
class QLineEdit;
// Объявляем кнопку.
class QPushButton;

// Начинаем пространство имён интерфейса.
namespace ui {

// Описываем LogPanel: что в нём лежит и что он делает.
class LogPanel : public QWidget {
    // Включаем обработку сообщений в этом классе.
    Q_OBJECT
// Открываем общую часть класса.
// Дальше идут члены этого класса.
public:
// Функция LogPanel: выполняет свою часть работы.
    explicit LogPanel(QWidget* parent = nullptr);
    // Запоминаем текущий контекст записей.
    void setContext(const QString& context);

// Открываем функции для добавления записей.
// Сигналы класса.
signals:
    // Просим скрыть панель журнала.
    void closeRequested();
    // Просим открепить журнал в отдельное окно.
    void floatRequested();
// Открываем функции для добавления записей.
public slots:
    // Добавляем новую запись в журнал.
    void append(int level, const QString& text);

// Открываем скрытые функции панели.
private slots:
    // Показываем записи с учётом фильтра.
    void refresh();
    // Очищаем журнал.
    void clear();
    // Сохраняем журнал в файлы.
    void save();

// Открываем скрытую часть класса.
// Дальше идут члены этого класса.
private:
// Описываем Entry: что в нём лежит и что он делает.
    struct Entry { int level; QString time; QString iso; QString context; QString text; };
    // Храним текущий контекст.
    QString context_;
    // Храним все записи.
    QVector<Entry> entries_;
    // Храним поле вывода журнала.
    QPlainTextEdit* view_ = nullptr;
    // Храним поле фильтра.
    QLineEdit* filter_ = nullptr;
    // Храним переключатели для разных видов записей.
    QCheckBox* show_[4]{};
    // Храним кнопку автопрокрутки.
    QPushButton* autoscroll_ = nullptr;
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace ui