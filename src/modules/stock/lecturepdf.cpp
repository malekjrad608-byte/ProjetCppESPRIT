#include "lecturepdf.h"
#include <QFile>
#include <cstdio>
#ifdef ANIWORLD_QTPDF
#include <QPdfDocument>
#include <QPdfSelection>
#endif

bool LecturePdf::demandee(const QStringList &arguments) {
    return arguments.size() >= 3 && arguments.at(1) == QStringLiteral("--extract-pdf-helper");
}

int LecturePdf::executer(const QStringList &arguments) {
#ifdef ANIWORLD_QTPDF
    QPdfDocument document;
    document.load(arguments.at(2));
    if (document.status() != QPdfDocument::Status::Ready) return 2;
    QString text;
    const int pageLimit = qMin(document.pageCount(), 100);
    for (int page = 0; page < pageLimit; ++page)
        text += document.getAllText(page).text() + QLatin1Char('\n');
    QFile output;
    if (!output.open(stdout, QIODevice::WriteOnly)) return 3;
    const QByteArray utf8 = text.toUtf8();
    if (output.write(utf8) != utf8.size()) return 4;
    output.flush();
    return text.trimmed().isEmpty() ? 5 : 0;
#else
    Q_UNUSED(arguments);
    return 2;
#endif
}
