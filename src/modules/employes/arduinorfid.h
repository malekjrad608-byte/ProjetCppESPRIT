#ifndef ARDUINO_H
#define ARDUINO_H

#include <QByteArray>
#include <QString>
#include <QSerialPort>
#include <QSerialPortInfo>

// Communication serie PC <-> Arduino selon l'Atelier QT-Arduino.
// Protocole RFID : Arduino envoie "UID:<UID>\\n" a 9600 bauds.
class ArduinoRfid
{
public:
    ArduinoRfid();
    ~ArduinoRfid();

    int connect_arduino(const QString &portName = QString());
    int close_arduino();

    void write_to_arduino(const QByteArray &data);
    QByteArray read_from_arduino();

    QSerialPort *getserial() const;
    QString getarduino_port_name() const;

private:
    QSerialPort *serial;
    QString arduino_port_name;
};

#endif // ARDUINO_H
