#pragma once

#include <QSerialPort>
#include <QSerialPortInfo>

// Liaison série de l'atelier, partagée par les commandes et l'affichage.
class ArduinoBalance {
public:
    static QString deviceKey(const QSerialPortInfo &port);
    static bool isUno(const QSerialPortInfo &port);
    bool connect_arduino(const QString &portName);
    void close_arduino() { serial.close(); }
    QByteArray read_from_arduino() { return serial.readAll(); }
    bool write_to_arduino(const QByteArray &command);
    QSerialPort *getserial() { return &serial; }
private:
    QSerialPort serial;
};
