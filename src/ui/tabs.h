// Подключаем файл только один раз.
#pragma once

// Подключаем тип для набора байтов.
#include <QByteArray>
// Подключаем наблюдатель за фоновой работой.
#include <QFutureWatcher>
// Подключаем словарь.
#include <QHash>
// Подключаем строку.
#include <QString>
// Подключаем список.
#include <QVector>
// Подключаем таблицу для подкласса с подсказкой.
#include <QTableWidget>
// Подключаем окно.
#include <QWidget>

// Подключаем целые числа.
#include <cstdint>

// Подключаем правила проверок.
#include "core/checkrules.h"
// Подключаем работа с сетью.
#include "core/httpclient.h"
// Подключаем лабораторные работы.
#include "core/labs.h"
// Подключаем добавки.
#include "core/plugins.h"
// Подключаем прокси.
#include "core/proxy.h"
// Подключаем трассировку маршрута.
#include "core/traceroute.h"
// Подключаем сканер Wi-Fi и Bluetooth.
#include "core/wireless.h"
// Подключаем общие типы.
#include "core/types.h"
// Подключаем рабочую папку.
#include "core/workspace.h"

// Объявляем класс флажка.
class QCheckBox;
// Объявляем класс выпадающего списка.
class QComboBox;
// Объявляем класс надписи.
class QLabel;
// Объявляем события показа и скрытия виджета.
class QHideEvent;
class QShowEvent;
// Объявляем класс события изменения размера.
class QResizeEvent;
// Объявляем базовый класс событий.
class QEvent;
// Объявляем класс строки ввода.
class QLineEdit;
// Объявляем класс обычного списка.
class QListWidget;
// Объявляем класс поля простого текста.
class QPlainTextEdit;
// Объявляем класс полосы выполнения.
class QProgressBar;
// Объявляем класс кнопки.
class QPushButton;
// Объявляем класс таймера для отложенного разбора JSON.
class QTimer;
// Объявляем класс поля с числом.
class QSpinBox;
// Объявляем класс переключателя страниц.
class QStackedWidget;
// Объявляем класс вкладок.
class QTabWidget;
// Объявляем класс таблицы.
class QTableWidget;
// Объявляем класс дерева.
class QTreeWidget;
// Объявляем класс строки дерева.
class QTreeWidgetItem;
// Объявляем класс большого текстового поля.
class QTextEdit;


// Объявляем пространство имён интерфейса.
namespace ui {

// Значения, которые сохраняются в настройках и подставляются в форму скана.
struct ScanDefaults {
    // Список портов по умолчанию.
    QString ports = QStringLiteral("top100");
    // Время ожидания ответа.
    int timeoutMs = 800;
    // Число потоков.
    int threads = 64;
    // Безопасный режим выключен.
    bool safeMode = false;
// На этом описание заканчивается.
};

// Объявляем экран с простым сигналом.
class SignalWidget : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция SignalWidget: выполняет свою часть работы.
    explicit SignalWidget(QWidget* parent = nullptr);
// Защищённая часть класса.
// Дальше идут члены этого класса.
protected:
    // Рисуем сигнал на экране.
    void paintEvent(QPaintEvent*) override;
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним сдвиг для анимации сигнала.
    double phase_ = 0.0;
// На этом описание заканчивается.
};

// Простая карта маршрута: каждый хоп — узел, между соседями — соединение.
// Объявляем экран с картой маршрута.
class TraceMapWidget : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция TraceMapWidget: выполняет свою часть работы.
    explicit TraceMapWidget(QWidget* parent = nullptr);
    // Показываем на карте найденные узлы.
    void setHops(const QVector<pt::trace::Hop>& hops);
// Защищённая часть класса.
// Дальше идут члены этого класса.
protected:
    // Рисуем карту на экране.
    void paintEvent(QPaintEvent*) override;
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним список узлов маршрута.
    QVector<pt::trace::Hop> hops_;
