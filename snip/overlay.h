// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "toolbar.h"

#include <QPixmap>
#include <QVariantAnimation>

// Frozen picture of every monitor, dimmed, on which an area is picked.
class Overlay : public QWidget
{
    Q_OBJECT
public:
    Overlay();

signals:
    void captured(const QPixmap& image, const QPoint& globalPos);

protected:
    void paintEvent(QPaintEvent* e) override;
    void showEvent(QShowEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void grabInput(int attemptsLeft);
    void pickMode(Mode mode);
    void hover(const QPoint& pos);
    void setSelection(const QRect& r);
    void placeToolbar(const QPoint& pos);
    void finish(const QRect& r);
    QRect screenRectAt(const QPoint& pos) const;

    QPixmap m_shot;
    QList<QRect> m_windows;
    Toolbar* m_toolbar;
    QVariantAnimation m_fade;
    qreal m_dim = 0;
    Mode m_mode = Mode::Rectangle;
    QRect m_selection;
    QRect m_toolbarScreen;
    QPoint m_anchor;
    bool m_dragging = false;
};
