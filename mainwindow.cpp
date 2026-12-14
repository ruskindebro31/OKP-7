#include "mainwindow.h"

#include "digitfilter.h"
#include "hotkeyfilter.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QDebug>
#include <QFile>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTextCursor>
#include <QTextStream>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_digitEdit(nullptr)
    , m_plainEdit(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_filterCheck(nullptr)
    , m_saveBtn(nullptr)
    , m_newBtn(nullptr)
    , m_findBtn(nullptr)
    , m_digitFilter(nullptr)
    , m_hotkeyFilter(nullptr)
    , m_rootLayout(nullptr)
    , m_fieldRow(nullptr)
    , m_btnRow(nullptr)
{
    setupUi();
    log(QStringLiteral("Готово. Поле «цифры» защищено фильтром; хоткеи Ctrl+S/N/F глобальные."));
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("EventFilter: валидация ввода + глобальные хоткеи"));
    resize(640, 520);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(12, 12, 12, 12);
    m_rootLayout->setSpacing(8);

    // Два поля: защищённое и контрастное (без фильтра).
    m_fieldRow = new QHBoxLayout();
    m_digitEdit = new QLineEdit(this);
    m_digitEdit->setObjectName(QStringLiteral("digitEdit"));
    m_digitEdit->setPlaceholderText(QStringLiteral("только цифры (фильтр)"));
    m_plainEdit = new QLineEdit(this);
    m_plainEdit->setObjectName(QStringLiteral("plainEdit"));
    m_plainEdit->setPlaceholderText(QStringLiteral("обычное поле (без фильтра)"));
    m_fieldRow->addWidget(m_digitEdit);
    m_fieldRow->addWidget(m_plainEdit);
    m_rootLayout->addLayout(m_fieldRow);

    // Фильтр цифр: устанавливаем на защищённое поле.
    m_digitFilter = new DigitFilter(this);
    m_digitEdit->installEventFilter(m_digitFilter);

    // Фильтр хоткеев: устанавливаем на ВСЁ приложение.
    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, &MainWindow::onFind);

    // Ctrl+S и Ctrl+N - через QShortcut с контекстом всего приложения.
    auto *scSave = new QShortcut(QKeySequence::Save, this);
    scSave->setContext(Qt::ApplicationShortcut);
    connect(scSave, &QShortcut::activated, this, &MainWindow::onSave);
    auto *scNew = new QShortcut(QKeySequence::New, this);
    scNew->setContext(Qt::ApplicationShortcut);
    connect(scNew, &QShortcut::activated, this, &MainWindow::onNew);

    // Переключатель фильтра: install/remove в рантайме.
    m_filterCheck = new QCheckBox(QStringLiteral("Фильтр цифр включён"), this);
    m_filterCheck->setObjectName(QStringLiteral("filterCheck"));
    m_filterCheck->setChecked(true);
    connect(m_filterCheck, &QCheckBox::toggled, this, &MainWindow::toggleFilter);
    m_rootLayout->addWidget(m_filterCheck);

    // Кнопки действий (дублируем хоткеи для мыши).
    m_btnRow = new QHBoxLayout();
    m_saveBtn = new QPushButton(QStringLiteral("Сохранить (Ctrl+S)"), this);
    m_newBtn = new QPushButton(QStringLiteral("Новый (Ctrl+N)"), this);
    m_findBtn = new QPushButton(QStringLiteral("Поиск (Ctrl+F)"), this);
    m_btnRow->addWidget(m_saveBtn);
    m_btnRow->addWidget(m_newBtn);
    m_btnRow->addWidget(m_findBtn);
    m_btnRow->addStretch();
    m_rootLayout->addLayout(m_btnRow);
    connect(m_saveBtn, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(m_newBtn, &QPushButton::clicked, this, &MainWindow::onNew);
    connect(m_findBtn, &QPushButton::clicked, this, &MainWindow::onFind);

    // Экранный лог + статус.
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_rootLayout->addWidget(m_log, 1);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status);

    // Подписка на блокировки: счётчик + статус + лог.
    connect(m_digitFilter, &DigitFilter::inputBlocked, this, [this](const QString &reason) {
        ++m_blockedCount;
        m_status->setText(QStringLiteral("Заблокировано: %1 (всего: %2)")
                              .arg(reason)
                              .arg(m_blockedCount));
        log(QStringLiteral("[BLOCK] %1").arg(reason));
    });
}

void MainWindow::log(const QString &line)
{
    if (m_log)
        m_log->appendPlainText(line);
    qDebug().noquote() << line;
}

void MainWindow::toggleFilter(bool on)
{
    if (on) {
        m_digitEdit->installEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] установлен на digitEdit"));
    } else {
        m_digitEdit->removeEventFilter(m_digitFilter);
        log(QStringLiteral("[FILTER] снят с digitEdit (буквы снова проходят)"));
    }
}

