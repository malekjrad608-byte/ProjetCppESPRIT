#include "arduinousbbadge.h"
#include "arduinobalance.h"
#include <QMenu>
#include <QSettings>
#include <QStyle>

namespace {

bool usbSerial(const QSerialPortInfo &port) {
    return port.hasVendorIdentifier() && port.hasProductIdentifier();
}
}

ArduinoUsbBadge::ArduinoUsbBadge(QWidget *parent) : QToolButton(parent), choices(new QMenu(this)) {
    setObjectName("arduinoUsbBadge");
    setPopupMode(QToolButton::InstantPopup);
    setStyleSheet(QStringLiteral(
        "QToolButton#arduinoUsbBadge{background:#eef2f3;color:#455963;border:0;border-radius:7px;padding:7px 11px;}"
        "QToolButton#arduinoUsbBadge[usbState='connected']{background:#e1f3e9;color:#195c3b;}"
        "QToolButton#arduinoUsbBadge[usbState='select']{background:#fff1d7;color:#74480a;}"));
    timer.setInterval(1000);
    connect(&timer,&QTimer::timeout,this,&ArduinoUsbBadge::refresh);
    connect(choices,&QMenu::aboutToShow,this,[this] {
        choices->clear();
        for (const auto &port : QSerialPortInfo::availablePorts()) {
            if (!usbSerial(port) || ArduinoBalance::isUno(port)) continue;
            auto *action = choices->addAction(tr("Mon Arduino : %1 %2").arg(port.portName(),port.description()));
            connect(action,&QAction::triggered,this,[this,key=ArduinoBalance::deviceKey(port)] {
                QSettings().setValue("arduino/usbDevice",key);
                refresh();
            });
        }
    });
}

void ArduinoUsbBadge::showEvent(QShowEvent *event) {
    QToolButton::showEvent(event);
    refresh();
    timer.start();
}

void ArduinoUsbBadge::hideEvent(QHideEvent *event) {
    timer.stop();
    detected.clear();
    QToolButton::hideEvent(event);
}

void ArduinoUsbBadge::refresh() {
    QStringList connected;
    bool hasUsbPort = false;
    const auto saved = QSettings().value("arduino/usbDevice").toString();
    for (const auto &port : QSerialPortInfo::availablePorts()) {
        if (!usbSerial(port)) continue;
        hasUsbPort = true;
        if (ArduinoBalance::isUno(port) || ArduinoBalance::deviceKey(port) == saved) connected.append(port.portName());
    }
    connected.sort();
    const QString unique = connected.size() == 1 ? connected.first() : QString();
    const bool attached = !unique.isEmpty() && detected != unique;
    detected = unique;
    if (attached) emit boardAttached();
    const QString state = !connected.isEmpty() ? "connected" : (hasUsbPort ? "select" : "absent");
    if (property("usbState").toString() != state) {
        setProperty("usbState",state);
        style()->unpolish(this);
        style()->polish(this);
        setMenu(state == "select" ? choices : nullptr);
    }
    if (!connected.isEmpty()) {
        setText(tr("Arduino connecté"));
        setToolTip(tr("Carte détectée sur le port USB."));
    } else if (hasUsbPort) {
        setText(tr("Identifier l’Arduino"));
        setToolTip(tr("Sélectionnez le port USB de votre carte compatible."));
    } else {
        setText(tr("Arduino déconnecté"));
        setToolTip(tr("Branchez la carte avec un câble USB de données."));
    }
}
