// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "overlay.h"
#include "toast.h"

#include <QObject>
#include <QPointer>

inline constexpr auto serviceName = "io.github.KenPrz.ScreencapThing";

// Lives in the background process and is called over D-Bus.
class Snipper : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.KenPrz.ScreencapThing")
public slots:
    Q_SCRIPTABLE void snip();

private:
    void open();
    void deliver(const QPixmap& image, const QPoint& at);

    bool m_pending = false;
    QPointer<Overlay> m_overlay;
    QPointer<Toast> m_toast;
};
