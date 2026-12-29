#include "dialogs/scaleweighingdialog.h"
#include "arduino/arduinousbbadge.h"
#include <QFileInfo>
#include "mainwindow.h"
#include "ui/design.h"
#include "database/databasemanager.h"
#include "database/connection.h"
#include "modules/stock/stockwidget.h"
#include "modules/stock/appelservice.h"
#include "modules/employes/pageemployes.h"
#include "modules/locaux/modulelocaux.h"
#include "modules/dossiers/pagedossiers.h"
#include "widgets/animatedlogo.h"
#include "ui/motion.h"
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScreen>
#include <QApplication>
#include <QTimer>
#include <QShortcut>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QStandardPaths>
#include <QDir>

namespace {
class SidebarSurface : public QFrame {
public:
    SidebarSurface():m_artworkSpace(new QWidget(this)) {
        setObjectName("sidebar");
        m_artworkSpace->setAttribute(Qt::WA_TransparentForMouseEvents);
    }
    QWidget *artworkSpace() const { return m_artworkSpace; }
protected:
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        QPainter painter(this); Design::paintSidebarArt(painter,m_artworkSpace->geometry());
    }
private:
    QWidget *m_artworkSpace;
};

// Every navigation frame starts with a solid surface. Applying an opacity
// effect to the entire stack left old page pixels in the Windows backing store.
class PageSurface : public QStackedWidget {
public:
    PageSurface() {
        setObjectName("pageStack");
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAutoFillBackground(true);
        QPalette colors=palette(); colors.setColor(QPalette::Window,QColor("#F3F7F8")); setPalette(colors);
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        { QPainter painter(this); painter.fillRect(rect(),QColor("#F3F7F8")); }
        QStackedWidget::paintEvent(event);
    }
};
}

