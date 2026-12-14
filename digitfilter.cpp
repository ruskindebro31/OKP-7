#include "digitfilter.h"

#include <QClipboard>
#include <QDebug>
#include <QEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>

DigitFilter::DigitFilter(QObject *parent)
    : QObject(parent)
{
    qDebug() << "[CREATE] DigitFilter";
}

bool DigitFilter::isDigitsOnly(const QString &s)
{
    if (s.isEmpty())
        return false;
    for (const QChar &c : s) {
        if (!c.isDigit())
            return false;
    }
    return true;
}

bool DigitFilter::eventFilter(QObject *watched, QEvent *event)
{
    // --- Клавиатура: основная валидация ---
    if (event->type() == QEvent::KeyPress) {
        // QEvent НЕ QObject: приведение только static_cast после проверки type().
        auto *ke = static_cast<QKeyEvent *>(event);
        const int key = ke->key();
        const Qt::KeyboardModifiers mods = ke->modifiers();
        const QString text = ke->text();

        // 1. Служебные клавиши пропускаем ПО КОДУ, не глядя на text():
        // иначе Backspace/стрелки (text() пуст) были бы заблокированы.
        switch (key) {
        case Qt::Key_Backspace:
        case Qt::Key_Delete:
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Home:
        case Qt::Key_End:
        case Qt::Key_Tab:
        case Qt::Key_Backtab:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Escape:
            return false; // пропустить: стандартное поведение
        }

        // 2. Ctrl-комбинации: не ломаем копирование/выделение/отмену.
        if (mods & Qt::ControlModifier) {
            // Вставку проверяем по буферу: цифры - можно, буквы - блокируем.
            if (key == Qt::Key_V) {
                const QString clip = QGuiApplication::clipboard()->text();
                if (clip.isEmpty() || isDigitsOnly(clip))
                    return false;
                emit inputBlocked(QStringLiteral("вставка из буфера: «%1»").arg(clip));
                return true; // съесть: вставку не выполняем
            }
            return false; // C, X, A, Z и прочие - пропускаем
        }

        // Shift+Insert - тоже вставка (альтернативный канал).
        if ((mods & Qt::ShiftModifier) && key == Qt::Key_Insert) {
            const QString clip = QGuiApplication::clipboard()->text();
            if (clip.isEmpty() || isDigitsOnly(clip))
                return false;
            emit inputBlocked(QStringLiteral("вставка Shift+Insert: «%1»").arg(clip));
            return true;
        }

        // 3. Символы: только цифры.
        if (isDigitsOnly(text))
            return false; // цифра - пропускаем в поле

        // 4. Всё остальное (буквы, знаки, пробел) - блокируем.
        emit inputBlocked(text.isEmpty()
                              ? QStringLiteral("клавиша код %1").arg(key)
                              : QStringLiteral("символ «%1»").arg(text));
        return true; // съесть: символ в поле не попадёт
    }

    // --- Мышь: наблюдаем, но НЕ ломаем поведение ---
    if (event->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent *>(event);
        qDebug() << "[MOUSE] press на" << watched->objectName()
                 << "в" << me->position().toPoint() << "кнопка:" << me->button();
        return false; // пропустить: каретка/выделение работают
    }

    // --- Каналы, обходящие клавиатуру: закрываем ---
    if (event->type() == QEvent::ContextMenu) {
        emit inputBlocked(QStringLiteral("контекстное меню (обход валидации)"));
        return true; // меню не покажем: там непроверенная вставка
    }
    if (event->type() == QEvent::Drop) {
        emit inputBlocked(QStringLiteral("drag&drop (обход валидации)"));
        return true;
    }

    // Всё прочее (Paint, Focus, KeyRelease...) - пропускаем без изменений.
    return QObject::eventFilter(watched, event);
}
