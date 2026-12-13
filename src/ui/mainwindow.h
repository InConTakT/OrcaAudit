// Подключаем этот файл только один раз.
#pragma once

// Берём готовый код из другого файла.
#include <QHash>
// Берём готовый код из другого файла.
#include <QMainWindow>
#include <QVector>

// Берём готовый код из другого файла.
#include "core/storage.h"
// Берём готовый код из другого файла.
#include "core/types.h"
// Берём готовый код из другого файла.
#include "scanworker.h"
// Берём готовый код из другого файла.
#include "tabs.h"

// Описываем QDockWidget: что в нём лежит и что он делает.
class QDockWidget;
// Описываем QFrame: что в нём лежит и что он делает.
class QFrame;
// Описываем QLabel: что в нём лежит и что он делает.
class QLabel;
// Описываем QListWidget: что в нём лежит и что он делает.
class QListWidget;
// Описываем QPushButton: что в нём лежит и что он делает.
class QPushButton;
// Описываем QStackedWidget: что в нём лежит и что он делает.
class QStackedWidget;
// Описываем QThread: что в нём лежит и что он делает.
class QThread;
// Описываем QToolButton: что в нём лежит и что он делает.
class QToolButton;
// Описываем QTranslator: что в нём лежит и что он делает.
class QTranslator;

// Собираем этот код в одну группу.
namespace ui {

// Описываем LogPanel: что в нём лежит и что он делает.
class LogPanel;

// Описываем MainWindow: что в нём лежит и что он делает.
class MainWindow : public QMainWindow {
// Включаем для класса работу с событиями.
    Q_OBJECT
// Дальше идут члены этого класса.
public:
// Функция MainWindow: выполняет свою часть работы.
    explicit MainWindow(QWidget* parent = nullptr);
// Функция MainWindow: выполняет свою часть работы.
    ~MainWindow() override;

// Дальше идут члены этого класса.
signals:
// Запоминаем значение «startWorker».
    void startWorker(const pt::ScanOptions& options);

// Делаем следующую маленькую часть работы.
private slots:
// Запоминаем значение «onScanFinished».
    void onScanFinished(const pt::ScanResult& result);
// Запоминаем значение «onWorkerLog».
    void onWorkerLog(int level, const QString& text);
// Запоминаем значение «onLog».
    void onLog(int level, const QString& text);
// Запоминаем значение «exportReport».
    void exportReport();
// Запоминаем значение «showHistory».
    void showHistory();
// Запоминаем значение «about».
    void about();
// Запоминаем значение «switchLanguage».
    void switchLanguage(bool english);
// Запоминаем значение «showSettings».
    void showSettings();
// Запоминаем значение «mergeFindings».
    void mergeFindings(const std::vector<pt::Finding>& findings);

// Дальше идут члены этого класса.
private:
    // Обновляем хлебные крошки в шапке при смене раздела.
    void updateBreadcrumb(int page);
    // Показываем нужную страницу и отмечаем её кнопку в навигации.
    void setNavCurrent(int page);
    // Воркер один: скан запускается из единого раздела. Повторный запуск
    // во время скана отклоняется.
    void beginScan(const pt::ScanOptions& options);
// Запоминаем значение «cancelScan».
    void cancelScan();

// Кнопки верхней навигации: по одной на каждый раздел.
    QVector<QToolButton*> navButtons_;
// Запоминаем значение «pages_».
    QStackedWidget* pages_ = nullptr;
// Запоминаем значение «dashboard_».
    DashboardTab* dashboard_ = nullptr;
// Запоминаем значение «scanTab_».
    ScanTab* scanTab_ = nullptr;        // «Сканирование»: своя или удалённая система
// Запоминаем значение «scanning_».
    bool scanning_ = false;
// Запоминаем значение «webTab_».
    WebTab* webTab_ = nullptr;
// Сканер Wi-Fi и Bluetooth.
    WirelessTab* wirelessTab_ = nullptr;
// Запоминаем значение «findingsTab_».
    FindingsTab* findingsTab_ = nullptr;
// Запоминаем значение «protocolTab_».
    ProtocolTab* protocolTab_ = nullptr;
// Запоминаем значение «labTab_».
    LabTab* labTab_ = nullptr;
// Запоминаем значение «rulesTab_».
    RulesTab* rulesTab_ = nullptr;
// Запоминаем значение «pluginTab_».
    PluginTab* pluginTab_ = nullptr;
// Запоминаем значение «log_».
    LogPanel* log_ = nullptr;
// Запоминаем значение «logDock_».
    QDockWidget* logDock_ = nullptr;
// Запоминаем значение «statusLabel_».
    QLabel* statusLabel_ = nullptr;
// Хлебные крошки в шапке и соответствие страницы пути раздела.
    QLabel* breadcrumb_ = nullptr;
    QHash<int, QString> breadcrumbByPage_;
// Запоминаем значение «statusLogBtn_».
    QPushButton* statusLogBtn_ = nullptr;
// Делаем следующую маленькую часть работы.
// Делаем следующую маленькую часть работы.
    QHash<QString, int> pageByLabel_; // название раздела модели -> индекс страницы
// Запоминаем значение «workerThread_».
    QThread* workerThread_ = nullptr;
// Запоминаем значение «worker_».
    ScanWorker* worker_ = nullptr;
// Запоминаем значение «storage_».
    pt::storage::Storage* storage_ = nullptr;
// Запоминаем значение «translator_».
    QTranslator* translator_ = nullptr;
// Запоминаем значение «result_».
    pt::ScanResult result_;
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace ui