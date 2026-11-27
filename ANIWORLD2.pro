QT += core gui widgets sql printsupport network
QT += concurrent

CONFIG += c++17
CONFIG += console      # qDebug() visible dans la console (Atelier Connexion)

TARGET = ANIWORLD2
TEMPLATE = app

SOURCES += \
    connection.cpp \
    main.cpp \
    mainwindow.cpp \
    employe.cpp \
    gestionemployes.cpp \
    gmailcomposer.cpp \
    gmailoauthclient.cpp \
    gmailsmtpclient.cpp \
    loginvisuals.cpp

HEADERS += \
    connection.h \
    mainwindow.h \
    employe.h \
    gestionemployes.h \
    gmailcomposer.h \
    gmailoauthclient.h \
    gmailsmtpclient.h \
    mailconfig.h \
    pdfhelper.h \
    gmailprobe.h \
    loginvisuals.h

RESOURCES += \
    resources.qrc

# Windows Credential Manager (stockage local securise du jeton OAuth Google)
win32:LIBS += -ladvapi32
