#pragma once

#include <QTimer>
#include <QToolButton>

class ArduinoUsbBadge : public QToolButton {
public:
    explicit ArduinoUsbBadge(QWidget *parent = nullptr);
protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
private:
    void refresh();
    QTimer timer;
    QMenu *choices;
};
