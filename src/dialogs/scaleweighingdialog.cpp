#include "scaleweighingdialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>
#include <cmath>

ScaleWeighingDialog::ScaleWeighingDialog(QWidget *parent, bool animal, bool stock, const QString &preferredPort) : QDialog(parent) {
    setWindowTitle(tr("Balance Arduino"));
    auto *layout = new QVBoxLayout(this);
    destination = new QComboBox(this);
    operation = new QComboBox(this);
    operation->setObjectName("weightOperation");
    operation->addItems({tr("Nouvelle fiche"), tr("Fiche existante")});
    destination->setObjectName("weightDestination");
    if (animal) destination->addItem(tr("Poids de l’animal"), false);
    if (stock) destination->addItem(tr("Poids du lot de stock"), true);
    setMinimumWidth(330);
    choices = new QWidget(this);
    auto *options = new QVBoxLayout(choices);
    options->setContentsMargins(0, 0, 0, 0);
    options->addWidget(new QLabel(tr("À quoi correspond ce poids ?")));
    options->addWidget(destination);
    options->addWidget(new QLabel(tr("Où ajouter ce poids ?")));
    options->addWidget(operation);
    choices->hide();
    layout->addWidget(new QLabel(tr("Poids retourné par la carte"), this));
    weight = new QLabel(this);
    auto font = weight->font();
    font.setPointSize(30);
    font.setBold(true);
    weight->setFont(font);
    layout->addWidget(weight);
    state = new QLabel(this);
    state->setWordWrap(true);
    layout->addWidget(state);
    layout->addWidget(choices);
    auto *actions = new QDialogButtonBox(this);
    tare = actions->addButton(tr("Reset"), QDialogButtonBox::ActionRole);
    tare->setObjectName("scaleReset");
    tare->setToolTip(tr("Prendre la prochaine lecture de la balance"));
    measure = actions->addButton(tr("Envoi"), QDialogButtonBox::ActionRole);
    measure->setObjectName("scaleSend");
    confirm = actions->addButton(tr("Continuer"), QDialogButtonBox::ActionRole);
    confirm->setObjectName("scaleConfirm");
    confirm->hide();
    connect(confirm, &QPushButton::clicked, this, [this] {
        if (readingHeld && !choices->isHidden() && destination->currentIndex() >= 0 &&
            operation->currentIndex() >= 0) accept();
    });
    layout->addWidget(actions);
    connect(tare, &QPushButton::clicked, this, [this] {
        resetReading(tr("En attente de la prochaine lecture…"));
        // Discard any partial line that started before Reset.
        discardLine = !pending.isEmpty();
        pending.clear();
    });
    connect(measure, &QPushButton::clicked, this, &ScaleWeighingDialog::sendHeldReading);
    connect(board.getserial(), &QIODevice::readyRead, this, [this]{ receive(board.read_from_arduino()); });
    connect(board.getserial(), &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        if (error == QSerialPort::ResourceError && board.getserial()->isOpen()) {
            timeout.stop();
            board.close_arduino();
            resetReading(tr("Carte déconnectée. Rebranchez-la en USB."));
        }
    });
    timeout.setSingleShot(true);
    timeout.setInterval(3000);
    connect(&timeout, &QTimer::timeout, this, [this]{ resetReading(tr("Aucune lecture du capteur. Vérifiez le branchement et le programme de la carte.")); });
    auto *detection = new QTimer(this);
    connect(detection, &QTimer::timeout, this, &ScaleWeighingDialog::connectAvailableBoard);
    detection->start(1000);
    reconnectIfNeeded(preferredPort);
}

void ScaleWeighingDialog::reconnectIfNeeded(const QString &portName) {
    for (const auto &port : QSerialPortInfo::availablePorts()) {
        if (port.portName() == portName) {
            preferredDevice = ArduinoBalance::deviceKey(port);
            break;
        }
    }
    connectAvailableBoard();
}

void ScaleWeighingDialog::connectAvailableBoard() {
    if (board.getserial()->isOpen()) return;
    QStringList candidates;
    const QString saved = QSettings().value("arduino/usbDevice").toString();
    for (const auto &port : QSerialPortInfo::availablePorts()) {
        if (!port.hasVendorIdentifier() || !port.hasProductIdentifier()) continue;
        const QString key = ArduinoBalance::deviceKey(port);
        if (!preferredDevice.isEmpty() && key == preferredDevice) {
            candidates = {port.portName()};
            break;
        }
        if (ArduinoBalance::isUno(port) || key == saved) candidates << port.portName();
    }
    if (candidates.size() != 1) {
        resetReading(candidates.isEmpty() ? tr("Branchez la carte en USB.") : tr("Branchez une seule carte pour la pesée."));
        return;
    }
    pending.clear();
    discardLine = false;
    if (!board.connect_arduino(candidates.first())) {
        resetReading(tr("Carte indisponible. Fermez toute autre application qui utilise la balance."));
        return;
    }
    resetReading(tr("En attente du poids…"));
    timeout.start();
}

void ScaleWeighingDialog::resetReading(const QString &message) {
    readingHeld = false;
    confirmed = 0;
    choices->hide();
    confirm->hide();
    measure->show();
    weight->setText(QStringLiteral("— kg"));
    state->setText(message);
    tare->setEnabled(false);
    measure->setEnabled(false);
}

void ScaleWeighingDialog::receive(const QByteArray &bytes) {
    for (const char c : bytes) {
        if (c == '\n') {
            if (!discardLine) handleLine(pending.trimmed());
            pending.clear();
            discardLine = false;
        } else if (pending.size() < 96) {
            pending.append(c);
        } else {
            discardLine = true;
        }
    }
}

void ScaleWeighingDialog::handleLine(const QByteArray &line) {
    if (line == "EVENT,TARE") {
        resetReading(tr("Tare effectuée."));
        return;
    }
    if (line == "EVENT,SEND") {
        sendHeldReading();
        return;
    }
    const auto fields = line.split(',');
    const bool live = fields.size() == 3 && fields[0] == "WEIGHT_KG"
        && (fields[2] == "STABLE" || fields[2] == "MOVING");
    const bool measured = fields.size() == 2 && fields[0] == "MEASURE_KG";
    if (!live && !measured) return;
    bool ok = false;
    const double kg = fields[1].toDouble(&ok);
    if (!ok || !std::isfinite(kg)) return;
    timeout.start();
    if (!readingHeld) {
        tare->setEnabled(true);
        if (kg <= 0 || kg > 5) {
            state->setText(tr("En attente d’un poids positif de 5 kg maximum."));
            return;
        }
        readingHeld = true;
        confirmed = kg;
        weight->setText(QLocale().toString(kg, 'f', 3) + " kg");
        measure->setEnabled(true);
        if (live && fields[2] == "MOVING")
            state->setText(tr("Lecture figée pendant une variation."));
        else
            state->setText(tr("Lecture figée."));
    }
    if (measured && kg > 0 && kg <= 5) sendHeldReading();
}

void ScaleWeighingDialog::sendHeldReading() {
    if (!readingHeld || !measure->isEnabled() || result() == QDialog::Accepted) return;
    if (!destination->count()) {
        state->setText(tr("L’accès aux dossiers médicaux ou au stock est requis pour transférer ce poids."));
        return;
    }
    if (!choices->isHidden()) return;
    choices->show();
    measure->hide();
    confirm->show();
    destination->setFocus();
    adjustSize();
}

bool ScaleWeighingDialog::forStock() const { return destination->currentData().toBool(); }

bool ScaleWeighingDialog::forExisting() const { return operation->currentIndex() == 1; }
