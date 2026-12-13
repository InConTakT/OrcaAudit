// Подключаем класс приложения.
#include <QApplication>
// Подключаем действие меню.
#include <QAction>
// Подключаем работу с иконкой.
#include <QIcon>
// Подключаем меню.
#include <QMenu>
// Подключаем окна сообщений.
#include <QMessageBox>
// Подключаем регистрацию типов.
#include <QMetaType>
// Подключаем иконку в системном лотке.
#include <QSystemTrayIcon>

// Подключаем тип списка.
#include <vector>

// Подключаем сетевые функции.
#include "core/net.h"
// Подключаем общие типы проекта.
#include "core/types.h"
// Подключаем главное окно.
#include "ui/mainwindow.h"
// Подключаем оформление.
#include "ui/theme.h"

// Начинаем работу приложения.
int main(int argc, char* argv[]) {
// Запоминаем значение «app».
    QApplication app(argc, argv);
    // Задаём имя программы: от него зависят папка настроек и подпись в системе.
    QApplication::setApplicationName("OrcaAudit");
    QApplication::setOrganizationName("OrcaAudit");
    QApplication::setApplicationVersion("1.0");
#ifdef Q_OS_LINUX
    // Связываем окно с ярлыком orcaaudit.desktop: так система берёт нужную иконку.
    QApplication::setDesktopFileName(QStringLiteral("orcaaudit"));
#endif
    // Задаём стиль оформления.
    QApplication::setStyle("Fusion");
    // Устанавливаем иконку окна.
    app.setWindowIcon(QIcon(":/icon.png"));
    // Применяем таблицу стилей.
    qApp->setStyleSheet(ui::theme::styleSheet());

    // Регистрируем тип настроек сканирования.
    qRegisterMetaType<pt::ScanOptions>("pt::ScanOptions");
    // Регистрируем тип результата сканирования.
    qRegisterMetaType<pt::ScanResult>("pt::ScanResult");
    // Регистрируем тип списка находок.
    qRegisterMetaType<std::vector<pt::Finding>>("std::vector<pt::Finding>");

    // Проверяем, что сеть готова к работе.
    if (!pt::net::init()) {
        // Показываем сообщение об ошибке.
        QMessageBox::critical(nullptr, "OrcaAudit", "Не удалось инициализировать сетевой стек");
        // Завершаем работу с ошибкой.
        return 1;
// На этом блок заканчивается.
    }

// Запоминаем значение «window».
    ui::MainWindow window;
    // Показываем окно на экране.
    window.show();

    // Иконка в системном лотке: та же, что в папках и на панели задач.
    QSystemTrayIcon tray(QIcon(":/icon.png"), &app);
    tray.setToolTip("OrcaAudit");
    auto* trayMenu = new QMenu(&window);
    auto* showAction = trayMenu->addAction(QObject::tr("Показать окно"));
    QObject::connect(showAction, &QAction::triggered, &window, [&window] {
        window.showNormal();
        window.raise();
        window.activateWindow();
    });
    auto* quitAction = trayMenu->addAction(QObject::tr("Выход"));
    QObject::connect(quitAction, &QAction::triggered, &app, &QApplication::quit);
    tray.setContextMenu(trayMenu);
    QObject::connect(&tray, &QSystemTrayIcon::activated, &window,
                     [&window](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            window.showNormal();
            window.raise();
            window.activateWindow();
        }
    });
    tray.show();

    // Запускаем обработку событий.
    int rc = app.exec();
    // Освобождаем сетевые ресурсы.
    pt::net::cleanup();
// Возвращаем результат тому, кто вызвал функцию.
    return rc;
// На этом блок заканчивается.
}