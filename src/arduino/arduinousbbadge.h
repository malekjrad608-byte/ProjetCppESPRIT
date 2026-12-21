#pragma once

#include <QTimer>
#include <QToolButton>

class ArduinoUsbBadge : public QToolButton {
    Q_OBJECT
public:
    QString detectedPort() const { return detected; }
signals:
    void boardAttached();
public:
    explicit ArduinoUsbBadge(QWidget *parent = nullptr);
protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
private:
    void refresh();
    QString detected;
    QTimer timer;
    QMenu *choices;
};
