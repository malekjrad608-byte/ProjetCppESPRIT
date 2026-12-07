#include "scaleweighingdialog.h"
#include <QComboBox>
#include <QDoubleSpinBox>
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
    if (destination->count()) {
        layout->addWidget(new QLabel(tr("À quoi correspond ce poids ?")));
        layout->addWidget(destination);
        layout->addWidget(operation);
    } else {
        destination->hide();
        operation->hide();
    }
    auto *manual = new QHBoxLayout;
    chosen = new QDoubleSpinBox;
    chosen->setObjectName("usbChosenWeight");
    chosen->setDecimals(2);
    chosen->setRange(0.01, 100);
    chosen->setValue(1);
    chosen->setSuffix(" kg");
    sendWeight = new QPushButton(tr("Envoyer le poids choisi à la carte"));
    sendWeight->setObjectName("usbSendWeight");
    manual->addWidget(chosen);
    manual->addWidget(sendWeight);
    layout->addLayout(manual);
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
    lastMeasure = new QLabel(tr("Dernière mesure confirmée : —"), this);
    layout->addWidget(lastMeasure);
    auto *actions = new QDialogButtonBox(this);
    tare = actions->addButton(tr("Tarer"), QDialogButtonBox::ActionRole);
    measure = actions->addButton(tr("Mesurer"), QDialogButtonBox::ActionRole);
    use = actions->addButton(tr("Utiliser dans le formulaire"), QDialogButtonBox::ActionRole);
    use->setObjectName("usbUseWeight");
    use->setVisible(destination->count() > 0);
    connect(use, &QPushButton::clicked, this, &QDialog::accept);
    connect(chosen, &QDoubleSpinBox::valueChanged, this, [this] {
        confirmed = 0;
        awaited = 0;
        use->setEnabled(false);
        weight->setText("— kg");
    });
    connect(sendWeight, &QPushButton::clicked, this, [this] {
        awaited = qRound(chosen->value() * 100);
        confirmed = 0;
        use->setEnabled(false);
        if (!board.write_to_arduino("W," + QByteArray::number(awaited) + "\n"))
            resetReading(tr("Échec de l’envoi sur le port série."));
    });
    actions->addButton(tr("Fermer"), QDialogButtonBox::RejectRole);
    layout->addWidget(actions);
    connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto send = [this](const QByteArray &command) {
        if (!board.write_to_arduino(command))
            state->setText(tr("Échec de l’envoi : %1").arg(board.getserial()->errorString()));
    };
    connect(tare, &QPushButton::clicked, this, [send]{ send("T"); });
    connect(measure, &QPushButton::clicked, this, [send]{ send("M"); });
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
            preferredDevice = Arduino::deviceKey(port);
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
        const QString key = Arduino::deviceKey(port);
        if (!preferredDevice.isEmpty() && key == preferredDevice) {
            candidates = {port.portName()};
            break;
        }
        if (Arduino::isUno(port) || key == saved) candidates << port.portName();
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
    confirmed = 0;
    awaited = 0;
    use->setEnabled(false);
    sendWeight->setEnabled(false);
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
    if (line == "READY,USB_WEIGHT") {
        if (!sendWeight->isEnabled()) state->setText(tr("Carte seule prête. Choisissez le poids puis envoyez-le."));
        sendWeight->setEnabled(true);
        timeout.start();
        return;
    }
    if (line.startsWith("USB_KG,")) {
        bool ok = false;
        const double kg = line.mid(7).toDouble(&ok);
        if (!ok || !std::isfinite(kg) || kg <= 0 || kg > 100 || awaited != qRound(kg * 100)) return;
        confirmed = kg;
        awaited = 0;
        weight->setText(QLocale().toString(kg, 'f', 2) + " kg");
        lastMeasure->setText(tr("Poids saisi dans Qt et confirmé par la carte USB."));
        use->setEnabled(true);
        return;
    }
    if (line == "EVENT,TARE") {
        resetReading(tr("Tare effectuée."));
        return;
    }
    if (line == "EVENT,NOT_READY") {
        state->setText(tr("Attendez un poids stable entre 0 et 5 kg."));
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
    const QString value = QLocale().toString(kg, 'f', 3) + " kg";
    if (measured) {
        if (kg > 0 && kg <= 5) { confirmed = kg; use->setEnabled(true); }
        if (kg > 0 && kg <= 5) lastMeasure->setText(tr("Dernière mesure confirmée : %1").arg(value));
        return;
    }
    timeout.start();
    weight->setText(value);
    tare->setEnabled(true);
    const bool stable = fields[2] == "STABLE";
    measure->setEnabled(stable && kg > 0 && kg <= 5);
    if (kg < 0) state->setText(tr("Refaites la tare."));
    else if (kg == 0) state->setText(tr("Posez un objet."));
    else if (kg > 5) state->setText(tr("Capacité de 5 kg dépassée."));
    else state->setText(stable ? tr("Poids stable.") : tr("Stabilisation…"));
}

bool ScaleWeighingDialog::forStock() const { return destination->currentData().toBool(); }

bool ScaleWeighingDialog::forExisting() const { return operation->currentIndex() == 1; }
