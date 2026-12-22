// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QPixmap>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

// Small thumbnail in the corner after a capture. Click it to keep a file.
class Toast : public QWidget
{
    Q_OBJECT
public:
    Toast(const QPixmap& image, const QPoint& nearPos);

protected:
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;
    void mouseReleaseEvent(QMouseEvent* e) override;

private:
    void save();

    QPixmap m_image;
    QPixmap m_thumb;
    QString m_title;
    QString m_hint;
    QTimer m_linger;
    QVariantAnimation m_fade;
    bool m_saved = false;
};
