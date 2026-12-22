// SPDX-License-Identifier: GPL-3.0-or-later
#include "toolbar.h"

#include <QGuiApplication>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QToolButton>
#include <functional>

qreal uiScale()
{
    return qMax(1.0, QGuiApplication::primaryScreen()->logicalDotsPerInch() / 96);
}

namespace {
// Draws on a 20x20 grid.
QIcon lineIcon(const std::function<void(QPainter&)>& draw)
{
    const int size = qRound(20 * uiScale());
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 20.0, size / 20.0);
    p.setPen(QPen(
      QColor(240, 240, 240), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    draw(p);
    return pm;
}

void drawRectangle(QPainter& p)
{
    // Four corners: "drag out an area"
    for (int i = 0; i < 4; ++i) {
        p.save();
        p.translate(10, 10);
        p.rotate(90 * i);
        QPainterPath corner(QPointF(-7, -3));
        corner.lineTo(-7, -5.5);
        corner.quadTo(-7, -7, -5.5, -7);
        corner.lineTo(-3, -7);
        p.drawPath(corner);
        p.restore();
    }
}

void drawWindow(QPainter& p)
{
    p.drawRoundedRect(QRectF(3, 4, 14, 12), 2, 2);
    p.drawLine(QPointF(3, 7.5), QPointF(17, 7.5));
}

void drawScreen(QPainter& p)
{
    p.drawRoundedRect(QRectF(2.5, 3.5, 15, 10), 1.5, 1.5);
    p.drawLine(QPointF(10, 13.5), QPointF(10, 16.5));
    p.drawLine(QPointF(7, 16.5), QPointF(13, 16.5));
}

void drawClose(QPainter& p)
{
    p.drawLine(QPointF(5.5, 5.5), QPointF(14.5, 14.5));
    p.drawLine(QPointF(14.5, 5.5), QPointF(5.5, 14.5));
}
}

Toolbar::Toolbar(QWidget* parent)
  : QWidget(parent)
{
    const qreal s = uiScale();
    setCursor(Qt::ArrowCursor);
    setStyleSheet(QStringLiteral(
                    "QToolButton { border: none; border-radius: %1px; }"
                    "QToolButton:hover { background: rgba(255,255,255,22); }"
                    "QToolButton:checked { background: rgba(255,255,255,40); }"
                    "QToolTip { background: #2b2b2b; color: #f0f0f0;"
                    " border: 1px solid #484848; padding: 3px; }")
                    .arg(qRound(5 * s)));

    auto* row = new QHBoxLayout(this);
    const int pad = qRound(5 * s);
    row->setContentsMargins(pad, pad, pad, pad);
    row->setSpacing(qRound(3 * s));

    auto button = [&](const QIcon& icon, const QString& tip) {
        auto* b = new QToolButton(this);
        b->setIcon(icon);
        b->setIconSize(QSize(qRound(20 * s), qRound(20 * s)));
        b->setFixedSize(qRound(36 * s), qRound(32 * s));
        b->setToolTip(tip);
        b->setFocusPolicy(Qt::NoFocus);
        row->addWidget(b);
        return b;
    };
    auto modeButton = [&](Mode mode, const QIcon& icon, const QString& tip) {
        auto* b = button(icon, tip);
        b->setCheckable(true);
        m_modes.addButton(b, int(mode));
    };

    modeButton(Mode::Rectangle, lineIcon(drawRectangle), tr("Rectangle (R)"));
    modeButton(Mode::Window, lineIcon(drawWindow), tr("Window (W)"));
    modeButton(Mode::Screen, lineIcon(drawScreen), tr("Full screen (F)"));
    row->addSpacing(qRound(6 * s));
    connect(button(lineIcon(drawClose), tr("Cancel (Esc)")),
            &QToolButton::clicked,
            this,
            &Toolbar::closePicked);
    connect(&m_modes, &QButtonGroup::idClicked, this, [this](int id) {
        emit modePicked(Mode(id));
    });
    adjustSize();
}

void Toolbar::setMode(Mode mode)
{
    m_modes.button(int(mode))->setChecked(true);
}

void Toolbar::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor(255, 255, 255, 36));
    p.setBrush(QColor(32, 32, 32, 245));
    const qreal radius = 8 * uiScale();
    p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), radius, radius);
}
