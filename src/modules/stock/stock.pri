# Module Stock
# Qt PDF est facultatif : sans lui, la lecture des factures utilise pdftotext s'il est installe.
qtHaveModule(pdf) {
    QT += pdf
    DEFINES += ANIWORLD_QTPDF
}

SOURCES += \
    $$PWD/appelservice.cpp \
    $$PWD/inventoryfeatures.cpp \
    $$PWD/lecturepdf.cpp \
    $$PWD/stock.cpp \
    $$PWD/stockjournal.cpp \
    $$PWD/stockrecord.cpp \
    $$PWD/stockstatscurve.cpp \
    $$PWD/stockwidget.cpp

HEADERS += \
    $$PWD/appelservice.h \
    $$PWD/inventoryfeatures.h \
    $$PWD/lecturepdf.h \
    $$PWD/stock.h \
    $$PWD/stockjournal.h \
    $$PWD/stocklocationchoice.h \
    $$PWD/stockrecord.h \
    $$PWD/stockstatscurve.h \
    $$PWD/stockwidget.h

FORMS += \
    $$PWD/pagestock.ui

RESOURCES += \
    $$PWD/stock.qrc
