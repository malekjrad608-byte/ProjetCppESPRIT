#include "pdfreport.h"

#include <QDateTime>
#include <QFile>
#include <QLocale>
#include <QMap>
#include <QSet>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPixmap>
#include <QTextDocument>
#include <QUrl>
#include <algorithm>

namespace PdfReport {

namespace {

// =====================================================================
//  Rapport PDF = FICHE DE TRAVAIL de l'agent de nettoyage
//  (pas de statistiques ici : elles sont dans la fenetre Statistiques)
//
//  Ordre de passage :
//    1. blocs operatoires (Chirurgie) : indispensables pour les operations
//    2. locaux "bloquants" : plus aucune place libre de ce type dans la clinique
//    3. les autres, etage par etage (on ne monte / descend qu'une fois)
//    4. isolement TOUJOURS en dernier (zone contaminee, materiel dedie)
// =====================================================================

// protocole a suivre selon le type de local (la duree vient de Local::dureeNettoyage)
QString protocolFor(const QString &type)
{
    if (type == "Chirurgie")       return QStringLiteral("Désinfection aseptique complète : sol, table, scialytique ; changer les champs");
    if (type == "Isolement")       return QStringLiteral("Tenue de protection, matériel dédié, déchets contaminés à part");
    if (type == "Hospitalisation") return QStringLiteral("Cages et boxes, gamelles, litière, désinfection des surfaces");
    if (type == "Pension")         return QStringLiteral("Boxes, gamelles, litière, sol");
    if (type == "Laboratoire")     return QStringLiteral("Paillasses et matériel, déchets biologiques à part");
    if (type == "Imagerie")        return QStringLiteral("Table et appareil (produit adapté), sol");
    if (type == "Consultation")    return QStringLiteral("Table d'examen, sol, poubelles");
    return QStringLiteral("Nettoyage standard des surfaces et du sol");
}

// rang dans l'ordre de passage (plus petit = plus tot)
int passRank(const Local &l, const QSet<QString> &blockingTypes)
{
    if (l.getType() == "Isolement") return 3;
    if (l.getType() == "Chirurgie") return 0;
    if (blockingTypes.contains(l.getType())) return 1;
    return 2;
}

QString priorityCell(int rank)
{
    switch (rank) {
    case 0: return QStringLiteral("<td bgcolor=\"#fbe9e8\"><b><font color=\"#c0504d\">Bloc opératoire</font></b></td>");
    case 1: return QStringLiteral("<td bgcolor=\"#fff4e2\"><b><font color=\"#b97712\">Bloquant</font></b></td>");
    case 3: return QStringLiteral("<td bgcolor=\"#eef2f3\"><b><font color=\"#5f7278\">Contaminé : en dernier</font></b></td>");
    default: return QStringLiteral("<td>Normale</td>");
    }
}

QString duration(int minutes)
{
    if (minutes < 60)
        return QStringLiteral("%1 min").arg(minutes);
    return QStringLiteral("%1 h %2").arg(minutes / 60).arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

QString th(const QString &text)
{
    return QStringLiteral("<td bgcolor=\"#2f7482\"><b><font color=\"#ffffff\">%1</font></b></td>").arg(text);
}

QString td(const QString &text, const QString &extra = QString())
{
    return QStringLiteral("<td %1>%2</td>").arg(extra, text);
}

} // namespace

bool generate(const QList<Local> &all, const QString &path, QString *error)
{
    QFile probe(path);
    if (!probe.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("Impossible d'écrire dans « %1 ». Ferme le PDF s'il est déjà ouvert.").arg(path);
        return false;
    }
    probe.close();

    const QDateTime now = QDateTime::currentDateTime();
    const QLocale fr(QLocale::French);

    // types "bloquants" : il ne reste plus aucune place libre de ce type
    QMap<QString, int> freeByType;
    for (const Local &l : all) {
        freeByType[l.getType()] += 0;
        if (l.peutRecevoirAnimal())
            freeByType[l.getType()] += l.getCapacity() - l.getOccupancy();
    }
    QSet<QString> blocking;
    for (auto it = freeByType.cbegin(); it != freeByType.cend(); ++it)
        if (it.value() == 0)
            blocking.insert(it.key());

    QList<Local> todo;
    QStringList busyNames, oosNames;
    for (const Local &l : all) {
        if (l.getEtat() == Local::ANettoyer)
            todo.append(l);
        else if (l.getEtat() == Local::Occupe)
            busyNames << l.getName().toHtmlEscaped();
        else if (l.getEtat() == Local::HorsService)
            oosNames << l.getName().toHtmlEscaped();
    }
    std::stable_sort(todo.begin(), todo.end(), [&](const Local &a, const Local &b) {
        const int ra = passRank(a, blocking), rb = passRank(b, blocking);
        if (ra != rb)
            return ra < rb;
        return a.getFloor() < b.getFloor();
    });
    int totalMin = 0;
    for (const Local &l : todo)
        totalMin += l.dureeNettoyage();

    QString h;
    h += "<html><body style=\"font-family:'Segoe UI',Arial,sans-serif; font-size:10pt; color:#1d3b44;\">";

    // en-tete
    h += "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>"
         "<td width=\"80\"><img src=\"logo\" width=\"64\" height=\"64\"></td>"
         "<td><span style=\"font-size:22pt; font-weight:bold; color:#1f5560;\">ANIWORLD</span><br>"
         "<span style=\"font-size:14pt; color:#2f7482;\">Fiche de travail : nettoyage des locaux</span></td>";
    h += QStringLiteral("<td align=\"right\"><span style=\"color:#6f8a92;\">Édité le %1</span></td></tr></table>")
             .arg(fr.toString(now, "dddd d MMMM yyyy 'à' HH:mm"));
    h += "<hr>";

    if (todo.isEmpty()) {
        h += "<p style=\"font-size:13pt;\"><font color=\"#2e8b57\"><b>Aucun local à nettoyer pour le moment.</b></font></p>";
    } else {
        // consigne principale en une phrase
        h += QStringLiteral("<p style=\"font-size:12pt;\"><b>%1 local(aux) à nettoyer</b> · durée estimée "
                            "<b>%2</b> · commencer par <b>%3</b> (%4)</p>")
                 .arg(todo.size()).arg(duration(totalMin))
                 .arg(todo.first().getName().toHtmlEscaped(), todo.first().floorShort());

        // ordre de passage
        h += "<p><b><font color=\"#1f5560\" size=\"4\">Ordre de passage</font></b></p>";
        h += "<table border=\"1\" cellspacing=\"0\" cellpadding=\"6\" width=\"100%\" style=\"border-color:#cfdde1; border-style:solid;\"><tr>";
        h += th("N°") + th("Local") + th("Étage") + th("Priorité") + th("Protocole") + th("Durée")
             + th("Fait") + th("Heure") + th("Remarque");
        h += "</tr>";
        int n = 0;
        for (const Local &l : todo) {
            h += "<tr>";
            h += td(QStringLiteral("<b>%1</b>").arg(++n), "align=\"center\"");
            h += td("<b>" + l.getName().toHtmlEscaped() + "</b><br><font color=\"#6f8a92\">"
                    + l.getType().toHtmlEscaped() + "</font>");
            h += td(l.floorShort());
            h += priorityCell(passRank(l, blocking));
            h += td(protocolFor(l.getType()));
            h += td(duration(l.dureeNettoyage()), "align=\"center\"");
            h += td("<font size=\"5\">&#9744;</font>", "align=\"center\"");
            h += td("____ h ____");
            h += td("&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;");
            h += "</tr>";
        }
        h += "</table>";
    }

    // ou ne PAS aller (une ligne chacun, pas de tableau)
    h += "<p>&nbsp;</p>";
    if (!busyNames.isEmpty())
        h += QStringLiteral("<p><b>Ne pas entrer (animaux présents) :</b> %1</p>").arg(busyNames.join(", "));
    if (!oosNames.isEmpty())
        h += QStringLiteral("<p><b>Hors service (ne pas nettoyer) :</b> %1</p>").arg(oosNames.join(", "));

    // signatures
    h += "<p>&nbsp;</p><table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\"><tr>"
         "<td>Agent d'entretien : ______________________</td>"
         "<td>Début : ______ h ______</td>"
         "<td>Fin : ______ h ______</td>"
         "<td>Validé par : ______________________</td></tr></table>";
    h += "<p><font color=\"#6f8a92\" size=\"2\">Consignes : suivre l'ordre de passage. L'isolement se fait toujours en dernier "
         "avec le matériel dédié. Cocher « Fait » et noter l'heure après chaque local, signaler toute anomalie dans « Remarque ». "
         "Un local n'est rendu disponible dans l'application qu'après validation du nettoyage.</font></p>";
    h += "</body></html>";

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);
    writer.setTitle(QStringLiteral("ANIWORLD - Fiche de travail nettoyage"));
    writer.setCreator(QStringLiteral("ANIWORLD"));

    QTextDocument doc;
    doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("logo")),
                    QVariant::fromValue(QPixmap(QStringLiteral(":/locaux/images/logo.png"))));
    doc.setHtml(h);
    doc.print(&writer);
    return true;
}

} // namespace PdfReport
