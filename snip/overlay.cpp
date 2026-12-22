// SPDX-License-Identifier: GPL-3.0-or-later
#include "overlay.h"
#include "windows.h"

#include <QCursor>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QWindow>

namespace {
constexpr qreal dimOpacity = 0.42;
constexpr int fadeMs = 120;
// Anything smaller is a click or a shaky hand, not an area.
constexpr int minDrag = 4;
}

Overlay::Overlay()
  : QWidget(nullptr,
            Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
              Qt::X11BypassWindowManagerHint)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);

    const QRect desktop = QGuiApplication::primaryScreen()->virtualGeometry();
    setGeometry(desktop);

    // Read the windows and the pixels before anything of ours is on screen.
    m_shot = QPixmap(desktop.size());
    m_shot.fill(Qt::black);
    QPainter p(&m_shot);
    for (QScreen* s : QGuiApplication::screens()) {
        p.drawPixmap(s->geometry().topLeft() - desktop.topLeft(),
                     s->grabWindow(0));
    }
    p.end();
    for (const QRect& r : visibleWindowRects()) {
        const QRect local = r.translated(-desktop.topLeft()) & rect();
        if (!local.isEmpty()) {
            m_windows << local;
        }
    }

    m_toolbar = new Toolbar(this);
    m_toolbar->setMode(m_mode);
    connect(m_toolbar, &Toolbar::modePicked, this, &Overlay::pickMode);
    connect(m_toolbar, &Toolbar::closePicked, this, &QWidget::close);
    placeToolbar(mapFromGlobal(QCursor::pos()));

    m_fade.setDuration(fadeMs);
    m_fade.setStartValue(0.0);
    m_fade.setEndValue(dimOpacity);
    m_fade.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](auto& v) {
        m_dim = v.toReal();
        update();
    });
}

void Overlay::showEvent(QShowEvent* e)
{
    QWidget::showEvent(e);
    m_fade.start();
    QTimer::singleShot(0, this, [this] { grabInput(40); });
}

// The desktop can still hold the keyboard for the shortcut that started us, so
// keep trying for a moment.
void Overlay::grabInput(int attemptsLeft)
{
    if (!windowHandle()->setKeyboardGrabEnabled(true) && attemptsLeft > 0) {
        QTimer::singleShot(25, this, [=, this] { grabInput(attemptsLeft - 1); });
    }
}

void Overlay::paintEvent(QPaintEvent* e)
{
    QPainter p(this);
    for (const QRect& r : e->region()) {
        p.drawPixmap(r, m_shot, r);
    }
    p.setClipRegion(e->region() - QRegion(m_selection));
    p.fillRect(e->rect(), QColor::fromRgbF(0, 0, 0, m_dim));
    if (!m_selection.isEmpty()) {
        // Outside the selection, so it never covers what will be captured. The
        // faint dark line keeps it visible on white.
        p.setPen(QColor(0, 0, 0, 70));
        p.drawRect(m_selection.adjusted(-2, -2, 1, 1));
        p.setPen(QColor(255, 255, 255, 235));
        p.drawRect(m_selection.adjusted(-1, -1, 0, 0));
    }
}

void Overlay::setSelection(const QRect& r)
{
    if (r == m_selection) {
        return;
    }
    const auto dirty = [](const QRect& a) { return a.adjusted(-3, -3, 3, 3); };
    QRegion region(dirty(m_selection));
    region += dirty(r);
    m_selection = r;
    update(region);
}

QRect Overlay::screenRectAt(const QPoint& pos) const
{
    QScreen* s = QGuiApplication::screenAt(mapToGlobal(pos));
    if (!s) {
        s = QGuiApplication::primaryScreen();
    }
    return s->geometry().translated(-geometry().topLeft());
}

void Overlay::placeToolbar(const QPoint& pos)
{
    const QRect screen = screenRectAt(pos);
    if (screen == m_toolbarScreen) {
        return;
    }
    m_toolbarScreen = screen;
    m_toolbar->move(screen.center().x() - m_toolbar->width() / 2,
                    screen.top() + qRound(14 * uiScale()));
}

void Overlay::pickMode(Mode mode)
{
    if (m_dragging) {
        return;
    }
    m_mode = mode;
    m_toolbar->setMode(mode);
    setCursor(mode == Mode::Rectangle ? Qt::CrossCursor : Qt::ArrowCursor);
    if (mode == Mode::Screen) {
        finish(screenRectAt(mapFromGlobal(QCursor::pos())));
    } else {
        hover(mapFromGlobal(QCursor::pos()));
    }
}

void Overlay::hover(const QPoint& pos)
{
    QRect found;
    if (m_mode == Mode::Window && !m_toolbar->geometry().contains(pos)) {
        for (const QRect& r : std::as_const(m_windows)) {
            if (r.contains(pos)) {
                found = r;
                break;
            }
        }
    }
    setSelection(found);
}

void Overlay::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::RightButton) {
        close();
    } else if (e->button() == Qt::LeftButton && m_mode == Mode::Rectangle) {
        m_dragging = true;
        m_anchor = e->position().toPoint();
        m_toolbar->hide();
    }
}

void Overlay::mouseMoveEvent(QMouseEvent* e)
{
    const QPoint pos = e->position().toPoint();
    if (!m_dragging) {
        placeToolbar(pos);
        hover(pos);
        return;
    }
    // Both end pixels included, so the edges of the screen can be reached.
    const QPoint a(qMin(m_anchor.x(), pos.x()), qMin(m_anchor.y(), pos.y()));
    const QPoint b(qMax(m_anchor.x(), pos.x()), qMax(m_anchor.y(), pos.y()));
    setSelection(QRect(a, b) & rect());
}

void Overlay::mouseReleaseEvent(QMouseEvent* e)
{
    if (e->button() != Qt::LeftButton) {
        return;
    }
    if (m_mode == Mode::Window) {
        if (!m_selection.isEmpty()) {
            finish(m_selection);
        }
        return;
    }
    if (!m_dragging) {
        return;
    }
    m_dragging = false;
    if (m_selection.width() >= minDrag && m_selection.height() >= minDrag) {
        finish(m_selection);
    } else {
        setSelection({});
        m_toolbar->show();
    }
}

void Overlay::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) {
        close();
    } else if (e->modifiers() != Qt::NoModifier) {
        return; // the shortcut that opened us may still be held down
    } else if (e->key() == Qt::Key_R) {
        pickMode(Mode::Rectangle);
    } else if (e->key() == Qt::Key_W) {
        pickMode(Mode::Window);
    } else if (e->key() == Qt::Key_F) {
        pickMode(Mode::Screen);
    }
}

void Overlay::finish(const QRect& r)
{
    const QPixmap image = m_shot.copy(r);
    const QPoint at = mapToGlobal(r.center());
    close();
    emit captured(image, at);
}
