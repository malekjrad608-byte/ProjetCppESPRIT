#ifndef PDFHELPER_H
#define PDFHELPER_H

#include <QImage>
#include <QString>
#include <QTextDocument>
#include <QUrl>
#include <QVariant>

// Ajoute le logo ANIWORLD dans le document et renvoie le bloc HTML a placer
// tout en haut de la page (logo centre, puis le contenu commence en dessous).
inline QString logoPdfHtml(QTextDocument &document, int largeur = 110)
{
    QImage logo(QStringLiteral(":/employes/logo.png"));
    if (logo.isNull())
        return QString();
    document.addResource(QTextDocument::ImageResource,
                         QUrl(QStringLiteral("aniworld_logo")), QVariant::fromValue(logo));
    return QStringLiteral("<div style='text-align:center;margin-bottom:6px;'>"
                          "<img src='aniworld_logo' width='%1' height='%1'></div>").arg(largeur);
}

#endif // PDFHELPER_H
