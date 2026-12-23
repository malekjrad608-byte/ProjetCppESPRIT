#include "arduinorfid.h"

#include <QDebug>

ArduinoRfid::ArduinoRfid()
    : serial(new QSerialPort)
{
}

ArduinoRfid::~ArduinoRfid()
{
    close_arduino();
    delete serial;
}

QString ArduinoRfid::getarduino_port_name() const
{
    return arduino_port_name;
}

QSerialPort *ArduinoRfid::getserial() const
{
    return serial;
}

int ArduinoRfid::connect_arduino(const QString &portName)
{
    close_arduino();
    arduino_port_name.clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    QSerialPortInfo selectedPort;
    bool found = false;

    // 1) Port choisi explicitement depuis l'interface.
    if (!portName.trimmed().isEmpty()) {
        for (const QSerialPortInfo &info : ports) {
            if (info.portName().compare(portName.trimmed(), Qt::CaseInsensitive) == 0) {
                selectedPort = info;
                found = true;
                break;
            }
        }
    } else {
        // 2) Detection automatique Arduino UNO (VID/PID officiel).
        for (const QSerialPortInfo &info : ports) {
            const bool unoOfficial =
                info.hasVendorIdentifier() && info.hasProductIdentifier()
                && info.vendorIdentifier() == 0x2341
                && (info.productIdentifier() == 0x0043
                    || info.productIdentifier() == 0x0001);

            const QString description = info.description();
            const bool commonUsbArduino =
                description.contains("Arduino", Qt::CaseInsensitive)
                || description.contains("CH340", Qt::CaseInsensitive)
                || description.contains("USB Serial", Qt::CaseInsensitive)
                || description.contains("CP210", Qt::CaseInsensitive);

            if (unoOfficial || commonUsbArduino) {
                selectedPort = info;
                found = true;
                break;
            }
        }
    }

    if (!found) {
        qDebug() << "Arduino : aucun port detecte. Ports disponibles :";
        for (const QSerialPortInfo &info : ports)
            qDebug() << info.portName() << info.description();
        return -1;
    }

    arduino_port_name = selectedPort.portName();
    serial->setPort(selectedPort);

    if (!serial->open(QIODevice::ReadWrite)) {
        qDebug() << "Arduino : ouverture impossible sur" << arduino_port_name
                 << serial->errorString();
        return 1;
    }

    // Parametres conformes a l'Atelier : 9600 bauds, 8 bits, sans parite, 1 stop.
    serial->setBaudRate(QSerialPort::Baud9600);
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);
    serial->setReadBufferSize(4096);
    serial->clear(QSerialPort::AllDirections);

    qDebug() << "Arduino connecte sur" << arduino_port_name;
    return 0;
}

int ArduinoRfid::close_arduino()
{
    if (serial && serial->isOpen()) {
        serial->close();
        return 0;
    }
    return 1;
}

QByteArray ArduinoRfid::read_from_arduino()
{
    if (serial && serial->isOpen() && serial->isReadable())
        return serial->readAll();

    return QByteArray();
}

void ArduinoRfid::write_to_arduino(const QByteArray &data)
{
    if (serial && serial->isOpen() && serial->isWritable()) {
        serial->write(data);
        serial->flush();
    } else {
        qDebug() << "Arduino : port serie non disponible pour l'envoi.";
    }
}
