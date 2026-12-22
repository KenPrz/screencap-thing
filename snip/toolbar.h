// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QButtonGroup>
#include <QWidget>

enum class Mode
{
    Rectangle,
    Window,
    Screen
};

// Factor for sizes in pixels; Qt's own scaling is off so captures stay 1:1.
qreal uiScale();

class Toolbar : public QWidget
{
    Q_OBJECT
public:
    explicit Toolbar(QWidget* parent);
    void setMode(Mode mode);

signals:
    void modePicked(Mode mode);
    void closePicked();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QButtonGroup m_modes;
};
