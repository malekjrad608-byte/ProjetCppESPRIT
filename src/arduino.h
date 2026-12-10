#pragma once
#include <QByteArray>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QString>

// =====================================================================
//  Classe Arduino (modele de l'atelier) : toute la communication serie
//  entre Qt et la carte Arduino passe par cette classe.
//
//   connect_arduino()   : cherche la carte et ouvre le port (9600 bauds)
//   write_to_arduino()  : envoie des donnees a l'Arduino   (OUTPUT - Emna)
//   read_from_arduino() : lit les donnees de l'Arduino     (INPUT  - Rawand)
//   close_arduino()     : ferme le port
// =====================================================================
class Arduino
{
public:
    Arduino();
    ~Arduino();

    // portName vide : recherche automatique de la carte (vendor id / product id)
    // retour : 0 = connecte, 1 = port trouve mais impossible a ouvrir, -1 = carte introuvable
    int connect_arduino(const QString &portName = QString());
    int close_arduino();                          // 0 = ferme, 1 = deja ferme
    int write_to_arduino(const QByteArray &d);    // 0 = envoye, 1 = port ferme ou erreur
    QByteArray read_from_arduino();               // donnees recues (vide si rien)

    QSerialPort *getserial() { return serial; }
    QString getarduino_port_name() const { return arduino_port_name; }
    bool estConnecte() const { return serial->isOpen(); }

private:
    QSerialPort *serial;
    // identifiants USB de l'Arduino Uno (officiel) et des clones CH340
    static const quint16 arduino_uno_vendor_id  = 9025;   // 0x2341
    static const quint16 arduino_uno_product_id = 67;     // 0x0043
    static const quint16 ch340_vendor_id        = 6790;   // 0x1A86
    QString arduino_port_name;
    bool arduino_is_available = false;
    QByteArray data;
};
