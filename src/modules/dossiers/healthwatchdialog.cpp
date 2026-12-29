#include "healthwatchdialog.h"
#include "emailservice.h"
#include "appointment.h"
#include "treatmentadvisor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QTextBrowser>
#include <QMessageBox>
#include <QLocale>
#include <QMap>
#include <utility>

namespace {
enum Col { CNiveau, CType, CDiag, CTraitement, CAnimaux, CPeriode, CCount };

// Traitements proposés pour la maladie (historique des dossiers, sinon base de connaissances) : à valider par le vétérinaire
QStringList traitementsProposes(const HealthAlert &a, const QVector<MedicalRecord> &records)
{
    QStringList noms;
    const QList<TreatmentSuggestion> l = TreatmentAdvisor::suggerer(a.diagnostic, a.especes.value(0), QString(), QString(),
                                                                    records, {}, QString(), 3);
    for (const TreatmentSuggestion &t : l)
        noms << t.nom;
    return noms;
}
}

HealthWatchDialog::HealthWatchDialog(const QVector<MedicalRecord> &records, QWidget *parent)
    : QDialog(parent), m_records(records)
{
    setWindowTitle("Veille sanitaire");
    resize(1100, 640);

    m_alerts = HealthWatch::analyser(records);
    m_sms = new EmailService(this);
    connect(m_sms, &EmailService::finished, this, [this](const QString &, bool ok, bool simulated, const QString &info) {
        if (ok && !simulated) {
            ++m_smsOk;
        } else {                                   // jamais compté comme envoyé si ce n'est pas un vrai envoi
            ++m_smsFail;
            if (m_smsError.isEmpty()) m_smsError = info;
        }
        if (--m_smsPending <= 0)
            m_status->setText(QString("E-mails de prévention : %1 envoyé(s), %2 échec(s).%3")
                                  .arg(m_smsOk).arg(m_smsFail)
                                  .arg(m_smsError.isEmpty() ? QString() : " Dernière erreur : " + m_smsError));
    });

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    int eleve = 0;
    for (const HealthAlert &a : std::as_const(m_alerts)) if (a.level == HealthAlert::Eleve) ++eleve;
    auto *title = new QLabel(m_alerts.isEmpty()
        ? QString::fromUtf8("✅  Aucune alerte sanitaire pour le moment")
        : QString::fromUtf8("🩺  %1 alerte(s) sanitaire(s) dont %2 de niveau élevé").arg(m_alerts.size()).arg(eleve));
    title->setObjectName("statisticsTitle");
    root->addWidget(title);

    auto *sub = new QLabel(QString("Détection automatique à partir des diagnostics : récidive d'un même animal (%1 passages ou plus en "
                                   "6 mois), foyer possible (%2 animaux ou plus avec le même diagnostic en %3 jours) et maladie "
                                   "fréquente (%2 animaux ou plus, toutes dates). "
                                   "Aide à la décision : à valider par le vétérinaire.")
                               .arg(HealthWatch::kRecidiveMin).arg(HealthWatch::kFoyerMin).arg(HealthWatch::kFoyerJours));
    sub->setObjectName("statisticsSubtitle");
    sub->setWordWrap(true);
    root->addWidget(sub);

    m_table = new QTableWidget(m_alerts.size(), CCount);
    m_table->setObjectName("statisticsTable");
    m_table->setHorizontalHeaderLabels({"Niveau", "Type", "Diagnostic", "Traitement", "Animaux concernés", "Période"});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(CAnimaux, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(CTraitement, QHeaderView::Stretch);
    m_table->setWordWrap(true);
    m_table->setMaximumHeight(220);

    const QLocale fr(QLocale::French);
    for (int i = 0; i < m_alerts.size(); ++i) {
        const HealthAlert &a = m_alerts[i];
        auto *niveau = new QTableWidgetItem(a.level == HealthAlert::Eleve ? QString::fromUtf8("🔴 Élevé") : QString::fromUtf8("🟠 Attention"));
        QFont f = niveau->font(); f.setBold(true); niveau->setFont(f);
        niveau->setForeground(a.level == HealthAlert::Eleve ? QColor("#C45458") : QColor("#B9781A"));
        m_table->setItem(i, CNiveau, niveau);
        m_table->setItem(i, CType, new QTableWidgetItem(a.type == HealthAlert::Foyer ? "Foyer possible"
            : a.type == HealthAlert::Frequente ? "Maladie fréquente" : "Récidive"));
        m_table->setItem(i, CDiag, new QTableWidgetItem(a.diagnostic));
        {
            QStringList courts;                       // dans le tableau : uniquement les noms des traitements
            for (const QString &t : a.traitements)
                courts << t.section(QString::fromUtf8(" — "), 0, 0);
            const bool propose = courts.isEmpty();
            if (propose)
                courts = traitementsProposes(a, m_records);
            auto *tr = new QTableWidgetItem(courts.isEmpty() ? QString::fromUtf8("Non renseigné")
                                            : (propose ? QString::fromUtf8("Proposé : ") : QString()) + courts.join(" ; "));
            if (courts.isEmpty()) tr->setForeground(QColor("#8A8A8A"));
            tr->setToolTip(propose ? QString::fromUtf8("Proposition à valider par le vétérinaire") : a.traitements.join("\n"));
            m_table->setItem(i, CTraitement, tr);
        }
        m_table->setItem(i, CAnimaux, new QTableWidgetItem(a.animaux.join(", ")));
        m_table->setItem(i, CPeriode, new QTableWidgetItem(QString("%1 → %2")
            .arg(fr.toString(a.dates.first(), "dd/MM/yyyy"), fr.toString(a.dates.last(), "dd/MM/yyyy"))));
        m_table->setRowHeight(i, 54);          // deux lignes : traitements et animaux
    }
    root->addWidget(m_table);

    m_details = new QTextBrowser;
    root->addWidget(m_details, 1);

    m_status = new QLabel;
    m_status->setObjectName("statisticsSubtitle");
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    auto *btnClose = new QPushButton("Fermer");
    btnClose->setObjectName("outlineButton");
    auto *btnSms = new QPushButton(QString::fromUtf8("📩  Prévenir les propriétaires (e-mail)"));
    btnSms->setObjectName("primaryButton");
    buttons->addWidget(btnClose);
    buttons->addWidget(btnSms);
    root->addLayout(buttons);

    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnSms, &QPushButton::clicked, this, &HealthWatchDialog::onSendSms);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &HealthWatchDialog::onSelectionChanged);

    // le médecin a vu les alertes : elles ne réapparaissent plus en popup (sauf nouveau cas)
    HealthWatch::marquerVues(m_alerts);

    if (!m_alerts.isEmpty())
        m_table->selectRow(0);
    else
    {
        QString html = "<p>Aucune récidive ni foyer détecté dans les dossiers récents.</p>";
        const QStringList suivies = HealthWatch::maladiesSuivies(records);
        html += "<p>" + HealthWatch::bilan(records).join("\n").toHtmlEscaped().replace("\n", "<br>") + "</p>";
        if (!suivies.isEmpty()) {
            html += QString("<p><b>Maladies dans les dossiers</b> (alerte à partir de %1 animaux différents) :</p><ul>")
                        .arg(HealthWatch::kFoyerMin);
            for (const QString &s : suivies)
                html += "<li>" + s.toHtmlEscaped() + "</li>";
            html += "</ul>";
        }
        m_details->setHtml(html);
    }
}

