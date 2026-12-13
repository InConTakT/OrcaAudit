// Подключаем этот файл только один раз.
#pragma once

// Подключаем тип строки.
#include <QString>

// Описываем классы, которые используются по указателю.
class QFrame;
class QLabel;
class QRect;
class QWidget;

// Начинаем пространство имён оформления.
namespace ui::theme {

// Запоминаем значение «styleSheet».
QString styleSheet();
// Запоминаем значение «colorAccent».
const char* colorAccent();
// Запоминаем значение «colorDanger».
const char* colorDanger();
// Запоминаем значение «colorSuccess».
const char* colorSuccess();
// Запоминаем значение «colorWarn».
const char* colorWarn();

// На этом группа заканчивается.
} // namespace ui::theme

// Небольшие анимации интерфейса: плавный вход страниц, пульсация индикаторов,
// счётчики и скользящая метка навигации. Все анимации самос удаляются.
namespace ui::motion {

// Плавно проявляем виджет; dx — небольшой сдвиг по горизонтали.
void fadeIn(QWidget* widget, int duration = 240, int dx = 0);
// Пульсируем прозрачностью, чтобы показать активный процесс.
void pulse(QWidget* widget, int duration = 1100);
// Останавливаем пульсацию.
void stopPulse(QWidget* widget);
// Плавно двигаем метку навигации к новой области.
void moveMarker(QFrame* marker, const QRect& rect, int duration = 260);
// Считаем число в надписи от текущего значения до нового.
void countTo(QLabel* label, int value, const QString& suffix = QString());

// На этом группа заканчивается.
} // namespace ui::motion