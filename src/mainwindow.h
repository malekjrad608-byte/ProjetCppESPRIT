#pragma once
#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QPropertyAnimation>
#include "widgets/dashboardwidget.h"
#include "widgets/servicewidget.h"
#include "auth/accounts.h"

class ArduinoUsbBadge;
class StockWidget;
class AppelService;
class PageEmployes;
class ModuleLocaux;
class PageDossiers;

// Fenetre unique de l'application integree. Numeros des pages (voir Accounts::allows) :
// 0 Tableau de bord, 1 Services, 2 Stock, 3 Employes, 4 Locaux, 5 Dossiers medicaux
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(bool demo=false,QWidget *parent=nullptr);
    void setSignedInUser(const QString &username);
    void setSession(const QString &username,Accounts::Role role);
    Accounts::Role sessionRole() const { return m_role; }
signals:
    void logoutRequested();
public slots:
    void navigate(int page);
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    void creerPage(int page);          // module construit a sa premiere ouverture
    void actualiserPage(int page);     // relit Oracle : voit les changements des autres modules
    void verifierOracle(bool reessayer);
    void positionNavigationMarker(bool animated);
    DashboardWidget *m_dashboard;
    ServiceWidget *m_services;
    QStackedWidget *m_stack;
    QList<QPushButton *> m_navigation;
    QLabel *m_breadcrumb;
    QFrame *m_navigationMarker;
    QPropertyAnimation *m_markerMotion;
    QLabel *m_sessionUser;
    QPushButton *m_logoutButton;
    QLabel *m_headerDate = nullptr;
    QPushButton *m_storageBadge;
    ArduinoUsbBadge *m_usb = nullptr;
    StockWidget *m_stock = nullptr;
    AppelService *m_appelService = nullptr;
    PageEmployes *m_employes = nullptr;
    ModuleLocaux *m_locaux = nullptr;
    PageDossiers *m_dossiers = nullptr;
    QPushButton *m_passwordButton;
    Accounts::Role m_role=Accounts::Role::Admin;
    QString m_username;
    bool m_demo;
};
