/********************************************************************************
** Form generated from reading UI file 'page_stock.ui'
**
** Created by: Qt User Interface Compiler version 6.7.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PAGE_STOCK_H
#define UI_PAGE_STOCK_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTableView>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_StockPage
{
public:
    QVBoxLayout *Stock_control_1;
    QHBoxLayout *Stock_control_2;
    QVBoxLayout *Stock_control_3;
    QLabel *Stock_control_7;
    QLabel *Stock_control_8;
    QSpacerItem *spacerItem;
    QPushButton *stockMovementButton;
    QPushButton *stockExportButton;
    QHBoxLayout *Stock_control_4;
    QPushButton *stockStatisticsButton;
    QSpacerItem *spacerItem1;
    QPushButton *stockEditButton;
    QPushButton *stockDeleteButton;
    QHBoxLayout *Stock_control_5;
    QLineEdit *Stock_searchLineEdit;
    QComboBox *Stock_categoryFilter;
    QComboBox *Stock_localFilter;
    QComboBox *Stock_sortFilter;
    QComboBox *Stock_stateFilter;
    QTableView *Stock_stockTable;
    QFrame *AdvancedModulesPanel;
    QVBoxLayout *Stock_control_67;
    QHBoxLayout *Stock_control_68;
    QLabel *Stock_control_70;
    QSpacerItem *spacerItem2;
    QLabel *Stock_control_71;
    QHBoxLayout *Stock_control_69;
    QPushButton *stockPurchasesButton;
    QPushButton *Stock_alertsNavButton;
    QPushButton *stockReplenishmentButton;
    QHBoxLayout *Stock_control_6;
    QLabel *Stock_footerLabel;
    QSpacerItem *spacerItem3;
    QLabel *Stock_control_77;

    void setupUi(QWidget *StockPage)
    {
        if (StockPage->objectName().isEmpty())
            StockPage->setObjectName("StockPage");
        StockPage->setAutoFillBackground(true);
        StockPage->setMinimumSize(QSize(0, 0));
        StockPage->setMaximumSize(QSize(16777215, 16777215));
        StockPage->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        StockPage->resize(640, 480);
        QSizePolicy sizePolicy(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(StockPage->sizePolicy().hasHeightForWidth());
        StockPage->setSizePolicy(sizePolicy);
        QFont font;
        StockPage->setFont(font);
        Stock_control_1 = new QVBoxLayout(StockPage);
        Stock_control_1->setSpacing(14);
        Stock_control_1->setObjectName("Stock_control_1");
        Stock_control_1->setContentsMargins(24, 18, 24, 12);
        Stock_control_2 = new QHBoxLayout();
        Stock_control_2->setSpacing(14);
        Stock_control_2->setObjectName("Stock_control_2");
        Stock_control_2->setContentsMargins(0, 0, 0, 0);
        Stock_control_3 = new QVBoxLayout();
        Stock_control_3->setSpacing(2);
        Stock_control_3->setObjectName("Stock_control_3");
        Stock_control_3->setContentsMargins(0, 0, 0, 0);
        Stock_control_7 = new QLabel(StockPage);
        Stock_control_7->setObjectName("Stock_control_7");
        Stock_control_7->setMinimumSize(QSize(0, 0));
        Stock_control_7->setAutoFillBackground(false);
        Stock_control_7->setMaximumSize(QSize(16777215, 16777215));
        Stock_control_7->setLineWidth(1);
        Stock_control_7->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_control_7->setWordWrap(false);
        Stock_control_7->setGeometry(QRect(0, 0, 640, 480));
        Stock_control_7->setStyleSheet(QString::fromUtf8("font-size: 23px; font-weight: 800; color: #225A64; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_control_7->sizePolicy().hasHeightForWidth());
        Stock_control_7->setSizePolicy(sizePolicy);
        Stock_control_7->setMidLineWidth(0);
        QFont font1;
        font1.setFamilies({QString::fromUtf8("Segoe UI")});
        font1.setWeight(QFont::ExtraBold);
        Stock_control_7->setFont(font1);

        Stock_control_3->addWidget(Stock_control_7);

        Stock_control_8 = new QLabel(StockPage);
        Stock_control_8->setObjectName("Stock_control_8");
        Stock_control_8->setMinimumSize(QSize(0, 0));
        Stock_control_8->setAutoFillBackground(false);
        Stock_control_8->setMaximumSize(QSize(16777215, 16777215));
        Stock_control_8->setLineWidth(1);
        Stock_control_8->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_control_8->setWordWrap(false);
        Stock_control_8->setGeometry(QRect(0, 0, 640, 480));
        Stock_control_8->setStyleSheet(QString::fromUtf8("font-size: 11px; color: #71878D; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_control_8->sizePolicy().hasHeightForWidth());
        Stock_control_8->setSizePolicy(sizePolicy);
        Stock_control_8->setMidLineWidth(0);
        QFont font2;
        font2.setFamilies({QString::fromUtf8("Segoe UI")});
        Stock_control_8->setFont(font2);

        Stock_control_3->addWidget(Stock_control_8);


        Stock_control_2->addLayout(Stock_control_3);

        spacerItem = new QSpacerItem(0, 0, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        Stock_control_2->addItem(spacerItem);

        stockMovementButton = new QPushButton(StockPage);
        stockMovementButton->setObjectName("stockMovementButton");
        stockMovementButton->setMinimumSize(QSize(0, 0));
        stockMovementButton->setChecked(false);
        stockMovementButton->setIconSize(QSize(17, 17));
        stockMovementButton->setAutoFillBackground(false);
        stockMovementButton->setAutoDefault(false);
        stockMovementButton->setMaximumSize(QSize(16777215, 16777215));
        stockMovementButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockMovementButton->setFlat(false);
        stockMovementButton->setCheckable(false);
        stockMovementButton->setGeometry(QRect(0, 0, 640, 480));
        QSizePolicy sizePolicy1(QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(stockMovementButton->sizePolicy().hasHeightForWidth());
        stockMovementButton->setSizePolicy(sizePolicy1);
        stockMovementButton->setFont(font);

        Stock_control_2->addWidget(stockMovementButton);

        stockExportButton = new QPushButton(StockPage);
        stockExportButton->setObjectName("stockExportButton");
        stockExportButton->setMinimumSize(QSize(0, 0));
        stockExportButton->setChecked(false);
        stockExportButton->setIconSize(QSize(17, 17));
        stockExportButton->setAutoFillBackground(false);
        stockExportButton->setAutoDefault(false);
        stockExportButton->setMaximumSize(QSize(16777215, 16777215));
        stockExportButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockExportButton->setFlat(false);
        stockExportButton->setCheckable(false);
        stockExportButton->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy1.setHeightForWidth(stockExportButton->sizePolicy().hasHeightForWidth());
        stockExportButton->setSizePolicy(sizePolicy1);
        stockExportButton->setFont(font);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/designer/stockExportButton.png"), QSize(), QIcon::Mode::Normal, QIcon::State::Off);
        stockExportButton->setIcon(icon);

        Stock_control_2->addWidget(stockExportButton);

        Stock_control_2->setStretch(1, 1);

        Stock_control_1->addLayout(Stock_control_2);

        Stock_control_4 = new QHBoxLayout();
        Stock_control_4->setSpacing(14);
        Stock_control_4->setObjectName("Stock_control_4");
        Stock_control_4->setContentsMargins(0, 0, 0, 0);
        stockStatisticsButton = new QPushButton(StockPage);
        stockStatisticsButton->setObjectName("stockStatisticsButton");
        stockStatisticsButton->setMinimumSize(QSize(0, 0));
        stockStatisticsButton->setChecked(false);
        stockStatisticsButton->setIconSize(QSize(17, 17));
        stockStatisticsButton->setAutoFillBackground(false);
        stockStatisticsButton->setAutoDefault(false);
        stockStatisticsButton->setMaximumSize(QSize(16777215, 16777215));
        stockStatisticsButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockStatisticsButton->setFlat(false);
        stockStatisticsButton->setCheckable(false);
        stockStatisticsButton->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy1.setHeightForWidth(stockStatisticsButton->sizePolicy().hasHeightForWidth());
        stockStatisticsButton->setSizePolicy(sizePolicy1);
        stockStatisticsButton->setFont(font);

        Stock_control_4->addWidget(stockStatisticsButton);

        spacerItem1 = new QSpacerItem(0, 0, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        Stock_control_4->addItem(spacerItem1);

        stockEditButton = new QPushButton(StockPage);
        stockEditButton->setObjectName("stockEditButton");
        stockEditButton->setMinimumSize(QSize(0, 0));
        stockEditButton->setChecked(false);
        stockEditButton->setIconSize(QSize(17, 17));
        stockEditButton->setAutoFillBackground(false);
        stockEditButton->setAutoDefault(false);
        stockEditButton->setMaximumSize(QSize(16777215, 16777215));
        stockEditButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockEditButton->setFlat(false);
        stockEditButton->setCheckable(false);
        stockEditButton->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy1.setHeightForWidth(stockEditButton->sizePolicy().hasHeightForWidth());
        stockEditButton->setSizePolicy(sizePolicy1);
        stockEditButton->setFont(font);

        Stock_control_4->addWidget(stockEditButton);

        stockDeleteButton = new QPushButton(StockPage);
        stockDeleteButton->setObjectName("stockDeleteButton");
        stockDeleteButton->setMinimumSize(QSize(0, 0));
        stockDeleteButton->setChecked(false);
        stockDeleteButton->setIconSize(QSize(17, 17));
        stockDeleteButton->setAutoFillBackground(false);
        stockDeleteButton->setAutoDefault(false);
        stockDeleteButton->setMaximumSize(QSize(16777215, 16777215));
        stockDeleteButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockDeleteButton->setFlat(false);
        stockDeleteButton->setCheckable(false);
        stockDeleteButton->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy1.setHeightForWidth(stockDeleteButton->sizePolicy().hasHeightForWidth());
        stockDeleteButton->setSizePolicy(sizePolicy1);
        stockDeleteButton->setFont(font);

        Stock_control_4->addWidget(stockDeleteButton);


        Stock_control_1->addLayout(Stock_control_4);

        Stock_control_5 = new QHBoxLayout();
        Stock_control_5->setSpacing(10);
        Stock_control_5->setObjectName("Stock_control_5");
        Stock_control_5->setContentsMargins(0, 0, 0, 0);
        Stock_searchLineEdit = new QLineEdit(StockPage);
        Stock_searchLineEdit->setObjectName("Stock_searchLineEdit");
        Stock_searchLineEdit->setMinimumSize(QSize(0, 37));
        Stock_searchLineEdit->setAutoFillBackground(false);
        Stock_searchLineEdit->setMaxLength(32767);
        Stock_searchLineEdit->setMaximumSize(QSize(16777215, 16777215));
        Stock_searchLineEdit->setCursor(QCursor(Qt::CursorShape::IBeamCursor));
        Stock_searchLineEdit->setReadOnly(false);
        Stock_searchLineEdit->setClearButtonEnabled(true);
        Stock_searchLineEdit->setGeometry(QRect(0, 0, 640, 480));
        QSizePolicy sizePolicy2(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(Stock_searchLineEdit->sizePolicy().hasHeightForWidth());
        Stock_searchLineEdit->setSizePolicy(sizePolicy2);
        Stock_searchLineEdit->setFont(font);

        Stock_control_5->addWidget(Stock_searchLineEdit);

        Stock_categoryFilter = new QComboBox(StockPage);
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->addItem(QString());
        Stock_categoryFilter->setObjectName("Stock_categoryFilter");
        Stock_categoryFilter->setMinimumSize(QSize(150, 37));
        Stock_categoryFilter->setMinimumContentsLength(0);
        Stock_categoryFilter->setIconSize(QSize(16, 16));
        Stock_categoryFilter->setAutoFillBackground(false);
        Stock_categoryFilter->setMaximumSize(QSize(16777215, 16777215));
        Stock_categoryFilter->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_categoryFilter->setGeometry(QRect(0, 0, 640, 480));
        QSizePolicy sizePolicy3(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Fixed);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(Stock_categoryFilter->sizePolicy().hasHeightForWidth());
        Stock_categoryFilter->setSizePolicy(sizePolicy3);
        Stock_categoryFilter->setEditable(false);
        Stock_categoryFilter->setFont(font);

        Stock_control_5->addWidget(Stock_categoryFilter);

        Stock_localFilter = new QComboBox(StockPage);
        Stock_localFilter->addItem(QString());
        Stock_localFilter->setObjectName("Stock_localFilter");

        Stock_control_5->addWidget(Stock_localFilter);

        Stock_sortFilter = new QComboBox(StockPage);
        Stock_sortFilter->addItem(QString());
        Stock_sortFilter->addItem(QString());
        Stock_sortFilter->addItem(QString());
        Stock_sortFilter->addItem(QString());
        Stock_sortFilter->addItem(QString());
        Stock_sortFilter->setObjectName("Stock_sortFilter");
        Stock_sortFilter->setMinimumSize(QSize(190, 37));
        Stock_sortFilter->setMinimumContentsLength(0);
        Stock_sortFilter->setIconSize(QSize(16, 16));
        Stock_sortFilter->setAutoFillBackground(false);
        Stock_sortFilter->setMaximumSize(QSize(16777215, 16777215));
        Stock_sortFilter->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_sortFilter->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy3.setHeightForWidth(Stock_sortFilter->sizePolicy().hasHeightForWidth());
        Stock_sortFilter->setSizePolicy(sizePolicy3);
        Stock_sortFilter->setEditable(false);
        Stock_sortFilter->setFont(font);

        Stock_control_5->addWidget(Stock_sortFilter);

        Stock_stateFilter = new QComboBox(StockPage);
        Stock_stateFilter->addItem(QString());
        Stock_stateFilter->addItem(QString());
        Stock_stateFilter->addItem(QString());
        Stock_stateFilter->addItem(QString());
        Stock_stateFilter->addItem(QString());
        Stock_stateFilter->setObjectName("Stock_stateFilter");
        Stock_stateFilter->setMinimumSize(QSize(155, 37));
        Stock_stateFilter->setMinimumContentsLength(0);
        Stock_stateFilter->setIconSize(QSize(16, 16));
        Stock_stateFilter->setAutoFillBackground(false);
        Stock_stateFilter->setMaximumSize(QSize(16777215, 16777215));
        Stock_stateFilter->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_stateFilter->setGeometry(QRect(0, 0, 640, 480));
        sizePolicy3.setHeightForWidth(Stock_stateFilter->sizePolicy().hasHeightForWidth());
        Stock_stateFilter->setSizePolicy(sizePolicy3);
        Stock_stateFilter->setEditable(false);
        Stock_stateFilter->setFont(font);

        Stock_control_5->addWidget(Stock_stateFilter);

        Stock_control_5->setStretch(0, 1);

        Stock_control_1->addLayout(Stock_control_5);

        Stock_stockTable = new QTableView(StockPage);
        Stock_stockTable->setObjectName("Stock_stockTable");
        Stock_stockTable->setMinimumSize(QSize(0, 150));
        Stock_stockTable->setIconSize(QSize(-1, -1));
        Stock_stockTable->setAutoFillBackground(false);
        Stock_stockTable->setMaximumSize(QSize(16777215, 16777215));
        Stock_stockTable->setAlternatingRowColors(true);
        Stock_stockTable->setSortingEnabled(false);
        Stock_stockTable->setLineWidth(1);
        Stock_stockTable->setShowGrid(true);
        Stock_stockTable->viewport()->setProperty("cursor", QVariant(QCursor(Qt::CursorShape::ArrowCursor)));
        Stock_stockTable->setWordWrap(true);
        Stock_stockTable->setGeometry(QRect(0, 0, 640, 480));
        QSizePolicy sizePolicy4(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
        sizePolicy4.setHorizontalStretch(0);
        sizePolicy4.setVerticalStretch(0);
        sizePolicy4.setHeightForWidth(Stock_stockTable->sizePolicy().hasHeightForWidth());
        Stock_stockTable->setSizePolicy(sizePolicy4);
        Stock_stockTable->setMidLineWidth(0);
        Stock_stockTable->setFont(font);
        Stock_stockTable->horizontalHeader()->setVisible(true);
        Stock_stockTable->horizontalHeader()->setCascadingSectionResizes(false);
        Stock_stockTable->horizontalHeader()->setMinimumSectionSize(28);
        Stock_stockTable->horizontalHeader()->setDefaultSectionSize(100);
        Stock_stockTable->horizontalHeader()->setHighlightSections(true);
        Stock_stockTable->horizontalHeader()->setProperty("showSortIndicator", QVariant(false));
        Stock_stockTable->horizontalHeader()->setStretchLastSection(true);
        Stock_stockTable->verticalHeader()->setVisible(false);
        Stock_stockTable->verticalHeader()->setCascadingSectionResizes(false);
        Stock_stockTable->verticalHeader()->setMinimumSectionSize(21);
        Stock_stockTable->verticalHeader()->setDefaultSectionSize(38);
        Stock_stockTable->verticalHeader()->setHighlightSections(true);
        Stock_stockTable->verticalHeader()->setProperty("showSortIndicator", QVariant(false));
        Stock_stockTable->verticalHeader()->setStretchLastSection(false);

        Stock_control_1->addWidget(Stock_stockTable);

        AdvancedModulesPanel = new QFrame(StockPage);
        AdvancedModulesPanel->setObjectName("AdvancedModulesPanel");
        AdvancedModulesPanel->setMinimumSize(QSize(0, 0));
        AdvancedModulesPanel->setAutoFillBackground(false);
        AdvancedModulesPanel->setMaximumSize(QSize(16777215, 16777215));
        AdvancedModulesPanel->setLineWidth(1);
        AdvancedModulesPanel->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        AdvancedModulesPanel->setGeometry(QRect(0, 0, 640, 480));
        AdvancedModulesPanel->setStyleSheet(QString::fromUtf8("QFrame#AdvancedModulesPanel { background: #FFFFFF; border: 1px solid #D8E9EC; border-radius: 9px; }"));
        sizePolicy.setHeightForWidth(AdvancedModulesPanel->sizePolicy().hasHeightForWidth());
        AdvancedModulesPanel->setSizePolicy(sizePolicy);
        AdvancedModulesPanel->setMidLineWidth(0);
        AdvancedModulesPanel->setFont(font2);
        Stock_control_67 = new QVBoxLayout(AdvancedModulesPanel);
        Stock_control_67->setSpacing(8);
        Stock_control_67->setObjectName("Stock_control_67");
        Stock_control_67->setContentsMargins(14, 10, 14, 12);
        Stock_control_68 = new QHBoxLayout();
        Stock_control_68->setSpacing(8);
        Stock_control_68->setObjectName("Stock_control_68");
        Stock_control_68->setContentsMargins(0, 0, 0, 0);
        Stock_control_70 = new QLabel(AdvancedModulesPanel);
        Stock_control_70->setObjectName("Stock_control_70");
        Stock_control_70->setMinimumSize(QSize(0, 0));
        Stock_control_70->setAutoFillBackground(false);
        Stock_control_70->setMaximumSize(QSize(16777215, 16777215));
        Stock_control_70->setLineWidth(1);
        Stock_control_70->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_control_70->setWordWrap(false);
        Stock_control_70->setGeometry(QRect(0, 0, 640, 480));
        Stock_control_70->setStyleSheet(QString::fromUtf8("font-size: 13px; font-weight: 800; color: #225A64; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_control_70->sizePolicy().hasHeightForWidth());
        Stock_control_70->setSizePolicy(sizePolicy);
        Stock_control_70->setMidLineWidth(0);
        Stock_control_70->setFont(font1);

        Stock_control_68->addWidget(Stock_control_70);

        spacerItem2 = new QSpacerItem(0, 0, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        Stock_control_68->addItem(spacerItem2);

        Stock_control_71 = new QLabel(AdvancedModulesPanel);
        Stock_control_71->setObjectName("Stock_control_71");
        Stock_control_71->setMinimumSize(QSize(0, 0));
        Stock_control_71->setAutoFillBackground(false);
        Stock_control_71->setMaximumSize(QSize(16777215, 16777215));
        Stock_control_71->setLineWidth(1);
        Stock_control_71->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_control_71->setWordWrap(false);
        Stock_control_71->setGeometry(QRect(0, 0, 640, 480));
        Stock_control_71->setStyleSheet(QString::fromUtf8("font-size: 10px; color: #71878D; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_control_71->sizePolicy().hasHeightForWidth());
        Stock_control_71->setSizePolicy(sizePolicy);
        Stock_control_71->setMidLineWidth(0);
        Stock_control_71->setFont(font2);

        Stock_control_68->addWidget(Stock_control_71);

        Stock_control_68->setStretch(1, 1);

        Stock_control_67->addLayout(Stock_control_68);

        Stock_control_69 = new QHBoxLayout();
        Stock_control_69->setSpacing(10);
        Stock_control_69->setObjectName("Stock_control_69");
        Stock_control_69->setContentsMargins(0, 0, 0, 0);
        stockPurchasesButton = new QPushButton(AdvancedModulesPanel);
        stockPurchasesButton->setObjectName("stockPurchasesButton");
        stockPurchasesButton->setMinimumSize(QSize(0, 42));
        stockPurchasesButton->setChecked(false);
        stockPurchasesButton->setIconSize(QSize(17, 17));
        stockPurchasesButton->setAutoFillBackground(false);
        stockPurchasesButton->setAutoDefault(false);
        stockPurchasesButton->setMaximumSize(QSize(16777215, 16777215));
        stockPurchasesButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockPurchasesButton->setFlat(false);
        stockPurchasesButton->setCheckable(false);
        stockPurchasesButton->setGeometry(QRect(0, 0, 640, 480));
        stockPurchasesButton->setStyleSheet(QString::fromUtf8("QPushButton { text-align: left; background: #F8FCFC; color: #225A64; border: 1px solid #D8E9EC; border-radius: 7px; padding: 10px 14px; font-weight: 600; } QPushButton:hover { background: #EAF5F6; border-color: #9BC6CE; }"));
        sizePolicy1.setHeightForWidth(stockPurchasesButton->sizePolicy().hasHeightForWidth());
        stockPurchasesButton->setSizePolicy(sizePolicy1);
        QFont font3;
        font3.setFamilies({QString::fromUtf8("Segoe UI")});
        font3.setWeight(QFont::DemiBold);
        stockPurchasesButton->setFont(font3);

        Stock_control_69->addWidget(stockPurchasesButton);

        Stock_alertsNavButton = new QPushButton(AdvancedModulesPanel);
        Stock_alertsNavButton->setObjectName("Stock_alertsNavButton");
        Stock_alertsNavButton->setMinimumSize(QSize(0, 42));
        Stock_alertsNavButton->setChecked(false);
        Stock_alertsNavButton->setIconSize(QSize(17, 17));
        Stock_alertsNavButton->setAutoFillBackground(false);
        Stock_alertsNavButton->setAutoDefault(false);
        Stock_alertsNavButton->setMaximumSize(QSize(16777215, 16777215));
        Stock_alertsNavButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        Stock_alertsNavButton->setFlat(false);
        Stock_alertsNavButton->setCheckable(false);
        Stock_alertsNavButton->setGeometry(QRect(0, 0, 640, 480));
        Stock_alertsNavButton->setStyleSheet(QString::fromUtf8("QPushButton { text-align:left; background:#FBEAEA; color:#B94A48; border:1px solid #F0CCCA; border-radius:7px; padding:10px 14px; font-weight:700; } QPushButton:hover { background:#F9DEDC; }"));
        sizePolicy1.setHeightForWidth(Stock_alertsNavButton->sizePolicy().hasHeightForWidth());
        Stock_alertsNavButton->setSizePolicy(sizePolicy1);
        QFont font4;
        font4.setFamilies({QString::fromUtf8("Segoe UI")});
        font4.setBold(true);
        Stock_alertsNavButton->setFont(font4);

        Stock_control_69->addWidget(Stock_alertsNavButton);

        stockReplenishmentButton = new QPushButton(AdvancedModulesPanel);
        stockReplenishmentButton->setObjectName("stockReplenishmentButton");
        stockReplenishmentButton->setMinimumSize(QSize(0, 42));
        stockReplenishmentButton->setChecked(false);
        stockReplenishmentButton->setIconSize(QSize(17, 17));
        stockReplenishmentButton->setAutoFillBackground(false);
        stockReplenishmentButton->setAutoDefault(false);
        stockReplenishmentButton->setMaximumSize(QSize(16777215, 16777215));
        stockReplenishmentButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        stockReplenishmentButton->setFlat(false);
        stockReplenishmentButton->setCheckable(false);
        stockReplenishmentButton->setGeometry(QRect(0, 0, 640, 480));
        stockReplenishmentButton->setStyleSheet(QString::fromUtf8("QPushButton { text-align: left; background: #F8FCFC; color: #225A64; border: 1px solid #D8E9EC; border-radius: 7px; padding: 10px 14px; font-weight: 600; } QPushButton:hover { background: #EAF5F6; border-color: #9BC6CE; }"));
        sizePolicy1.setHeightForWidth(stockReplenishmentButton->sizePolicy().hasHeightForWidth());
        stockReplenishmentButton->setSizePolicy(sizePolicy1);
        stockReplenishmentButton->setFont(font3);

        Stock_control_69->addWidget(stockReplenishmentButton);

        Stock_control_69->setStretch(0, 1);
        Stock_control_69->setStretch(1, 1);
        Stock_control_69->setStretch(2, 1);

        Stock_control_67->addLayout(Stock_control_69);


        Stock_control_1->addWidget(AdvancedModulesPanel);

        Stock_control_6 = new QHBoxLayout();
        Stock_control_6->setSpacing(14);
        Stock_control_6->setObjectName("Stock_control_6");
        Stock_control_6->setContentsMargins(0, 0, 0, 0);
        Stock_footerLabel = new QLabel(StockPage);
        Stock_footerLabel->setObjectName("Stock_footerLabel");
        Stock_footerLabel->setMinimumSize(QSize(0, 0));
        Stock_footerLabel->setAutoFillBackground(false);
        Stock_footerLabel->setMaximumSize(QSize(16777215, 16777215));
        Stock_footerLabel->setLineWidth(1);
        Stock_footerLabel->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_footerLabel->setWordWrap(false);
        Stock_footerLabel->setGeometry(QRect(0, 0, 640, 480));
        Stock_footerLabel->setStyleSheet(QString::fromUtf8("color: #71878D; font-size: 10px; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_footerLabel->sizePolicy().hasHeightForWidth());
        Stock_footerLabel->setSizePolicy(sizePolicy);
        Stock_footerLabel->setMidLineWidth(0);
        Stock_footerLabel->setFont(font2);

        Stock_control_6->addWidget(Stock_footerLabel);

        spacerItem3 = new QSpacerItem(0, 0, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        Stock_control_6->addItem(spacerItem3);

        Stock_control_77 = new QLabel(StockPage);
        Stock_control_77->setObjectName("Stock_control_77");
        Stock_control_77->setMinimumSize(QSize(0, 0));
        Stock_control_77->setAutoFillBackground(false);
        Stock_control_77->setMaximumSize(QSize(16777215, 16777215));
        Stock_control_77->setLineWidth(1);
        Stock_control_77->setCursor(QCursor(Qt::CursorShape::ArrowCursor));
        Stock_control_77->setWordWrap(false);
        Stock_control_77->setGeometry(QRect(0, 0, 640, 480));
        Stock_control_77->setStyleSheet(QString::fromUtf8("color: #83979C; font-size: 10px; background: transparent;"));
        sizePolicy.setHeightForWidth(Stock_control_77->sizePolicy().hasHeightForWidth());
        Stock_control_77->setSizePolicy(sizePolicy);
        Stock_control_77->setMidLineWidth(0);
        Stock_control_77->setFont(font2);

        Stock_control_6->addWidget(Stock_control_77);

        Stock_control_6->setStretch(1, 1);

        Stock_control_1->addLayout(Stock_control_6);

        Stock_control_1->setStretch(3, 1);

        retranslateUi(StockPage);

        stockMovementButton->setDefault(false);
        stockExportButton->setDefault(false);
        stockStatisticsButton->setDefault(false);
        stockEditButton->setDefault(false);
        stockDeleteButton->setDefault(false);
        Stock_categoryFilter->setCurrentIndex(0);
        Stock_sortFilter->setCurrentIndex(0);
        Stock_stateFilter->setCurrentIndex(0);
        stockPurchasesButton->setDefault(false);
        Stock_alertsNavButton->setDefault(false);
        stockReplenishmentButton->setDefault(false);


        QMetaObject::connectSlotsByName(StockPage);
    } // setupUi

    void retranslateUi(QWidget *StockPage)
    {
        StockPage->setWindowTitle(QCoreApplication::translate("StockPage", "Stock", nullptr));
        Stock_control_7->setText(QCoreApplication::translate("StockPage", "\360\237\223\246  Stock", nullptr));
        Stock_control_8->setText(QCoreApplication::translate("StockPage", "Inventaire, tra\303\247abilit\303\251 des lots et r\303\251approvisionnement", nullptr));
        stockMovementButton->setText(QCoreApplication::translate("StockPage", "\357\274\213  Enregistrer un mouvement", nullptr));
        stockMovementButton->setProperty("role", QVariant(QCoreApplication::translate("StockPage", "primary", nullptr)));
        stockExportButton->setText(QCoreApplication::translate("StockPage", "Exporter PDF", nullptr));
        stockStatisticsButton->setText(QCoreApplication::translate("StockPage", "\342\226\246  Statistiques", nullptr));
        stockEditButton->setText(QCoreApplication::translate("StockPage", "Modifier", nullptr));
        stockDeleteButton->setText(QCoreApplication::translate("StockPage", "Supprimer", nullptr));
        stockDeleteButton->setProperty("role", QVariant(QCoreApplication::translate("StockPage", "danger", nullptr)));
        Stock_searchLineEdit->setPlaceholderText(QCoreApplication::translate("StockPage", "\342\214\225   Rechercher un article, un lot, un \303\251tat...", nullptr));
        Stock_searchLineEdit->setObjectName(QCoreApplication::translate("StockPage", "stockSearch", nullptr));
        Stock_categoryFilter->setItemText(0, QCoreApplication::translate("StockPage", "Toutes les cat\303\251gories", nullptr));
        Stock_categoryFilter->setItemText(1, QCoreApplication::translate("StockPage", "Chiens", nullptr));
        Stock_categoryFilter->setItemText(2, QCoreApplication::translate("StockPage", "Chats", nullptr));
        Stock_categoryFilter->setItemText(3, QCoreApplication::translate("StockPage", "Oiseaux", nullptr));
        Stock_categoryFilter->setItemText(4, QCoreApplication::translate("StockPage", "Poissons", nullptr));
        Stock_categoryFilter->setItemText(5, QCoreApplication::translate("StockPage", "Rongeurs", nullptr));
        Stock_categoryFilter->setItemText(6, QCoreApplication::translate("StockPage", "Mat\303\251riel Clinique", nullptr));

        Stock_categoryFilter->setPlaceholderText(QString());
        Stock_categoryFilter->setObjectName(QCoreApplication::translate("StockPage", "stockCategoryFilter", nullptr));
        Stock_localFilter->setItemText(0, QCoreApplication::translate("StockPage", "Tous les locaux", nullptr));

#if QT_CONFIG(accessibility)
        Stock_localFilter->setAccessibleName(QCoreApplication::translate("StockPage", "Filtrer par local", nullptr));
#endif // QT_CONFIG(accessibility)
        Stock_sortFilter->setItemText(0, QCoreApplication::translate("StockPage", "Tri : par d\303\251faut", nullptr));
        Stock_sortFilter->setItemText(1, QCoreApplication::translate("StockPage", "Quantit\303\251 : croissante", nullptr));
        Stock_sortFilter->setItemText(2, QCoreApplication::translate("StockPage", "Quantit\303\251 : d\303\251croissante", nullptr));
        Stock_sortFilter->setItemText(3, QCoreApplication::translate("StockPage", "\303\211ch\303\251ance : plus proche", nullptr));
        Stock_sortFilter->setItemText(4, QCoreApplication::translate("StockPage", "\303\211ch\303\251ance : plus \303\251loign\303\251e", nullptr));

        Stock_sortFilter->setPlaceholderText(QString());
        Stock_sortFilter->setObjectName(QCoreApplication::translate("StockPage", "stockSortFilter", nullptr));
        Stock_stateFilter->setItemText(0, QCoreApplication::translate("StockPage", "Tous les \303\251tats", nullptr));
        Stock_stateFilter->setItemText(1, QCoreApplication::translate("StockPage", "Disponible", nullptr));
        Stock_stateFilter->setItemText(2, QCoreApplication::translate("StockPage", "Sous le seuil", nullptr));
        Stock_stateFilter->setItemText(3, QCoreApplication::translate("StockPage", "\303\211ch\303\251ance proche", nullptr));
        Stock_stateFilter->setItemText(4, QCoreApplication::translate("StockPage", "P\303\251rim\303\251", nullptr));

        Stock_stateFilter->setPlaceholderText(QString());
        Stock_stateFilter->setObjectName(QCoreApplication::translate("StockPage", "stockStateFilter", nullptr));
        Stock_stockTable->setObjectName(QCoreApplication::translate("StockPage", "stockTable", nullptr));
        Stock_control_70->setText(QCoreApplication::translate("StockPage", "Gestion avanc\303\251e", nullptr));
        Stock_control_71->setText(QCoreApplication::translate("StockPage", "Factures fournisseurs, alertes et commandes", nullptr));
        stockPurchasesButton->setText(QCoreApplication::translate("StockPage", "\342\226\244   Factures d'achat", nullptr));
        Stock_alertsNavButton->setText(QCoreApplication::translate("StockPage", "\342\232\240   Alertes de stock (11)", nullptr));
        Stock_alertsNavButton->setObjectName(QCoreApplication::translate("StockPage", "stockAlertsButton", nullptr));
        stockReplenishmentButton->setText(QCoreApplication::translate("StockPage", "\342\206\273   R\303\251approvisionnement", nullptr));
        Stock_footerLabel->setText(QCoreApplication::translate("StockPage", "19 / 19 articles", nullptr));
        Stock_control_77->setText(QCoreApplication::translate("StockPage", "Stock du centre \302\267 connexion commune", nullptr));
    } // retranslateUi

};

namespace Ui {
    class StockPage: public Ui_StockPage {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PAGE_STOCK_H
