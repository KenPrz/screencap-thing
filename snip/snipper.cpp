// SPDX-License-Identifier: GPL-3.0-or-later
#include "snipper.h"

#include <QClipboard>
#include <QGuiApplication>

void Snipper::snip()
{
    if (m_overlay || m_pending) {
        return;
    }
    // Give the previous toast time to leave the screen, or it gets captured.
    const int wait = m_toast ? 80 : 0;
    if (m_toast) {
        m_toast->close();
    }
    m_pending = true;
    QTimer::singleShot(wait, this, &Snipper::open);
}

void Snipper::open()
{
    m_pending = false;
    m_overlay = new Overlay;
    connect(m_overlay, &Overlay::captured, this, &Snipper::deliver);
    m_overlay->show();
}

void Snipper::deliver(const QPixmap& image, const QPoint& at)
{
    QGuiApplication::clipboard()->setPixmap(image);
    m_toast = new Toast(image, at);
    m_toast->show();
}