// На этом описание заканчивается.
};

// Таблица маршрута с подсказкой в пустом состоянии.
// Подсказка живёт внутри viewport(), поэтому шапка колонок всегда видна.
class TraceRouteTable : public QTableWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция TraceRouteTable::TraceRouteTable — делаем нужное действие.
    explicit TraceRouteTable(QWidget* parent = nullptr);
    // Показываем или скрываем подсказку пустого состояния.
    void showEmptyState(bool visible);
    // Добавляем один хоп (используется при потоковой трассировке).
    void appendHop(const pt::trace::Hop& hop);
    // Заменяем все хопы готовым результатом.
    void setHops(const QVector<pt::trace::Hop>& hops);
    // Очищаем таблицу и возвращаем подсказку.
    void clearHops();
    // Возвращаем текущие хопы.
    QVector<pt::trace::Hop> hops() const { return hops_; }
    // Текстовое представление маршрута для кнопки «Копировать».
    QString hopsToText() const;
// Защищённая часть класса.
// Дальше идут члены этого класса.
protected:
    // Держим подсказку в границах области таблицы.
    void resizeEvent(QResizeEvent* event) override;
    // Следим за изменением размера области прокрутки.
    bool eventFilter(QObject* watched, QEvent* event) override;
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Выравниваем подсказку по видимой части таблицы.
    void placeEmptyState();
    // Заполняем строку данными хопа.
    void fillRow(int row, const pt::trace::Hop& hop);
    // Храним хопы для копирования и карты.
    QVector<pt::trace::Hop> hops_;
    // Подсказка в пустом состоянии.
    QWidget* emptyState_ = nullptr;
    // Счётчик поколения: сбрасывает незавершённые анимации строк.
    int generation_ = 0;
// На этом описание заканчивается.
};

// Объявляем экран главной страницы.
class DashboardTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция DashboardTab: выполняет свою часть работы.
    explicit DashboardTab(QWidget* parent = nullptr);
    // Показываем результат сканирования.
    void setResult(const pt::ScanResult& result);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Главное меню сообщает только название раздела; окно само решает,
    // какую страницу показать. Так не нужно дублировать переходы.
    // Сообщаем, какой раздел нужно открыть.
    void openSection(const QString& section);
// Защищённая часть класса.
protected:
    // Запускаем и останавливаем радар при показе и скрытии экрана.
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Надпись с числом найденных машин.
    QLabel* hosts_ = nullptr;
    // Надпись с числом портов.
    QLabel* ports_ = nullptr;
    // Надпись с числом находок.
    QLabel* findings_ = nullptr;
    // Надпись с уровнем риска.
    QLabel* risk_ = nullptr;
    // Надпись с временем работы.
    QLabel* runtime_ = nullptr;
    // Радар делает один проход при открытии экрана и после проверки.
    QWidget* radar_ = nullptr;
    // Полоса уровня риска под KPI.
    QProgressBar* riskBar_ = nullptr;
// На этом описание заканчивается.
};

// Объявляем экран сканирования.
class ScanTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция ScanTab: выполняет свою часть работы.
    explicit ScanTab(QWidget* parent = nullptr);
    // Собираем выбранные настройки сканирования.
    pt::ScanOptions options() const;
    // Показываем результат сканирования.
    void setResult(const pt::ScanResult& result);
    // Показываем, сколько работы уже сделано.
    void setProgress(int value);
    // Показываем, идёт ли сканирование.
    void setRunning(bool running);
