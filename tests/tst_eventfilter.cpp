#include <QtTest>

#include <QCheckBox>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLineEdit>
#include <QSignalSpy>

#include "digitfilter.h"
#include "hotkeyfilter.h"
#include "mainwindow.h"

class TestEventFilters : public QObject
{
    Q_OBJECT

private slots:
    void digitsPassLettersBlocked();
    void serviceKeysWork();
    void pasteValidation();
    void contextMenuBlocked();
    void hotkeyFilterFindsCtrlF();
    void toggleFilterRuntime();
    void shortcutSaveAndNew();
};

void TestEventFilters::digitsPassLettersBlocked()
{
    QLineEdit edit;
    DigitFilter filter;
    edit.installEventFilter(&filter);
    QSignalSpy spy(&filter, &DigitFilter::inputBlocked);

    QTest::keyClicks(&edit, QStringLiteral("abc123"));

    QCOMPARE(edit.text(), QStringLiteral("123"));
    QCOMPARE(spy.count(), 3);
}

void TestEventFilters::serviceKeysWork()
{
    QLineEdit edit;
    DigitFilter filter;
    edit.installEventFilter(&filter);
    edit.setText(QStringLiteral("123"));
    edit.setCursorPosition(3);

    QTest::keyClick(&edit, Qt::Key_Backspace);
    QCOMPARE(edit.text(), QStringLiteral("12"));

    QTest::keyClick(&edit, Qt::Key_Left);
    QCOMPARE(edit.text(), QStringLiteral("12"));
}

void TestEventFilters::pasteValidation()
{
    QLineEdit edit;
    DigitFilter filter;
    edit.installEventFilter(&filter);
    QSignalSpy spy(&filter, &DigitFilter::inputBlocked);

    QGuiApplication::clipboard()->setText(QStringLiteral("123"));
    QTest::keyClick(&edit, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(edit.text(), QStringLiteral("123"));
    QCOMPARE(spy.count(), 0);

    QGuiApplication::clipboard()->setText(QStringLiteral("abc"));
    edit.clear();
    QTest::keyClick(&edit, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(edit.text(), QString());
    QCOMPARE(spy.count(), 1);
}

void TestEventFilters::contextMenuBlocked()
{
    QLineEdit edit;
    DigitFilter filter;
    edit.installEventFilter(&filter);
    QSignalSpy spy(&filter, &DigitFilter::inputBlocked);

    QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(5, 5));
    QVERIFY(filter.eventFilter(&edit, &event));
    QCOMPARE(spy.count(), 1);
}

void TestEventFilters::hotkeyFilterFindsCtrlF()
{
    QLineEdit edit;
    HotkeyFilter filter;
    qApp->installEventFilter(&filter);
    QSignalSpy spy(&filter, &HotkeyFilter::findRequested);

    QTest::keyClick(&edit, Qt::Key_F, Qt::ControlModifier);

    QCOMPARE(spy.count(), 1);
    qApp->removeEventFilter(&filter);
}

void TestEventFilters::toggleFilterRuntime()
{
    MainWindow window;
    auto *edit = window.findChild<QLineEdit *>(QStringLiteral("digitEdit"));
    auto *check = window.findChild<QCheckBox *>(QStringLiteral("filterCheck"));

    QVERIFY(edit);
    QVERIFY(check);
    QVERIFY(check->isChecked());

    check->setChecked(false);
    QTest::keyClicks(edit, QStringLiteral("abc"));
    QCOMPARE(edit->text(), QStringLiteral("abc"));

    check->setChecked(true);
    edit->clear();
    QTest::keyClicks(edit, QStringLiteral("abc"));
    QCOMPARE(edit->text(), QString());
}

void TestEventFilters::shortcutSaveAndNew()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window, 1000));

    auto *edit = window.findChild<QLineEdit *>(QStringLiteral("digitEdit"));
    QVERIFY(edit);
    edit->setText(QStringLiteral("123"));

    const QString sessionPath = QDir::current().filePath(QStringLiteral("session.txt"));
    QFile::remove(sessionPath);

    QTest::keyClick(&window, Qt::Key_S, Qt::ControlModifier);
    QTest::qWait(50);
    QVERIFY(QFile::exists(sessionPath));
    QFile::remove(sessionPath);

    QTest::keyClick(&window, Qt::Key_N, Qt::ControlModifier);
    QTest::qWait(50);
    QVERIFY(edit->text().isEmpty());
}

QTEST_MAIN(TestEventFilters)

#include "tst_eventfilter.moc"
