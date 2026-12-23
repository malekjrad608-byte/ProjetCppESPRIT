#include "modulelocaux.h"
#include "localrepository.h"
#include "pagelocaux.h"
#include "pawburst.h"
#include "roomcard.h"
#include "theme.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFile>
#include <QMouseEvent>
#include <QPalette>
#include <QVBoxLayout>

ModuleLocaux::ModuleLocaux(QWidget *parent) : QWidget(parent)
{
    setObjectName("central");
    setAttribute(Qt::WA_StyledBackground);
    setFont(Theme::font(9.5));

    QPalette pal = palette();
    pal.setColor(QPalette::Window, Theme::Background);
    pal.setColor(QPalette::WindowText, Theme::Ink);
    pal.setColor(QPalette::Base, Qt::white);
    pal.setColor(QPalette::AlternateBase, Theme::TealXL);
    pal.setColor(QPalette::Text, Theme::Ink);
    pal.setColor(QPalette::Button, Qt::white);
    pal.setColor(QPalette::ButtonText, Theme::Ink);
    pal.setColor(QPalette::Highlight, Theme::Teal);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::PlaceholderText, Theme::Muted);
    setPalette(pal);

    QFile qss(":/locaux/style.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text))
        setStyleSheet(QString::fromUtf8(qss.readAll()));

    m_repo = new LocalRepository(this);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new PageLocaux(m_repo));

    m_paws = new PawBurst(this);
    m_paws->raise();
    qApp->installEventFilter(this);
}

ModuleLocaux::~ModuleLocaux() { qApp->removeEventFilter(this); }

void ModuleLocaux::actualiser() { m_repo->recharger(); }

void ModuleLocaux::activerAnimations(bool actif) { Theme::animations = actif; }

void ModuleLocaux::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_paws->setGeometry(rect());
    m_paws->raise();
}

bool ModuleLocaux::eventFilter(QObject *obj, QEvent *e)
{
    if (e->type() == QEvent::MouseButtonPress && Theme::animations && m_paws) {
        auto *w = qobject_cast<QWidget *>(obj);
        if (w && isAncestorOf(w) && (qobject_cast<QAbstractButton *>(w) || qobject_cast<RoomCard *>(w)))
            m_paws->spawn(m_paws->mapFromGlobal(static_cast<QMouseEvent *>(e)->globalPosition().toPoint()));
    }
    return QWidget::eventFilter(obj, e);
}