// Запоминаем значение «defaults».
    ScanDefaults defaults() const;
    // Запоминаем новые настройки.
    void setDefaults(const ScanDefaults& defaults);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Просим начать сканирование.
    void scanRequested(const pt::ScanOptions& options);
    // Просим остановить сканирование.
    void cancelRequested();
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Начинаем сканирование по нажатию кнопки.
    void onStart();
    // Показываем выбранный шаг мастера.
    void showStep(int step);
    // Переключаем форму между локальными адресами и удалённой целью.
    void updateTargetMode();
    // Перестраиваем таблицу при сортировке.
    void rebuildTable(int sortColumn, Qt::SortOrder order);
    // Обновляем предпросмотр настроек в правой колонке.
    void updatePreview();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Адреса этой машины: петлевой интерфейс и активные адаптеры.
    // Обновляем список адресов этой машины.
    void refreshLocalAddresses();
    // Удалённый режим включается, когда пользователь указал цель.
    bool remoteMode() const;
    // Для удалённой цели запуск разрешён после подтверждения разрешения.
    bool authorized() const;
    // Мастер сканирования: цель → методы → результат.
    // Храним страницы мастера.
    QStackedWidget* wizard_ = nullptr;
    // Кнопка возврата к предыдущему шагу.
    QPushButton* back_ = nullptr;
    // Кнопка перехода к следующему шагу.
    QPushButton* next_ = nullptr;
    // Надпись с номером шага.
    QLabel* stepLabel_ = nullptr;
    // Предпросмотр выбранных настроек и статус готовности.
    QLabel* preview_ = nullptr;
    QPlainTextEdit* previewCommand_ = nullptr;
    QLabel* ready_ = nullptr;
    // Номер текущего шага.
    int step_ = 0;

    // Цель: пустая — эта машина, непустая — удалённая система.
    QLineEdit* target_ = nullptr;
    // Блок с адресами этой машины (скрывается при введённой цели).
    QWidget* localBlock_ = nullptr;
    // Список флажков с адресами этой машины.
    QWidget* localAddresses_ = nullptr;
    // Блок подтверждения разрешения (показывается при введённой цели).
    QWidget* authGroup_ = nullptr;
    // Флажок подтверждения разрешения.
    QCheckBox* authConfirm_ = nullptr;
    // Поле со списком портов.
    QLineEdit* ports_ = nullptr;
    // Поле с исключёнными портами.
    QLineEdit* exclude_ = nullptr;
    // Поле времени ожидания.
    QSpinBox* timeout_ = nullptr;
    // Поле числа потоков.
    QSpinBox* threads_ = nullptr;
    // Флажок проверки доступности.
    QCheckBox* ping_ = nullptr;
    // Флажок сканирования SYN-пакетами.
    QCheckBox* syn_ = nullptr;
    // Флажок сканирования UDP-портов.
    QCheckBox* udp_ = nullptr;
    // Флажок определения служб.
    QCheckBox* service_ = nullptr;
    // Флажок определения системы.
    QCheckBox* os_ = nullptr;
    // Флажок дополнительных проверок.
    QCheckBox* checks_ = nullptr;
    // Флажок безопасного режима.
    QCheckBox* safe_ = nullptr;
    // Таблица с результатом.
    QTableWidget* table_ = nullptr;
    // Поле с подробностями выбранной строки.
    QTextEdit* detail_ = nullptr;
    // Полоса выполнения.
    QProgressBar* progress_ = nullptr;
    // Кнопка запуска.
    QPushButton* start_ = nullptr;
    // Кнопка остановки.
    QPushButton* cancel_ = nullptr;
    // Признак работающего сканирования.
    bool running_ = false;
    // Строки результата.
    std::vector<pt::PortResult> resultRows_;
    // Защита от повторной сортировки.
    bool sortGuard_ = false;
    // Столбец сортировки.
    int sortColumn_ = 0;
    // Порядок сортировки.
    Qt::SortOrder sortOrder_ = Qt::AscendingOrder;
// На этом описание заканчивается.
};

