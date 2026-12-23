#pragma once
#include <QHash>
#include <QList>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QWidget>
#include <functional>
#include "local.h"
#include "arduinolcd.h"
#include "plandialog.h"

class CardGrid;
class ClinicMap;
class DetailPanel;
class LocalRepository;
class QComboBox;
class QLabel;
class QLayout;
class QLineEdit;
class QScrollArea;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QTimer;
class Toast;

// Page "Gestion des locaux" (a integrer dans le QStackedWidget de l'application)
class PageLocaux : public QWidget
{
    Q_OBJECT
public:
    explicit PageLocaux(LocalRepository *repo, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    // construction
    QLayout *buildHeader();
    QLayout *buildTools();
    QLayout *buildBody();
    QPushButton *makeButton(const QString &text, const QString &icon, const char *role);
    QPushButton *makeChip(const char *tone);

    // donnees affichees
    QList<Local> filteredSorted() const;
    void refresh(bool playIntro);
    void updateTempAlert();           // bande rouge : salles hors de leur intervalle
    void updateTable(const QList<Local> &list);
    void updateChips();
    void updateQueryHint();
    void setView(int index);          // 0 = cartes, 1 = liste

    // filtres
    void resetFilters();
    void toggleChip(int kw);          // pastille = raccourci de recherche

    // selection
    void onCardClicked(int id);
    void selectRoom(int id);          // selectionne meme si un filtre le cache
    void showDetail();

    // CRUD + actions metier
    void addLocal();
    void editSelected();
    void deleteSelected();
    void modifySelected(const std::function<bool(Local &)> &fn);

    // fonctionnalites avancees
    void openPlan();
    void openSmartAssign();
    void exportPdf();

    LocalRepository *m_repo;
    int m_selectedId = 0;

    // en-tete
    QPushButton *m_chipAvail;
    QPushButton *m_chipOcc;
    QPushButton *m_chipOos;
    QPushButton *m_chipDirty;
    QPushButton *m_btnSmart;
    QPushButton *m_btnAdd;
    QPushButton *m_btnPdf;
    QPushButton *m_btnMap;
    QPushButton *m_btnStats;
    QPushButton *m_btnLcd;
    QPushButton *m_tempAlert = nullptr;
    QPointer<LcdDialog> m_lcd;
    bool m_lcdOuverte = false;

    // filtres
    QLineEdit *m_search;
    QComboBox *m_sortCombo;
    QLabel *m_count;
    QLabel *m_queryHint;
    QScrollArea *m_cardScroll;
    QPushButton *m_btnCards;
    QPushButton *m_btnList;

    // corps
    QStackedWidget *m_views;
    CardGrid *m_grid;
    QTableWidget *m_table;
    QLabel *m_empty;
    DetailPanel *m_detail;
    ClinicMap *m_miniMap;
    Toast *m_toast;
    QPointer<PlanDialog> m_plan;

    // tableau
    bool m_updatingTable = false;
    int m_tableSortCol = -1;
    Qt::SortOrder m_tableSortOrder = Qt::AscendingOrder;
};
