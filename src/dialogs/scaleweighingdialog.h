#pragma once

#include "../arduino/arduinobalance.h"
#include <QDialog>
#include <QTimer>

class QComboBox;
class QLabel;
class QPushButton;

class ScaleWeighingDialog : public QDialog {
    Q_OBJECT
public:
    explicit ScaleWeighingDialog(QWidget *parent = nullptr, bool animal = false, bool stock = false, const QString &preferredPort = {});
    double confirmedKg() const { return confirmed; }
    void reconnectIfNeeded(const QString &port);
    bool forStock() const;
    bool forExisting() const;
private:
    QComboBox *destination, *operation;
    bool readingHeld = false;
    double confirmed = 0;
private slots:
    void receive(const QByteArray &bytes);
private:
    void sendHeldReading();
    void connectAvailableBoard();
    void resetReading(const QString &message);
    void handleLine(const QByteArray &line);
    ArduinoBalance board;
    QTimer timeout;
    QByteArray pending;
    bool discardLine = false;
    QString preferredDevice;
    QPushButton *tare, *measure;
    QLabel *weight, *state;
    QWidget *choices;
    QPushButton *confirm;
};