// Объявляем экран для работы с сетью.
class WebTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция WebTab: выполняет свою часть работы.
    explicit WebTab(QWidget* parent = nullptr);
    // Убираем экран при закрытии.
    ~WebTab() override;
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Включаем прокси.
    void onStartProxy();
    // Выключаем прокси.
    void onStopProxy();
    // Включаем или выключаем перехват.
    void onIntercept(bool on);
    // Показываем перехваченный запрос.
    void onCaptureRequest(quint64 id, const QByteArray& request);
    // Показываем перехваченный ответ.
    void onCaptureResponse(quint64 id, const QByteArray& response);
    // Пропускаем перехваченный запрос.
    void onApprove();
    // Отбрасываем перехваченный запрос.
    void onDrop();
    // Отправляем изменённый запрос.
    void onSendRequest();
    // Запускаем перебор вариантов.
    void onRunIntruder();
    // Показываем итог перебора.
    void onIntruderFinished();
    // Перекодируем текст.
    void onDecode();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним сам прокси-сервер.
    pt::ProxyServer proxy_;
    // Поле с адресом прослушивания.
    QLineEdit* listenHost_ = nullptr;
    // Поле с портом прослушивания.
    QLineEdit* listenPort_ = nullptr;
    // Кнопка запуска прокси.
    QPushButton* startBtn_ = nullptr;
    // Кнопка остановки прокси.
    QPushButton* stopBtn_ = nullptr;
    // Флажок перехвата запросов.
    QCheckBox* intercept_ = nullptr;
    // Надпись со счётчиками.
    QLabel* stats_ = nullptr;
    // Список пойманных запросов.
    QListWidget* captured_ = nullptr;
    // Редакторы перехвата живут на экране «Прокси»: список захвата и правка
    // запроса/ответа должны быть видны одновременно.
    // Поле с перехваченным запросом.
    QPlainTextEdit* interceptRequest_ = nullptr;
    // Поле с перехваченным ответом.
    QPlainTextEdit* interceptResponse_ = nullptr;
    // Поле для составления запроса.
    QPlainTextEdit* request_ = nullptr;
    // Поле с ответом сервера.
    QPlainTextEdit* response_ = nullptr;
    // Поле с адресом сервера запроса.
    QLineEdit* reqHost_ = nullptr;
    // Поле с портом сервера запроса.
    QLineEdit* reqPort_ = nullptr;
    // Поле со списком подставляемых значений.
    QLineEdit* payloads_ = nullptr;
    // Поле с меткой для подстановки.
    QLineEdit* marker_ = nullptr;
    // Выпадающий список вида кодировки.
    QComboBox* decoderMode_ = nullptr;
    // Поле с исходным текстом.
    QPlainTextEdit* decodeIn_ = nullptr;
    // Поле с перекодированным текстом.
    QPlainTextEdit* decodeOut_ = nullptr;
    // Запросы, ожидающие решения.
    QHash<quint64, QByteArray> pendingRequests_;
    // Ответы, ожидающие решения.
    QHash<quint64, QByteArray> pendingResponses_;
    // Наблюдатель за перебором вариантов.
    QFutureWatcher<QStringList>* intruderWatcher_ = nullptr;
    // Наблюдатель за отправкой запроса.
    QFutureWatcher<pt::http::Response>* repeaterWatcher_ = nullptr;
// На этом описание заканчивается.
};

// Объявляем экран сканера Wi-Fi и Bluetooth.
class WirelessTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция WirelessTab: выполняет свою часть работы.
    explicit WirelessTab(QWidget* parent = nullptr);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Запускаем оба сканера в фоновых потоках.
    void onScan();
    // Перерисовываем таблицы после смены флажка приватных сетей.
    void onHiddenToggled();
