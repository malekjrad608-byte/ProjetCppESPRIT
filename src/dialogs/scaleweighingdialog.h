#pragma once

#include "../arduino/arduino.h"
#include <QDialog>
#include <QTimer>

class QComboBox;
class QLabel;
class QPushButton;

class ScaleWeighingDialog : public QDialog {
    Q_OBJECT
public:
    explicit ScaleWeighingDialog(QWidget *parent = nullptr);
private slots:
    void receive(const QByteArray &bytes);
private:
    void refreshPorts();
    void togglePort();
    void resetReading(const QString &message);
    void handleLine(const QByteArray &line);
    Arduino board;
    QTimer timeout;
    QByteArray pending;
    bool discardLine = false;
    QComboBox *ports;
    QPushButton *connection, *refresh, *tare, *measure;
    QLabel *weight, *state, *lastMeasure;
};
