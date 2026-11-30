#include "scaleweighingdialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>

ScaleWeighingDialog::ScaleWeighingDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Balance Arduino"));
    auto *layout = new QVBoxLayout(this);
    auto *portRow = new QHBoxLayout;
    ports = new QComboBox(this);
    ports->setAccessibleName(tr("Port série"));
    refresh = new QPushButton(tr("Actualiser"), this);
    connection = new QPushButton(tr("Connecter"), this);
    portRow->addWidget(ports, 1);
    portRow->addWidget(refresh);
    portRow->addWidget(connection);
    layout->addLayout(portRow);
    layout->addWidget(new QLabel(tr("Poids en direct"), this));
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
    actions->addButton(tr("Fermer"), QDialogButtonBox::RejectRole);
    layout->addWidget(actions);
    connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(refresh, &QPushButton::clicked, this, &ScaleWeighingDialog::refreshPorts);
    connect(connection, &QPushButton::clicked, this, &ScaleWeighingDialog::togglePort);
    auto send = [this](const QByteArray &command) {
        if (!board.write_to_arduino(command))
            state->setText(tr("Échec de l’envoi : %1").arg(board.getserial()->errorString()));
    };
    connect(tare, &QPushButton::clicked, this, [send]{ send("T"); });
    connect(measure, &QPushButton::clicked, this, [send]{ send("M"); });
    connect(board.getserial(), &QIODevice::readyRead, this, [this]{ receive(board.read_from_arduino()); });
    connect(board.getserial(), &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        if (error == QSerialPort::ResourceError && board.getserial()->isOpen()) {
            togglePort();
            state->setText(tr("Connexion perdue. Rebranchez la carte puis actualisez les ports."));
        }
    });
    timeout.setSingleShot(true);
    timeout.setInterval(3000);
    connect(&timeout, &QTimer::timeout, this, [this]{ resetReading(tr("Aucune lecture du capteur. Vérifiez le branchement et le programme de la carte.")); });
    refreshPorts();
    // Comme dans l'atelier, ouvrir automatiquement une Uno identifiée sans ambiguïté.
    if (ports->currentIndex() >= 0 && ports->currentData(Qt::UserRole + 1).toBool()) togglePort();
}

void ScaleWeighingDialog::refreshPorts() {
    const auto previous = ports->currentData();
    ports->clear();
    int uno = -1, unoCount = 0;
    for (const auto &port : QSerialPortInfo::availablePorts()) {
        ports->addItem(port.portName() + "  " + port.description(), port.portName());
        if (Arduino::isUno(port)) { uno = ports->count() - 1; ++unoCount; }
    }
    if (unoCount == 1) {
        ports->setItemData(uno, true, Qt::UserRole + 1);
        ports->setCurrentIndex(uno);
    } else if (ports->findData(previous) >= 0) {
        ports->setCurrentIndex(ports->findData(previous));
    }
    connection->setEnabled(ports->count() > 0);
    resetReading(ports->count() ? tr("Choisissez le port de la balance.") : tr("Branchez l’Arduino en USB puis cliquez sur Actualiser."));
}

void ScaleWeighingDialog::togglePort() {
    timeout.stop();
    pending.clear();
    discardLine = false;
    if (board.getserial()->isOpen()) {
        board.close_arduino();
    } else if (!board.connect_arduino(ports->currentData().toString())) {
        resetReading(tr("Port indisponible : %1").arg(board.getserial()->errorString()));
        return;
    }
    const bool open = board.getserial()->isOpen();
    connection->setText(open ? tr("Déconnecter") : tr("Connecter"));
    refresh->setEnabled(!open);
    ports->setEnabled(!open);
    resetReading(open ? tr("En attente du poids…") : tr("Balance déconnectée."));
    if (open) timeout.start();
}

void ScaleWeighingDialog::resetReading(const QString &message) {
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
    if (line == "EVENT,NOT_READY") {
        state->setText(tr("Attendez un poids stable entre 0 et 5 kg."));
        return;
    }
    const auto fields = line.split(',');
    const bool live = fields.size() == 3 && fields[0] == "WEIGHT_KG"
        && (fields[2] == "STABLE" || fields[2] == "MOVING");
    const bool confirmed = fields.size() == 2 && fields[0] == "MEASURE_KG";
    if (!live && !confirmed) return;
    bool ok = false;
    const double kg = fields[1].toDouble(&ok);
    if (!ok || !std::isfinite(kg)) return;
    const QString value = QLocale().toString(kg, 'f', 3) + " kg";
    if (confirmed) {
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