// Защищённая часть класса.
protected:
    // При первом показе сразу собираем список сетей.
    void showEvent(QShowEvent* event) override;
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Заполняем таблицу Wi-Fi сетей.
    void fillWifiTable();
    // Заполняем таблицу Bluetooth-устройств.
    void fillBluetoothTable();
    // Показываем итог сканирования в строке состояния.
    void updateStatus();
    // Переводим код защиты в понятный текст.
    QString securityText(const QString& code) const;
    // Переводим код режима Wi-Fi в понятный текст.
    QString modeText(const QString& code) const;
    // Переводим класс Bluetooth-устройства в понятный текст.
    QString deviceClassText(const QString& code) const;

    // Кнопка запуска сканирования.
    QPushButton* scanBtn_ = nullptr;
    // Флажок показа скрытых (приватных) сетей.
    QCheckBox* hidden_ = nullptr;
    // Строка состояния под кнопками.
    QLabel* status_ = nullptr;
    // Подсказка под таблицей Wi-Fi.
    QLabel* wifiHint_ = nullptr;
    // Подсказка под таблицей Bluetooth.
    QLabel* bluetoothHint_ = nullptr;
    // Таблица Wi-Fi сетей.
    QTableWidget* wifiTable_ = nullptr;
    // Таблица Bluetooth-устройств.
    QTableWidget* bluetoothTable_ = nullptr;
    // Последний результат по Wi-Fi.
    QVector<pt::wireless::WifiNetwork> wifi_;
    // Последний результат по Bluetooth.
    QVector<pt::wireless::BluetoothDevice> bluetooth_;
    // Ошибка Wi-Fi.
    QString wifiError_;
    // Ошибка Bluetooth.
    QString bluetoothError_;
    // Идёт ли сканирование Wi-Fi.
    bool wifiRunning_ = false;
    // Идёт ли сканирование Bluetooth.
    bool bluetoothRunning_ = false;
    // Номер текущего запуска: старые результаты не перезаписывают новые.
    quint64 scanGeneration_ = 0;
    // Был ли уже запущен автоматический сбор.
    bool scannedOnce_ = false;
// На этом описание заканчивается.
};

// Объявляем экран с находками.
class FindingsTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция FindingsTab: выполняет свою часть работы.
    explicit FindingsTab(QWidget* parent = nullptr);
    // Показываем найденные проблемы.
    void setResult(const pt::ScanResult& result);
// Закрытые функции-отклики.
private slots:
    // Показываем подробности выбранной находки.
    void onItemClicked(QTreeWidgetItem* item, int column);
// Сигналы класса.
signals:
    // Просим открыть другой раздел (например, сканирование из пустого состояния).
    void openSection(const QString& section);
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Дерево со списком находок.
    QTreeWidget* tree_ = nullptr;
    // Поле с описанием находки.
    QTextEdit* detail_ = nullptr;
    // Пустое состояние со значком, заголовком и кнопкой перехода.
    QWidget* empty_ = nullptr;
    // Фильтр по уровню важности.
    QComboBox* filter_ = nullptr;
    // Применяем фильтр к группам находок.
    void applyFilter();
    // Сохраняем результат сканирования.
    pt::ScanResult result_;
// На этом описание заканчивается.
};