MainWindow::MainWindow(bool demo,QWidget *parent):QMainWindow(parent),m_demo(demo) {
    setWindowTitle(demo?"ANIWORLD — Démonstration":"ANIWORLD — Gestion du centre");
    setMinimumSize(1280,720);
    const QSize available=QApplication::primaryScreen()->availableGeometry().size();
    resize(qMin(1400,available.width()-40),qMin(900,available.height()-60));
    auto *central=new QWidget; setCentralWidget(central);
    auto *root=new QHBoxLayout(central); root->setContentsMargins(0,0,0,0); root->setSpacing(0);
    auto *side=new SidebarSurface; Design::applyTheme(side); side->setFixedWidth(224);
    auto *sidebar=new QVBoxLayout(side); sidebar->setContentsMargins(12,12,12,14); sidebar->setSpacing(3);
    auto *brandRow=new QHBoxLayout; brandRow->setSpacing(7);
    auto *brandLogo=new AnimatedLogo; brandRow->addWidget(brandLogo);
    connect(brandLogo,&QAbstractButton::clicked,this,[this] { navigate(Accounts::allows(m_role,0)?0:Accounts::homePage(m_role)); });
    auto *brandText=new QVBoxLayout; brandText->setSpacing(2); brandText->addStretch();
    auto *name=Design::label("ANIWORLD"); name->setStyleSheet("font-size:17px;font-weight:700;color:#263E46;letter-spacing:1px;"); brandText->addWidget(name);
    auto *tagline=Design::label("THE OFFICIAL APPLICATION"); tagline->setStyleSheet("font-size:7px;letter-spacing:0.8px;color:#87989E;"); brandText->addWidget(tagline);
    brandText->addStretch();
    brandRow->addLayout(brandText); sidebar->addLayout(brandRow); sidebar->addSpacing(12);
    auto *workspace=Design::card("workspace"); auto *wl=new QHBoxLayout(workspace); wl->setContentsMargins(12,11,10,11);
    auto *paw=Design::label(""); paw->setPixmap(Design::icon("paw").pixmap(23,23)); paw->setFixedSize(30,30); wl->addWidget(paw);
    auto *wt=new QVBoxLayout; wt->setSpacing(3); wt->addWidget(Design::label("Centre de soins",nullptr)); wt->addWidget(Design::label("Espace de gestion","muted")); wl->addLayout(wt); sidebar->addWidget(workspace);
    sidebar->addSpacing(16); sidebar->addWidget(Design::label("  NAVIGATION","eyebrow")); sidebar->addSpacing(5);
    const QStringList labels={"Tableau de bord","Services","Stock","Employés","Locaux","Dossiers médicaux"};
    const QStringList icons={"grid","services","stock","users","home","clipboard"};
    const QStringList names={"navDashboard","navServices","navStock","navEmployes","navLocaux","navDossiers"};
    for(int i=0;i<labels.size();++i) {
        auto *button=Design::button("  "+labels[i],icons[i],"nav"); button->setCheckable(true); button->setObjectName(names[i]);
        
        m_navigation.append(button); sidebar->addWidget(button); connect(button,&QPushButton::clicked,this,[this,i]{navigate(i);});
    }
    sidebar->addWidget(side->artworkSpace(),1);
    m_sessionUser=Design::label("","muted"); m_sessionUser->setObjectName("signedInUser");
    m_sessionUser->setStyleSheet("color:#6F858B;font-size:11px;padding:5px 3px;");
    m_sessionUser->hide(); sidebar->addWidget(m_sessionUser);
    m_passwordButton=Design::button("Mot de passe","shield"); m_passwordButton->setObjectName("changePassword");
    m_passwordButton->hide(); sidebar->addWidget(m_passwordButton);
    connect(m_passwordButton,&QPushButton::clicked,this,[this] {
        if(m_role==Accounts::Role::None) return;
        QDialog dialog(this); Design::applyTheme(&dialog); dialog.setObjectName("passwordDialog"); dialog.setWindowTitle("Changer mon mot de passe"); dialog.setMinimumWidth(430);
        auto *layout=new QVBoxLayout(&dialog); layout->setContentsMargins(24,24,24,24); layout->setSpacing(14);
        layout->addWidget(Design::label("Changer mon mot de passe","section"));
        auto *form=new QFormLayout; auto *current=new QLineEdit; auto *replacement=new QLineEdit; auto *confirm=new QLineEdit;
        current->setObjectName("currentPassword"); replacement->setObjectName("newPassword"); confirm->setObjectName("confirmPassword");
        for(auto *field:{current,replacement,confirm}) { field->setEchoMode(QLineEdit::Password); field->setMaxLength(128); }
        form->addRow("Mot de passe actuel",current); form->addRow("Nouveau mot de passe",replacement); form->addRow("Confirmation",confirm); layout->addLayout(form);
        auto *message=Design::label("8 caractères minimum.","muted"); message->setWordWrap(true); layout->addWidget(message);
        auto *buttons=new QHBoxLayout; buttons->addStretch(); auto *cancel=Design::button("Fermer"); auto *save=Design::button("Enregistrer","check","primary"); save->setObjectName("savePassword");
        buttons->addWidget(cancel); buttons->addWidget(save); layout->addLayout(buttons);
        connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
        connect(save,&QPushButton::clicked,&dialog,[&] {
            if(replacement->text()!=confirm->text()) { message->setText("Les mots de passe ne correspondent pas."); return; }
            QString error;
            if(!Accounts::changePassword(m_username,current->text(),replacement->text(),&error)) { message->setText(error); return; }
            current->clear(); replacement->clear(); confirm->clear(); message->setText("Votre mot de passe a été enregistré.");
        });
        dialog.exec();
    });
    auto *mission=Design::label("Une attention à chaque patte."); mission->setStyleSheet("font-size:11px;font-weight:600;color:#53717B;padding:12px 3px;"); sidebar->addWidget(mission);
    sidebar->addWidget(Design::label("ANIWORLD · Centre de soins","muted")); root->addWidget(side);
    m_navigationMarker=new QFrame(side); m_navigationMarker->setObjectName("navigationMarker");
    m_navigationMarker->setFixedSize(3,22); m_navigationMarker->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_navigationMarker->setStyleSheet("background:#377E8E;border-radius:1px;"); m_navigationMarker->hide();
    m_markerMotion=new QPropertyAnimation(m_navigationMarker,"pos",this);
    m_markerMotion->setDuration(220); m_markerMotion->setEasingCurve(QEasingCurve::OutCubic);
    auto *right=new QVBoxLayout; right->setContentsMargins(0,0,0,0); right->setSpacing(0); root->addLayout(right,1);
    auto *top= new QFrame; top->setObjectName("topbar"); Design::applyTheme(top); top->setFixedHeight(52);
    auto *topLayout=new QHBoxLayout(top); topLayout->setContentsMargins(28,0,28,0);
    m_breadcrumb=Design::label("Espace de gestion   /   Tableau de bord","muted"); topLayout->addWidget(m_breadcrumb); topLayout->addStretch();
    m_headerDate=Design::label("","muted");
    auto updateDate=[this]{ m_headerDate->setText(QLocale().toString(QDate::currentDate(),"dddd d MMMM yyyy")); };
    updateDate(); auto *timer=new QTimer(this); connect(timer,&QTimer::timeout,this,updateDate); timer->start(60000);
    topLayout->addWidget(m_headerDate); topLayout->addSpacing(8);
    m_storageBadge=new QPushButton; m_storageBadge->setObjectName("storageBadge");
    m_storageBadge->setCursor(Qt::PointingHandCursor);
    connect(m_storageBadge,&QPushButton::clicked,this,[this]{ verifierOracle(true); });
    auto *oracleTimer=new QTimer(this); connect(oracleTimer,&QTimer::timeout,this,[this]{ verifierOracle(false); });
    oracleTimer->start(10000);
    topLayout->addWidget(m_storageBadge,0,Qt::AlignVCenter);
    auto *usb = m_usb = new ArduinoUsbBadge(top);
    topLayout->addWidget(usb,0,Qt::AlignVCenter);
    auto *motionToggle=Design::button("Animations","motion","toggle"); motionToggle->setObjectName("motionToggle");
    motionToggle->setCheckable(true); motionToggle->setChecked(Motion::instance().enabled());
    motionToggle->setAccessibleName("Activer ou désactiver les animations");
    motionToggle->setToolTip("Activer ou désactiver les animations. Votre préférence est conservée.");
    connect(motionToggle,&QPushButton::clicked,this,[](bool checked) { Motion::instance().setEnabled(checked,true); });
    topLayout->addWidget(motionToggle,0,Qt::AlignVCenter);
    m_logoutButton=Design::button("Se déconnecter","logout");
    m_logoutButton->setObjectName("logoutButton");
    m_logoutButton->setAccessibleName("Se déconnecter et revenir à la connexion");
    m_logoutButton->setToolTip("Revenir à la connexion. Les données enregistrées sont conservées.");
    m_logoutButton->setStyleSheet(
        "QPushButton { color:#2B6973;background:#EAF3F3;border:1px solid #B7D2D4;padding:10px 12px; }"
        "QPushButton:hover { background:#D7EBEB;border-color:#397E89; }"
        "QPushButton:pressed { background:#C5E0E1; }"
        "QPushButton:focus { border:1px solid #397E89; }");
    m_logoutButton->hide(); topLayout->addWidget(m_logoutButton,0,Qt::AlignVCenter);
    connect(m_logoutButton,&QPushButton::clicked,this,&MainWindow::logoutRequested);
    m_headerDate->setVisible(width()>=1280);
    right->addWidget(top);
    m_stack=new PageSurface; right->addWidget(m_stack,1);
    connect(&Motion::instance(),&Motion::changed,this,[this,motionToggle](bool enabled) {
        motionToggle->setChecked(enabled);
        ModuleLocaux::activerAnimations(enabled);
        if(!enabled) { m_markerMotion->stop(); positionNavigationMarker(false); }
    });
    ModuleLocaux::activerAnimations(Motion::instance().enabled());
    m_dashboard=new DashboardWidget; auto *scroll=new QScrollArea; Design::applyTheme(scroll); scroll->setWidgetResizable(true); scroll->setWidget(m_dashboard); scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_services=new ServiceWidget; Design::applyTheme(m_services); m_services->setProperty("demoMode",demo); m_stack->addWidget(scroll); m_stack->addWidget(m_services);
    // Pages 2 a 5 : un conteneur vide, rempli par creerPage() a la premiere ouverture.
    for(int page=2;page<labels.size();++page) {
        // Stock (page 2) partage le theme et les effets de champs de Services.
        auto *hote=new QWidget; hote->setProperty("moduleExterne",page!=2);
        auto *hl=new QVBoxLayout(hote); hl->setContentsMargins(0,0,0,0); m_stack->addWidget(hote);
    }
    m_appelService=new AppelService(usb,this);
    const auto openScale = [this, usb] {
        // La balance appartient a Services : elle ne s'ouvre jamais sur une autre page.
        if (m_stack->currentIndex() != 1 || !Accounts::allows(m_role, 1)) return;
        if (auto *scale = findChild<ScaleWeighingDialog *>()) {
            scale->reconnectIfNeeded(usb->detectedPort());
            scale->raise();
            scale->activateWindow();
            return;
        }
        if (auto *modal = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            connect(modal, &QDialog::finished, usb, [usb] {
                if (usb->isVisible() && !usb->detectedPort().isEmpty())
                    QTimer::singleShot(0, usb, &QToolButton::click);
            }, Qt::SingleShotConnection);
            return;
        }
        const bool animal = Accounts::allows(m_role, 5);
        const bool stock = Accounts::allows(m_role, 2);
        auto *scale = new ScaleWeighingDialog(m_services, animal, stock, usb->detectedPort());
        scale->setAttribute(Qt::WA_DeleteOnClose);
        connect(scale, &QDialog::accepted, this, [this, scale] {
            const double kg = scale->confirmedKg();
            const bool stock = scale->forStock();
            const bool existing = scale->forExisting();
            const int page = stock ? 2 : 5;
            if (!(kg > 0 && kg <= 5) || !Accounts::allows(m_role, page)) return;
            // Fermer la balance et libérer le port avant la navigation.
            QTimer::singleShot(0, this, [this, page, existing, kg, user=m_username] {
                if (m_username != user || !Accounts::allows(m_role, page)) return;
                navigate(page);
                if (page == 2) m_stock->addWeighedArticle(kg, existing);
                else m_dossiers->openWeighedRecord(kg, existing);
            });
        });
        scale->show();
    };
    connect(m_services, &ServiceWidget::scaleRequested, this, openScale);
    connect(usb, &QToolButton::clicked, this, openScale);
    connect(usb, &ArduinoUsbBadge::boardAttached, this, [this, openScale] {
        QTimer::singleShot(0, this, openScale);
    });
    QPalette pageColors=m_stack->palette(); pageColors.setColor(QPalette::Base,QColor("#F3F7F8"));
    for(auto *page:{static_cast<QWidget *>(m_services),static_cast<QWidget *>(m_dashboard),scroll->viewport()}) {
        page->setPalette(pageColors); page->setAutoFillBackground(true);
    }
    connect(m_dashboard,&DashboardWidget::createRequested,this,[this]{if(Accounts::allows(m_role,1)) {navigate(1);m_services->onAdd();}});
    connect(m_dashboard,&DashboardWidget::servicesRequested,this,[this]{navigate(1);});
    connect(m_dashboard,&DashboardWidget::serviceRequested,this,[this](int id){if(Accounts::allows(m_role,1)) {navigate(1);m_services->viewService(id);}});
    connect(m_services,&ServiceWidget::servicesChanged,m_dashboard,&DashboardWidget::refresh);
    auto *addShortcut=new QShortcut(QKeySequence("Ctrl+N"),this); connect(addShortcut,&QShortcut::activated,this,[this]{
        if(m_stack->currentIndex()>1 || !Accounts::allows(m_role,1)) return;
        navigate(1);m_services->onAdd();
    });
    auto *searchShortcut=new QShortcut(QKeySequence("Ctrl+F"),this); connect(searchShortcut,&QShortcut::activated,this,[this]{
        if(m_stack->currentIndex()>1 || !Accounts::allows(m_role,1)) return;
        navigate(1);m_services->focusSearch();
    });
    // Locaux possede ses propres raccourcis Ctrl+N / Ctrl+F.
    connect(m_stack,&QStackedWidget::currentChanged,this,[addShortcut,searchShortcut](int page) {
        addShortcut->setEnabled(page<=1); searchShortcut->setEnabled(page<=1);
    });
    verifierOracle(false);
}

