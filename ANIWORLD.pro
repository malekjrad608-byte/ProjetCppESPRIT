# ANIWORLD - application integree : Services, Stock, Employes, Locaux, Dossiers medicaux
QT += core gui widgets sql network svg printsupport serialport concurrent
CONFIG += c++17
TEMPLATE = app
TARGET = ANIWORLD

msvc: QMAKE_CXXFLAGS += /utf-8
win32: LIBS += -lcrypt32 -ladvapi32
win32: RC_ICONS = resources/aniworld.ico

INCLUDEPATH += src src/database src/ui

# Fenetre principale, connexion, login et module Services
SOURCES += \
    src/appcontroller.cpp \
    src/arduino/arduinobalance.cpp \
    src/arduino/arduinousbbadge.cpp \
    src/auth/accounts.cpp \
    src/database/connection.cpp \
    src/database/databasemanager.cpp \
    src/database/oracleconnection.cpp \
    src/dialogs/scaleweighingdialog.cpp \
    src/dialogs/servicedialog.cpp \
    src/dialogs/serviceplanningdialog.cpp \
    src/dialogs/servicestatisticsdialog.cpp \
    src/login/loginvisuals.cpp \
    src/login/loginwindow.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/models/employeequeries.cpp \
    src/models/invoicemodel.cpp \
    src/models/modulesupplements.cpp \
    src/models/relationmodel.cpp \
    src/models/service.cpp \
    src/models/serviceanalytics.cpp \
    src/models/servicereferences.cpp \
    src/ui/design.cpp \
    src/ui/fieldvalidator.cpp \
    src/ui/invoice.cpp \
    src/ui/motion.cpp \
    src/ui/servicereport.cpp \
    src/widgets/animatedbutton.cpp \
    src/widgets/animatedlogo.cpp \
    src/widgets/animatedpanel.cpp \
    src/widgets/dashboardwidget.cpp \
    src/widgets/servicecard.cpp \
    src/widgets/servicecurve.cpp \
    src/widgets/servicetimetable.cpp \
    src/widgets/servicewidget.cpp

HEADERS += \
    src/appcontroller.h \
    src/arduino/arduinobalance.h \
    src/arduino/arduinousbbadge.h \
    src/auth/accounts.h \
    src/database/connection.h \
    src/database/databasemanager.h \
    src/database/oracleconnection.h \
    src/dialogs/scaleweighingdialog.h \
    src/dialogs/servicedialog.h \
    src/dialogs/serviceplanningdialog.h \
    src/dialogs/servicestatisticsdialog.h \
    src/login/loginvisuals.h \
    src/login/loginwindow.h \
    src/mainwindow.h \
    src/models/employeequeries.h \
    src/models/invoicemodel.h \
    src/models/modelrows.h \
    src/models/modulesupplements.h \
    src/models/relationmodel.h \
    src/models/service.h \
    src/models/serviceanalytics.h \
    src/models/servicereferences.h \
    src/ui/design.h \
    src/ui/fieldvalidator.h \
    src/ui/formvalidation.h \
    src/ui/invoice.h \
    src/ui/localchoice.h \
    src/ui/motion.h \
    src/ui/relationchoices.h \
    src/ui/servicereport.h \
    src/widgets/animatedbutton.h \
    src/widgets/animatedlogo.h \
    src/widgets/animatedpanel.h \
    src/widgets/dashboardwidget.h \
    src/widgets/servicecard.h \
    src/widgets/servicecurve.h \
    src/widgets/servicetimetable.h \
    src/widgets/servicewidget.h

FORMS += src/mainwindow.ui
RESOURCES += resources/services.qrc resources/designer.qrc

# Modules de l'equipe
include(src/modules/stock/stock.pri)
include(src/modules/employes/employes.pri)
include(src/modules/locaux/locaux.pri)
include(src/modules/dossiers/dossiers.pri)