// Адаптер: каждый протокол — отдельный экран, чтобы было видно, как устроен
// разбор «по проводам», а не только результат вызова готовой функции.
// Объявляем экран с отдельными протоколами.
class ProtocolTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция ProtocolTab: выполняет свою часть работы.
    explicit ProtocolTab(QWidget* parent = nullptr);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Делаем запрос к службе имён.
    void onDnsQuery();
    // Делаем запрос по протоколу управления.
    void onSnmpQuery();
    // Начинаем согласование по протоколу обмена файлами.
    void onSmbNegotiate();
    // Смотрим данные сертификата.
    void onTlsInspect();
    // Показываем маршрут до машины.
    void onTrace();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Поле с именем машины.
    QLineEdit* dnsDomain_ = nullptr;
    // Выпадающий список типа записи.
    QComboBox* dnsType_ = nullptr;
    // Поле с адресом сервера имён.
    QLineEdit* dnsServer_ = nullptr;
    // Поле с ответом сервера имён.
    QPlainTextEdit* dnsOut_ = nullptr;

    // Поле с адресом машины.
    QLineEdit* snmpHost_ = nullptr;
    // Поле с паролем сообщества.
    QLineEdit* snmpCommunity_ = nullptr;
    // Поле со списком параметров.
    QLineEdit* snmpOids_ = nullptr;
    // Поле с ответом.
    QPlainTextEdit* snmpOut_ = nullptr;

    // Поле с адресом машины.
    QLineEdit* smbHost_ = nullptr;
    // Поле с портом.
    QLineEdit* smbPort_ = nullptr;
    // Поле с ответом.
    QPlainTextEdit* smbOut_ = nullptr;

    // Поле с адресом машины.
    QLineEdit* tlsHost_ = nullptr;
    // Поле с портом.
    QLineEdit* tlsPort_ = nullptr;
    // Поле с ответом.
    QPlainTextEdit* tlsOut_ = nullptr;

    // Поле с адресом машины.
    QLineEdit* traceHost_ = nullptr;
    // Поле с числом шагов.
    QSpinBox* traceHops_ = nullptr;
    // Таблица хопов маршрута.
    TraceRouteTable* traceTable_ = nullptr;
    // Заголовок области результата.
    QLabel* traceCaption_ = nullptr;
    // Краткий статус трассировки в шапке результата.
    QLabel* traceStatus_ = nullptr;
    // Экран с картой маршрута.
    TraceMapWidget* traceMap_ = nullptr;
// На этом описание заканчивается.
};

// Объявляем экран с лабораторными работами.
class LabTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция LabTab: выполняет свою часть работы.
    explicit LabTab(QWidget* parent = nullptr);
    // Показываем результат сканирования.
    void setResult(const pt::ScanResult& result);
// Запоминаем значение «workspace».
    const pt::workspace::Workspace& workspace() const { return workspace_; }
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Сохраняем рабочую папку.
    void onSaveWorkspace();
    // Загружаем рабочую папку.
    void onLoadWorkspace();
    // Проверяем выполнение заданий.
    void onCheckLabs();
    // Показываем выбранное задание.
    void onLabSelected(int row, int column);
    // Добавляем доказательство.
    void onAddEvidence();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним рабочую папку.
    pt::workspace::Workspace workspace_;
    // Храним результат сканирования.
    pt::ScanResult result_;
    // Поле с названием рабочей папки.
    QLineEdit* wsName_ = nullptr;
    // Поле с разрешением на проверку.
    QLineEdit* wsAuth_ = nullptr;
    // Поле с областью проверки.
    QLineEdit* wsScope_ = nullptr;
    // Поле с заметками.
    QPlainTextEdit* wsNotes_ = nullptr;
    // Список заданий.
    QListWidget* labsList_ = nullptr;
    // Панель с заголовком, описанием, подсказкой и метаданными задания.
    QWidget* labDetail_ = nullptr;
    // Надпись о выполнении заданий.
    QLabel* progressLabel_ = nullptr;
    // Полоса выполнения заданий.
    QProgressBar* progressBar_ = nullptr;
    // Элементы панели описания задания.
    QLabel* labTitle_ = nullptr;
    QLabel* labDesc_ = nullptr;
    QLabel* labHint_ = nullptr;
    QLabel* labFinding_ = nullptr;
    QLabel* labStatus_ = nullptr;
    // Таблица с доказательствами.
    QTableWidget* evidence_ = nullptr;
// На этом описание заканчивается.
};

// Объявляем экран с правилами проверок.
class RulesTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция RulesTab: выполняет свою часть работы.
    explicit RulesTab(QWidget* parent = nullptr);
    // Показываем результат сканирования.
    void setResult(const pt::ScanResult& result);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Отдаём найденные проблемы.
    void findingsReady(const std::vector<pt::Finding>& findings);
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Берём правила из программы.
    void onUseBuiltin();
    // Загружаем правила из файла.
    void onLoadRules();
    // Сохраняем правила в файл.
    void onSaveRules();
    // Добавляем новое правило.
    void onAddRule();
