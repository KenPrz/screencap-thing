// SPDX-License-Identifier: GPL-3.0-or-later
#include "toast.h"
#include "toolbar.h"

#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QStandardPaths>

namespace {
constexpr int lingerMs = 3500;
}

Toast::Toast(const QPixmap& image, const QPoint& nearPos)
  : QWidget(nullptr,
            Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
  , m_image(image)
  , m_title(tr("Copied to clipboard"))
  , m_hint(tr("Click to save"))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TranslucentBackground);
    setCursor(Qt::PointingHandCursor);

    const qreal s = uiScale();
    const QSize box(qRound(64 * s), qRound(44 * s));
    m_thumb = image;
    if (image.width() > box.width() || image.height() > box.height()) {
        m_thumb = QPixmap::fromImage(image.toImage().scaled(
          box, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    resize(qRound(260 * s), qRound(64 * s));

    QScreen* screen = QGuiApplication::screenAt(nearPos);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect area = screen->availableGeometry();
    const int gap = qRound(16 * s);
    move(area.right() - width() - gap, area.bottom() - height() - gap);

    m_linger.setSingleShot(true);
    m_linger.setInterval(lingerMs);
    connect(&m_linger, &QTimer::timeout, this, [this] {
        m_fade.setDirection(QAbstractAnimation::Backward);
        m_fade.start();
    });
    m_fade.setDuration(150);
    m_fade.setStartValue(0.0);
    m_fade.setEndValue(1.0);
    connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](auto& v) {
        setWindowOpacity(v.toReal());
    });
    connect(&m_fade, &QAbstractAnimation::finished, this, [this] {
        if (m_fade.direction() == QAbstractAnimation::Backward) {
            close();
        }
    });
    setWindowOpacity(0);
    m_fade.start();
    m_linger.start();
}

void Toast::paintEvent(QPaintEvent*)
{
    const qreal s = uiScale();
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.setPen(QColor(255, 255, 255, 36));
    p.setBrush(QColor(32, 32, 32, 245));
    p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 8 * s, 8 * s);

    const QRect slot(qRound(10 * s), 0, qRound(64 * s), height());
    QRect thumb(QPoint(), m_thumb.size());
    thumb.moveCenter(slot.center());
    QPainterPath clip;
    clip.addRoundedRect(thumb, 3 * s, 3 * s);
    p.save();
    p.setClipPath(clip);
    p.drawPixmap(thumb, m_thumb);
    p.restore();

    const int x = slot.right() + qRound(12 * s);
    const QRect text(x, 0, width() - x - qRound(8 * s), height());
    const int half = height() / 2;
    p.setPen(QColor(240, 240, 240));
    p.drawText(text.adjusted(0, 0, 0, -half), Qt::AlignLeft | Qt::AlignBottom, m_title);
    p.setPen(QColor(165, 165, 165));
    p.drawText(text.adjusted(0, half + 2, 0, 0), Qt::AlignLeft | Qt::AlignTop, m_hint);
}

void Toast::enterEvent(QEnterEvent*)
{
    m_linger.stop();
    m_fade.setDirection(QAbstractAnimation::Forward);
    if (windowOpacity() < 1) {
        m_fade.start();
    }
}

void Toast::leaveEvent(QEvent*)
{
    m_linger.start();
}

void Toast::mouseReleaseEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton && !m_saved) {
        save();
    } else {
        close();
    }
}

void Toast::save()
{
    const QDir dir(
      QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) +
      QStringLiteral("/Screenshots"));
    const QString base =
      QStringLiteral("Screenshot ") +
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HHmmss"));
    QString name = base + QStringLiteral(".png");
    for (int i = 2; dir.exists(name); ++i) {
        name = QStringLiteral("%1 (%2).png").arg(base).arg(i);
    }
    m_saved = dir.mkpath(QStringLiteral(".")) && m_image.save(dir.filePath(name));
    m_title = m_saved ? tr("Saved") : tr("Could not save");
    m_hint = m_saved ? tr("Pictures/Screenshots") : dir.path();
    update();
}