void MainWindow::onSave()
{
    QFile file(QStringLiteral("session.txt"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        log(QStringLiteral("[SAVE] не удалось открыть session.txt"));
        return;
    }
    QTextStream out(&file);
    out << "digits: " << m_digitEdit->text() << "\n";
    out << "plain: " << m_plainEdit->text() << "\n";
    out << "blocked: " << m_blockedCount << "\n";
    out << "--- log ---\n" << m_log->toPlainText() << "\n";
    log(QStringLiteral("[SAVE] сессия сохранена в session.txt (Ctrl+S)"));
}

void MainWindow::onNew()
{
    m_digitEdit->clear();
    m_plainEdit->clear();
    m_log->clear();
    m_blockedCount = 0;
    m_status->clear();
    log(QStringLiteral("[NEW] новая сессия (Ctrl+N)"));
}

void MainWindow::onFind()
{
    if (m_demoMode) {
        log(QStringLiteral("[FIND] Ctrl+F обработан (демо-режим)"));
        return;
    }

    bool ok = false;
    const QString needle = QInputDialog::getText(this, QStringLiteral("Поиск"),
                                                 QStringLiteral("Подстрока в логе:"),
                                                 QLineEdit::Normal, QString(), &ok);
    if (!ok || needle.isEmpty())
        return;
    const QString hay = m_log->toPlainText();
    const int idx = hay.indexOf(needle);
    if (idx < 0) {
        log(QStringLiteral("[FIND] «%1» не найдено (Ctrl+F)").arg(needle));
        return;
    }
    QTextCursor cur = m_log->textCursor();
    cur.setPosition(idx);
    cur.setPosition(idx + needle.size(), QTextCursor::KeepAnchor);
    m_log->setTextCursor(cur);
    log(QStringLiteral("[FIND] «%1» найдено и выделено (Ctrl+F)").arg(needle));
}

bool MainWindow::event(QEvent *e)
{
    // event() - диспетчер СВОЕГО объекта: срабатывает после фильтров,
    // до конкретных обработчиков. Отключить извне нельзя (в отличие от фильтра).
    if (e->type() == QEvent::WindowActivate)
        qDebug() << "[EVENT] окно активировано (event())";
    if (e->type() == QEvent::WindowDeactivate)
        qDebug() << "[EVENT] окно деактивировано (event())";
    return QWidget::event(e); // обязательно передаём дальше базовой диспетчеризации
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    // В автоматическом прогоне диалог не показываем.
    if (QCoreApplication::arguments().contains(QStringLiteral("--auto-demo"))) {
        log(QStringLiteral("[CLOSE] accept (auto-demo)"));
        e->accept();
        return;
    }

    // Третья семантика: accept/ignore, а не возврат фильтра.
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Выход"),
        QStringLiteral("Сохранить сессию перед выходом?"),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);

    if (answer == QMessageBox::Cancel) {
        log(QStringLiteral("[CLOSE] отменено пользователем -> ignore()"));
        e->ignore(); // окно остаётся жить
        return;
    }
    if (answer == QMessageBox::Yes)
        onSave();
    log(QStringLiteral("[CLOSE] принято -> accept()"));
    e->accept(); // окно закрывается
}

void MainWindow::runDemo()
{
    m_demoMode = true;

    auto sendKey = [](QWidget *target, int key, Qt::KeyboardModifiers mods, const QString &text) {
        QKeyEvent press(QEvent::KeyPress, key, mods, text);
        QCoreApplication::sendEvent(target, &press);
        QKeyEvent release(QEvent::KeyRelease, key, mods, text);
        QCoreApplication::sendEvent(target, &release);
    };

    // 1. В защищённое поле отправляем "abc123": буквы блокируются, цифры проходят.
    const QString sample = QStringLiteral("abc123");
    for (const QChar &ch : sample) {
        const int key = ch.isDigit() ? (Qt::Key_0 + ch.digitValue())
                                     : (Qt::Key_A + (ch.toLower().unicode() - 'a'));
        sendKey(m_digitEdit, key, Qt::NoModifier, QString(ch));
    }
    log(QStringLiteral("[DEMO] В защищённое поле отправлено \"%1\", текст поля: \"%2\"")
            .arg(sample, m_digitEdit->text()));

    // 2. Вставка из буфера с буквами: должна быть заблокирована.
    QGuiApplication::clipboard()->setText(QStringLiteral("abc"));
    sendKey(m_digitEdit, Qt::Key_V, Qt::ControlModifier, QString());
    log(QStringLiteral("[DEMO] Ctrl+V с буфером \"abc\" обработан, текст поля: \"%1\"")
            .arg(m_digitEdit->text()));

    // 3. Снимаем фильтр - буква проходит; возвращаем - буква блокируется.
    m_filterCheck->setChecked(false);
    sendKey(m_digitEdit, Qt::Key_X, Qt::NoModifier, QStringLiteral("x"));
    m_filterCheck->setChecked(true);
    sendKey(m_digitEdit, Qt::Key_Y, Qt::NoModifier, QStringLiteral("y"));
    log(QStringLiteral("[DEMO] После toggle фильтра текст поля: \"%1\"")
            .arg(m_digitEdit->text()));

    // 4. Ctrl+F ловит фильтр уровня приложения.
    QKeyEvent ctrlF(QEvent::KeyPress, Qt::Key_F, Qt::ControlModifier);
    QCoreApplication::sendEvent(this, &ctrlF);

    // 5. Ctrl+N и Ctrl+S: вызываем действия, чтобы получить записи лога.
    onNew();
    m_digitEdit->setText(QStringLiteral("12345"));
    onSave();

    m_demoMode = false;
}
