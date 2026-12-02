#ifndef COLDCHAINDIALOG_H
#define COLDCHAINDIALOG_H

#include <QDialog>

class QLabel;
class QComboBox;
class QPushButton;
class QDoubleSpinBox;
class QTableWidget;

// Fenêtre « Frigo vaccins » : température en direct, état Normal / Danger, branchement de l'Arduino,
// simulation pour la démonstration, historique des mesures.
class ColdChainDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ColdChainDialog(QWidget *parent = nullptr);

private slots:
    void rafraichir();
    void onConnecter();
    void onActualiserPorts();
    void onSimuler();

private:
    QLabel *m_temp = nullptr, *m_etat = nullptr, *m_infos = nullptr, *m_message = nullptr, *m_oracle = nullptr;
    QComboBox *m_portIn = nullptr, *m_portOut = nullptr;
    QPushButton *m_btnConnecter = nullptr, *m_btnSilence = nullptr;
    QDoubleSpinBox *m_spinSim = nullptr;
    QTableWidget *m_table = nullptr;
};

#endif // COLDCHAINDIALOG_H
