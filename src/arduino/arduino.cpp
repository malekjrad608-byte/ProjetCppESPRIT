#include "arduino.h"

QString Arduino::deviceKey(const QSerialPortInfo &port) {
    const auto serial = port.serialNumber();
    return QStringLiteral("%1/%2/%3").arg(port.vendorIdentifier()).arg(port.productIdentifier())
        .arg(serial.isEmpty() ? port.portName() : serial);
}

bool Arduino::isUno(const QSerialPortInfo &port) {
    return (port.vendorIdentifier() == 0x2341 || port.vendorIdentifier() == 0x2a03)
        && (port.productIdentifier() == 0x0043 || port.productIdentifier() == 0x0001);
}

bool Arduino::connect_arduino(const QString &portName) {
    serial.setPortName(portName);
    serial.setBaudRate(QSerialPort::Baud9600);
    serial.setDataBits(QSerialPort::Data8);
    serial.setParity(QSerialPort::NoParity);
    serial.setStopBits(QSerialPort::OneStop);
    serial.setFlowControl(QSerialPort::NoFlowControl);
    return serial.open(QIODevice::ReadWrite);
}

bool Arduino::write_to_arduino(const QByteArray &command) {
    return serial.isWritable() && serial.write(command) == command.size();
}