void HealthWatchDialog::onSelectionChanged()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_alerts.size())
        return;
    const HealthAlert &a = m_alerts[row];
    const QLocale fr(QLocale::French);

    QString dates;
    for (const QDate &d : a.dates)
        dates += fr.toString(d, "dd/MM/yyyy") + " · ";
    dates.chop(3);

    QString html = QString("<h3>%1</h3>").arg(a.resume.toHtmlEscaped());
    html += "<p><b>Diagnostic :</b> " + a.diagnostic.toHtmlEscaped() + "<br>";
    html += "<b>Espèce(s) :</b> " + a.especes.join(", ").toHtmlEscaped() + "<br>";
    html += "<b>Dates des consultations :</b> " + dates + "</p>";
    html += "<h3>Traitement pour cette maladie</h3>";
    if (!a.traitements.isEmpty()) {
        html += "<p><b>Enregistré dans les dossiers :</b></p><ul>";
        for (const QString &t : a.traitements)
            html += "<li>" + t.toHtmlEscaped() + "</li>";
        html += "</ul>";
    }
    {
        const QStringList prop = traitementsProposes(a, m_records);
        if (!prop.isEmpty()) {
            html += "<p><b>Traitement habituel proposé :</b> " + prop.join(" · ").toHtmlEscaped()
                    + "<br><i>Proposition à valider par le vétérinaire (historique des dossiers, sinon base de connaissances).</i></p>";
        } else if (a.traitements.isEmpty()) {
            html += "<p><i>Aucun traitement connu pour cette maladie.</i></p>";
        }
    }
    html += "<p><b>Animaux concernés :</b></p><ul>";
    for (const QString &n : a.animaux)
        html += "<li>" + n.toHtmlEscaped() + "</li>";
    html += "</ul>";
    html += "<h3>Pistes à valider</h3><p>" + a.conseil.toHtmlEscaped() + "</p>";
    m_details->setHtml(html);
}