// Запоминаем значение «onDeleteRule».
    void onDeleteRule();
    // Применяем правила к результату.
    void onApplyRules();
    // Показываем выбранное правило.
    void onRuleSelected(int row, int column);
    // Пересобираем JSON из текущих правил.
    void onPreview();
    // Реагируем на правку JSON в редакторе.
    void onJsonEdited();
    // Разбираем введённый JSON и применяем его к правилам.
    bool applyJsonText();
    // Обновляем таблицу правил.
    void refreshTable();
    // Показываем состояние JSON: валиден или содержит ошибку.
    void setJsonStatus(const QString& text, bool ok);
    // Сохраняем актуальный JSON в последний выбранный файл.
    void autoSaveJson();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним правила проверок.
    pt::checkrules::Rules rules_;
    // Путь к файлу правил для автосохранения.
    QString rulesPath_;
    // Последняя ошибка разбора JSON, чтобы не дублировать записи в журнале.
    QString lastJsonError_;
    // Отложенный разбор JSON во время ввода.
    QTimer* jsonTimer_ = nullptr;
    // Защита от обратной связи при программной замене текста JSON.
    bool syncingJson_ = false;
    // Храним результат сканирования.
    pt::ScanResult result_;
    // Таблица с правилами.
    QTableWidget* table_ = nullptr;
    // Поле с кратким именем правила.
    QLineEdit* id_ = nullptr;
    // Поле с названием правила.
    QLineEdit* title_ = nullptr;
    // Выпадающий список важности.
    QComboBox* severity_ = nullptr;
    // Поле с номером порта.
    QLineEdit* port_ = nullptr;
    // Поле с образцом для поиска.
    QLineEdit* regex_ = nullptr;
    // Поле с советом по устранению.
    QLineEdit* recommendation_ = nullptr;
    // Поле с примером доказательства.
    QLineEdit* evidence_ = nullptr;
    // Флажок включения правила.
    QCheckBox* active_ = nullptr;
    // Редактор JSON правил.
    QPlainTextEdit* preview_ = nullptr;
    // Подпись о состоянии JSON.
    QLabel* jsonStatus_ = nullptr;
    // Флажок автосохранения JSON в файл.
    QCheckBox* autoSave_ = nullptr;
// На этом описание заканчивается.
};

// Объявляем экран с добавками.
class PluginTab : public QWidget {
    // Помечаем класс для работы с сигналами.
    Q_OBJECT
// Открытая часть класса.
// Дальше идут члены этого класса.
public:
// Функция PluginTab: выполняет свою часть работы.
    explicit PluginTab(QWidget* parent = nullptr);
    // Показываем результат сканирования.
    void setResult(const pt::ScanResult& result);
// Сигналы класса.
// Дальше идут члены этого класса.
signals:
    // Отдаём найденные проблемы.
    void findingsReady(const std::vector<pt::Finding>& findings);
    // Сообщаем текст в журнал.
    void logMessage(int level, const QString& text);
// Закрытые функции-отклики.
private slots:
    // Загружаем добавки.
    void onLoadPlugins();
    // Запускаем добавки.
    void onRunPlugins();
// Закрытая часть класса.
// Дальше идут члены этого класса.
private:
    // Храним загруженные добавки.
    QVector<pt::plugins::Loaded> plugins_;
    // Обновляем список доступных проверок.
    void refreshPluginList(const QStringList& errors = QStringList());
    // Показываем подробности выбранного плагина в правой панели.
    void showPluginInfo(int row);
    // Храним результат сканирования.
    pt::ScanResult result_;
    // Список добавок.
    QTableWidget* list_ = nullptr;
    // Подсказка, когда список проверок пуст.
    QLabel* empty_ = nullptr;
    // Поле с выводом добавок.
    QPlainTextEdit* output_ = nullptr;
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace ui