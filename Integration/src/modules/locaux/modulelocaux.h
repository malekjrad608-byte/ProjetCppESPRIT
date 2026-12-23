#pragma once
#include <QWidget>

class LocalRepository;
class PawBurst;

// Accueille PageLocaux dans l'application integree : feuille de style, donnees
// et animation des pattes (ce que faisait la fenetre de test du module).
class ModuleLocaux : public QWidget
{
    Q_OBJECT
public:
    explicit ModuleLocaux(QWidget *parent = nullptr);
    ~ModuleLocaux() override;
    void actualiser();                    // relit la table LOCAL
    static void activerAnimations(bool actif);

protected:
    bool eventFilter(QObject *obj, QEvent *e) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    LocalRepository *m_repo;
    PawBurst *m_paws = nullptr;
};