void HealthWatchDialog::onSendSms()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_alerts.size()) {
        QMessageBox::information(this, "E-mail", "Sélectionnez d'abord une alerte.");
        return;
    }
    const HealthAlert &a = m_alerts[row];

    // Pas de service e-mail configuré : on n'envoie rien et on ne prétend pas avoir envoyé.
    if (!m_sms->isConfigured()) {
        m_status->setText("Aucun e-mail envoyé : service e-mail non configuré.");
        QMessageBox::warning(this, "E-mail non configuré",
            "Aucun service e-mail n'est configuré : aucun e-mail n'a été envoyé.\n\n"
            "Définissez les variables d'environnement ANIWORLD_BREVO_KEY (clé API Brevo) et "
            "ANIWORLD_EMAIL_FROM (expéditeur validé dans Brevo), puis relancez l'application.");
        return;
    }

    // Un e-mail par adresse de propriétaire : plusieurs animaux d'un même foyer sont regroupés.
    struct Envoi { QString tel, texte, ref; };
    QMap<QString, QStringList> animauxParTelephone;
    int sansNumero = 0;
    for (int i = 0; i < a.idAnimaux.size(); ++i) {
        const QString tel = EmailService::normalizeEmail(RdvManager::dernierEmail(a.idAnimaux[i], m_records));
        if (tel.isEmpty()) { ++sansNumero; continue; }
        QString nom = a.animaux[i];
        const int parenthese = nom.lastIndexOf(" (");
        if (parenthese >= 0) nom = nom.left(parenthese);
        if (!animauxParTelephone[tel].contains(nom))
            animauxParTelephone[tel].append(nom);
    }
    QList<Envoi> envois;
    for (auto it = animauxParTelephone.cbegin(); it != animauxParTelephone.cend(); ++it) {
        const QString noms = it.value().join(", ");
        const QString texte = a.type == HealthAlert::Foyer
            ? QString::fromUtf8("Plusieurs cas de %1 ont été signalés à la clinique. Surveillez : %2 (isolement des animaux malades, hygiène) "
                              "et contactez-nous au moindre symptôme.").arg(a.diagnostic, noms)
            : a.type == HealthAlert::Frequente
            ? QString::fromUtf8("Plusieurs cas de %1 ont été suivis à la clinique. Surveillez : %2 "
                              "et contactez-nous si les symptômes reviennent.").arg(a.diagnostic, noms)
            : QString::fromUtf8("%1 a déjà été soigné plusieurs fois pour %2. Merci de prendre rendez-vous pour un contrôle "
                              "approfondi.").arg(noms, a.diagnostic);
        envois.append({ it.key(), texte, QString("VEILLE|%1").arg(it.key()) });
    }
    if (envois.isEmpty()) {
        QMessageBox::warning(this, "E-mail", "Aucune adresse e-mail connue pour les animaux concernés.\n"
                                          "L'adresse est récupérée depuis un rendez-vous ou une vaccination enregistrée pour l'animal.");
        return;
    }
    if (QMessageBox::question(this, "Confirmation",
            QString("Envoyer %1 e-mail(s) de prévention ?%2").arg(envois.size())
                .arg(sansNumero ? QString("\n(%1 animal(aux) sans e-mail seront ignorés)").arg(sansNumero) : QString())) != QMessageBox::Yes)
        return;

    m_smsOk = m_smsFail = 0;
    m_smsError.clear();
    m_smsPending = envois.size();
    for (const Envoi &e : std::as_const(envois))
        m_sms->send(e.tel, e.texte, e.ref);
}
