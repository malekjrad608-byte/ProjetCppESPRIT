#include "appelservice.h"
#include "arduino/arduinousbbadge.h"
#include "ui/design.h"
#include <QApplication>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QSystemTrayIcon>
#include <QVBoxLayout>

AppelService::AppelService(ArduinoUsbBadge *badge, QWidget *fenetre)
    : QObject(fenetre), m_badge(badge), m_fenetre(fenetre), m_dialogue(new QDialog(fenetre)) {
    m_dialogue->setObjectName("appelServiceDialog");
    m_dialogue->setWindowTitle("Sélection du service");
    Design::applyTheme(m_dialogue);
    auto *layout = new QVBoxLayout(m_dialogue);
    m_services = new QListWidget(m_dialogue);
    m_services->addItems(Design::categories().mid(0, 5));
    layout->addWidget(new QLabel("Bouton 1 : suivant | Bouton 2 : confirmer"));
    layout->addWidget(m_services);
    m_dialogue->resize(480, 300);
    m_minuterie.setInterval(1000);
    connect(&m_minuterie, &QTimer::timeout, this, &AppelService::connecterCarte);
    connect(m_badge, &ArduinoUsbBadge::boardAttached, this, &AppelService::connecterCarte);
    connect(m_carte.getserial(), &QSerialPort::readyRead, this, &AppelService::lire);
}

void AppelService::setActif(bool actif) {
    if (m_actif == actif) return;
    m_actif = actif;
    if (actif) {
        m_minuterie.start();
        return;
    }
    m_minuterie.stop();
    m_carte.close_arduino();
    m_tampon.clear();
    m_dialogue->hide();
}

void AppelService::connecterCarte() {
    if (!m_actif) return;
    const QString port = m_badge->detectedPort();
    if (port.isEmpty() || m_carte.getserial()->portName() != port) {
        m_carte.close_arduino();
        m_tampon.clear();
    }
    if (!port.isEmpty() && !m_carte.getserial()->isOpen()) m_carte.connect_arduino(port);
}

void AppelService::lire() {
    m_tampon += m_carte.read_from_arduino();
    while (m_tampon.contains('\n')) {
        const int fin = m_tampon.indexOf('\n');
        const QByteArray commande = m_tampon.left(fin).trimmed();
        m_tampon.remove(0, fin + 1);
        traiterCommande(commande);
    }
}

void AppelService::traiterCommande(const QByteArray &commande) {
    if (!m_actif || QApplication::activeModalWidget()) return;
    if (commande == "NEXT") {
        if (m_dialogue->isVisible()) {
            m_services->setCurrentRow((m_services->currentRow() + 1) % m_services->count());
            return;
        }
        m_services->setCurrentRow(0);
        m_dialogue->show();
        m_dialogue->raise();
        m_dialogue->activateWindow();
    } else if (commande == "CONFIRM" && m_dialogue->isVisible() && m_services->currentItem()) {
        m_dialogue->hide();
        alerter(m_services->currentItem()->text());
    }
}

void AppelService::alerter(const QString &service) {
    const QString message = "Un client demande le service : " + service;
    if (QSystemTrayIcon::isSystemTrayAvailable() && QSystemTrayIcon::supportsMessages()) {
        if (!m_notification) {
            m_notification = new QSystemTrayIcon(QApplication::windowIcon(), this);
            m_notification->setToolTip("ANIWORLD — Services");
        }
        m_notification->show();
        m_notification->showMessage("ANIWORLD — Demande de service", message, QSystemTrayIcon::Information, 10000);
    }
    auto *alerte = new QMessageBox(QMessageBox::Information, "Demande de service", message, QMessageBox::Ok, m_fenetre);
    alerte->setAttribute(Qt::WA_DeleteOnClose);
    alerte->open();
}
