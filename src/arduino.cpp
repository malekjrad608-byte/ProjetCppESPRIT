#include "arduino.h"

Arduino::Arduino()
{
    serial = new QSerialPort;
}

Arduino::~Arduino()
{
    close_arduino();
    delete serial;
}

// Recherche la carte Arduino puis ouvre le port serie
int Arduino::connect_arduino(const QString &portName)
{
    arduino_is_available = false;
    arduino_port_name.clear();

    if (!portName.isEmpty()) {                 // port choisi dans l'interface
        arduino_port_name = portName;
        arduino_is_available = true;
    } else {                                   // recherche automatique (comme l'atelier)
        for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
            if (info.hasVendorIdentifier() && info.hasProductIdentifier()) {
                const quint16 v = info.vendorIdentifier();
                const quint16 p = info.productIdentifier();
                if ((v == arduino_uno_vendor_id && p == arduino_uno_product_id) || v == ch340_vendor_id) {
                    arduino_port_name = info.portName();
                    arduino_is_available = true;
                    break;
                }
            }
        }
    }
    if (!arduino_is_available)
        return -1;                             // carte introuvable

    serial->setPortName(arduino_port_name);
    if (!serial->open(QSerialPort::ReadWrite))
        return 1;                              // port occupe (ex. moniteur serie ouvert)

    serial->setBaudRate(QSerialPort::Baud9600);       // meme vitesse que Serial.begin(9600)
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);
    return 0;
}

int Arduino::close_arduino()
{
    if (serial->isOpen()) {
        serial->close();
        return 0;
    }
    return 1;
}

// OUTPUT (Emna) : Qt -> Arduino
int Arduino::write_to_arduino(const QByteArray &d)
{
    if (!serial->isWritable())
        return 1;
    return serial->write(d) == d.size() ? 0 : 1;
}

// INPUT (Rawand) : Arduino -> Qt  (pas utilise par la partie OUTPUT)
QByteArray Arduino::read_from_arduino()
{
    if (serial->isReadable())
        data = serial->readAll();
    else
        data.clear();
    return data;
}
