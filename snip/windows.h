// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QList>
#include <QRect>

// Visible application windows on the current workspace, topmost first, in root
// pixels. Includes the title bar, excludes client-side shadows.
QList<QRect> visibleWindowRects();