void MainWindow::creerPage(int page) {
    auto ajouter=[this,page](QWidget *module) { m_stack->widget(page)->layout()->addWidget(module); };
    if(page==2 && !m_stock) {
        ajouter(m_stock=new StockWidget); Design::applyTheme(m_stock);
        m_stock->setAlertNotificationsEnabled(true);
    }
    else if(page==3 && !m_employes) ajouter(m_employes=new PageEmployes);
    else if(page==4 && !m_locaux) ajouter(m_locaux=new ModuleLocaux);
    else if(page==5 && !m_dossiers) ajouter(m_dossiers=new PageDossiers);
}

void MainWindow::actualiserPage(int page) {
    switch(page) {
    case 0: m_dashboard->refresh(); break;
    case 1: m_services->refresh(); break;
    case 2: m_stock->refresh(); break;
    case 3: m_employes->actualiser(); break;
    case 4: m_locaux->actualiser(); break;
    case 5: m_dossiers->afficherPage(); break;
    }
}

void MainWindow::verifierOracle(bool reessayer) {
    auto &connexion=Connection::createInstance();
    bool ok=connexion.isConnected();
    if(reessayer) {
        if(ok) connexion.verifierSchema();
        else ok=connexion.createConnection();
        if(ok && m_role!=Accounts::Role::None) actualiserPage(m_stack->currentIndex());
    }
    m_storageBadge->setText(ok?"●  Oracle · connecté":"●  Oracle · non connecté");
    m_storageBadge->setToolTip(ok?"Connexion Oracle commune aux modules. Cliquez pour actualiser."
                                :"Oracle injoignable. Cliquez pour réessayer.\n"+connexion.lastError());
    m_storageBadge->setStyleSheet(QString("QPushButton{background:%1;color:%2;border:none;border-radius:7px;padding:8px 11px;font-size:11px;}")
        .arg(ok?"#E6F0F3":"#FBE9E8",ok?"#3B7481":"#B0413E"));
}
void MainWindow::setSignedInUser(const QString &username) {
    const bool signedIn=!username.isEmpty();
    m_sessionUser->setText(m_sessionUser->fontMetrics().elidedText("Connecté · "+username,Qt::ElideRight,202));
    m_sessionUser->setToolTip(username);
    m_sessionUser->setVisible(signedIn);
    m_logoutButton->setVisible(signedIn);
}
void MainWindow::setSession(const QString &username,Accounts::Role role) {
    qApp->setProperty("sessionUsername",username);
    if (role == Accounts::Role::None) {
        if (auto *scale = findChild<ScaleWeighingDialog *>()) scale->reject();
        m_appelService->setActif(false);
        if (m_stock) m_stock->setAlertNotificationsEnabled(false);
    }
    m_username=username.trimmed(); m_role=role;
    setSignedInUser(m_username);
    m_sessionUser->setToolTip(m_username+" · "+Accounts::label(role));
    m_passwordButton->setVisible(role!=Accounts::Role::None);
    for(int i=0;i<m_navigation.size();++i) {
        const bool allowed=Accounts::allows(role,i);
        m_navigation[i]->setVisible(allowed); m_navigation[i]->setEnabled(allowed);
        m_stack->widget(i)->setEnabled(allowed);
    }
    if(role!=Accounts::Role::None) navigate(role==Accounts::Role::Admin?0:Accounts::homePage(role));
    else m_navigationMarker->hide();
}
void MainWindow::navigate(int page) {
    if(page<0 || page>=m_stack->count() || !Accounts::allows(m_role,page)) return;
    const bool changed=m_stack->currentIndex()!=page;
    creerPage(page);
    m_stack->setCurrentIndex(page);
    for(int i=0;i<m_navigation.size();++i) m_navigation[i]->setChecked(i==page);
    const QStringList pages={"Tableau de bord","Services","Stock","Employés","Locaux","Dossiers médicaux"};
    m_breadcrumb->setText("Gestion / "+pages.value(page));
    // Un seul montage a la fois : les boutons d'appel liberent le port hors de la page Stock,
    // et la carte est detectee de nouveau quand on change de page.
    m_appelService->setActif(page==2);
    if(changed) m_usb->hide();
    m_usb->setVisible(page==1 || page==2);
    actualiserPage(page);
    positionNavigationMarker(changed);
    if(changed && isVisible() && Motion::instance().enabled()) {
        Motion::reveal(m_stack,QColor("#F3F7F8"),200);
    }
}
void MainWindow::positionNavigationMarker(bool animated) {
    QTimer::singleShot(0,this,[this,animated] {
        if(m_role==Accounts::Role::None) { m_navigationMarker->hide(); return; }
        auto *button=m_navigation.value(m_stack->currentIndex()); if(!button) return;
        const QPoint destination(button->x()+2,button->y()+(button->height()-m_navigationMarker->height())/2);
        m_markerMotion->stop();
        if(animated && isVisible() && m_navigationMarker->isVisible() && Motion::instance().enabled()) {
            m_markerMotion->setStartValue(m_navigationMarker->pos()); m_markerMotion->setEndValue(destination); m_markerMotion->start();
        } else m_navigationMarker->move(destination);
        m_navigationMarker->show(); m_navigationMarker->raise();
    });
}
void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event); positionNavigationMarker(false);
    if(m_headerDate) m_headerDate->setVisible(width()>=1280);
}
