QT += core gui widgets svg printsupport sql network
CONFIG += c++17

# Chaîne du froid : lecture de l'Arduino par le port série (si le module Qt SerialPort est installé ; sinon simulation seule)
qtHaveModule(serialport) {
    QT += serialport
    DEFINES += HAVE_SERIALPORT
}
TARGET = dossier_medical
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    recordcard.cpp \
    medicalrecord.cpp \
    lookupdata.cpp \
    statscurvewidget.cpp \
    medicalrecorddialog.cpp \
    medicalrecorddetailsdialog.cpp \
    logindialog.cpp \
    loginvisuals.cpp \
    motion.cpp \
    fieldvalidator.cpp \
    Connection.cpp \
    vaccination.cpp \
    smsservice.cpp \
    emailservice.cpp \
    appointment.cpp \
    appointmentdialog.cpp \
    animalpdf.cpp \
    healthwatch.cpp \
    healthwatchdialog.cpp \
    reminderdialog.cpp \
    treatmentadvisor.cpp \
    groomingcut.cpp \
    groomingdialog.cpp \
    coldchain.cpp \
    coldchaindialog.cpp

HEADERS += \
    mainwindow.h \
    recordcard.h \
    medicalrecord.h \
    lookupdata.h \
    statscurvewidget.h \
    medicalrecorddialog.h \
    medicalrecorddetailsdialog.h \
    logindialog.h \
    loginvisuals.h \
    motion.h \
    fieldvalidator.h \
    Connection.h \
    vaccination.h \
    rappelsdb.h \
    smsservice.h \
    emailservice.h \
    appointment.h \
    appointmentdialog.h \
    animalpdf.h \
    healthwatch.h \
    healthwatchdialog.h \
    reminderdialog.h \
    treatmentadvisor.h \
    groomingcut.h \
    groomingdialog.h \
    coldchain.h \
    coldchaindialog.h

FORMS += \
    mainwindow.ui

RESOURCES += \
    resources.qrc
