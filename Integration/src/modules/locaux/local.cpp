#include "local.h"
#include "connection.h"
#include <QSqlError>
#include <QVariant>

// =====================================================================
//  Les 4 etats d'un local (colonne ETAT, texte)
// =====================================================================

const QString Local::Disponible  = QStringLiteral("Disponible");
const QString Local::Occupe      = QStringLiteral("Occupé");
const QString Local::ANettoyer   = QStringLiteral("À nettoyer");
const QString Local::HorsService = QStringLiteral("Hors service");

QStringList Local::etats()
{
    return { Disponible, Occupe, ANettoyer, HorsService };
}

// =====================================================================
//  Methodes metier : la SEULE facon de changer ETAT / OCCUPATION
// =====================================================================

bool Local::peutRecevoirAnimal() const
{
    if (estStock())                // une salle de stock range du materiel, pas des animaux
        return false;
    return (etat == Disponible || etat == Occupe) && occupancy < capacity;
}

bool Local::ajouterAnimal()
{
    if (!peutRecevoirAnimal())
        return false;
    ++occupancy;
    etat = Occupe;
    return true;
}

bool Local::retirerAnimal()
{
    if (occupancy <= 0)
        return false;
    --occupancy;
    if (occupancy == 0)
        etat = ANettoyer;          // le dernier animal est parti : le local doit etre nettoye
    return true;
}

bool Local::signalerANettoyer()
{
    if (etat != Disponible)        // un local occupe ou hors service ne se nettoie pas
        return false;
    etat = ANettoyer;
    return true;
}

bool Local::terminerNettoyage()
{
    if (etat != ANettoyer)
        return false;
    etat = Disponible;
    return true;
}

bool Local::setOutOfService(bool on)
{
    if (on) {
        if (occupancy > 0)         // il faut d'abord liberer les animaux
            return false;
        etat = HorsService;
    } else if (etat == HorsService) {
        etat = Disponible;         // remise en service
    }
    return true;
}

// =====================================================================
//  Affichage
// =====================================================================

RoomState Local::state() const
{
    if (etat == HorsService) return RoomState::OutOfService;
    if (etat == Occupe)      return RoomState::Occupied;
    if (etat == ANettoyer)   return RoomState::ToClean;
    return RoomState::Available;
}

CleaningState Local::getCleaning() const
{
    return etat == ANettoyer ? CleaningState::ToClean : CleaningState::Clean;
}

QString Local::cleaningText() const
{
    return etat == ANettoyer ? QStringLiteral("À nettoyer") : QStringLiteral("Propre");
}

QString Local::floorText() const
{
    return floor == 0 ? QStringLiteral("Rez-de-chaussée")
                      : QStringLiteral("Étage %1").arg(floor);
}

QString Local::floorShort() const
{
    return floor == 0 ? QStringLiteral("RDC") : QStringLiteral("Étage %1").arg(floor);
}

QString Local::iconName() const
{
    if (type == "Consultation")    return QStringLiteral("consult");
    if (type == "Chirurgie")       return QStringLiteral("surgery");
    if (type == "Hospitalisation") return QStringLiteral("bed");
    if (type == "Pension")         return QStringLiteral("home");
    if (type == "Laboratoire")     return QStringLiteral("flask");
    if (type == "Imagerie")        return QStringLiteral("scan");
    if (type == "Isolement")       return QStringLiteral("isolation");
    if (type == "Stock")           return QStringLiteral("stock");
    return QStringLiteral("rooms");
}

bool Local::isUrgentType() const
{
    return type == "Chirurgie" || type == "Isolement";
}

int Local::dureeNettoyage() const
{
    if (type == "Chirurgie" || type == "Isolement") return 30;
    if (type == "Pension")                         return 25;
    if (type == "Hospitalisation")                 return 20;
    if (type == "Laboratoire" || type == "Imagerie") return 15;
    if (type == "Consultation")                    return 10;
    return 15;
}

QStringList Local::types()
{
    return { "Consultation", "Chirurgie", "Hospitalisation", "Pension",
             "Laboratoire", "Imagerie", "Isolement", "Stock" };
}

// =====================================================================
//  CRUD - table LOCAL (meme architecture que l'atelier CRUD)
//  Requetes preparees : prepare() + bindValue() -> protection contre l'injection SQL
// =====================================================================

static QString s_erreur;   // dernier message d'erreur SQL (affiche dans l'interface)

// Message d'erreur lisible : seulement la premiere ligne du message Oracle
// (le pilote ODBC ajoute parfois des caracteres illisibles apres)
static QString texteErreur(const QSqlError &e)
{
    QString t = e.databaseText().trimmed();
    if (t.isEmpty())
        t = e.text().trimmed();
    return t.section('\n', 0, 0).trimmed();
}

QString Local::derniereErreur()
{
    return s_erreur;
}

// Controle de saisie (fait en C++ avant d'envoyer la requete)
QString Local::controleSaisie() const
{
    if (name.trimmed().isEmpty())
        return QStringLiteral("Le nom du local est obligatoire.");
    if (name.trimmed().size() > 150)
        return QStringLiteral("Le nom ne doit pas dépasser 150 caractères.");
    if (type.trimmed().isEmpty())
        return QStringLiteral("Le type du local est obligatoire.");
    if (floor < 0)
        return QStringLiteral("L'étage ne peut pas être négatif.");
    if (capacity < 1 || capacity > 50)
        return QStringLiteral("La capacité doit être comprise entre 1 et 50.");
    if (occupancy < 0 || occupancy > capacity)
        return QStringLiteral("L'occupation doit être comprise entre 0 et la capacité.");
    if (specialty.trimmed().size() > 250)
        return QStringLiteral("La spécialité ne doit pas dépasser 250 caractères.");
    if (!etats().contains(etat))
        return QStringLiteral("État du local invalide.");
    if (etat == HorsService && occupancy > 0)
        return QStringLiteral("Un local hors service ne peut pas contenir d'animaux.");
    if (idService <= 0)
        return QStringLiteral("Choisissez le service du local.");
    if (estStock() && autreSalleStockExiste(id))
        return QStringLiteral("Une seule salle de stock est autorisée.");
    if (aIntervalle && tempMin >= tempMax)
        return QStringLiteral("La température minimale doit être inférieure à la maximale.");
    if (aTemp && (temperature < -30.0 || temperature > 60.0))
        return QStringLiteral("La température doit être comprise entre -30 et 60 °C.");
    return QString();
}

// Lie :temp -> derniere mesure (NULL si la salle n'a pas encore ete mesuree)
// (le formulaire ne change pas la temperature : c'est le capteur qui l'ecrit)
void Local::bindTemperature(QSqlQuery &query) const
{
    const QVariant vide = QVariant(QMetaType::fromType<double>());   // NULL de type nombre
    query.bindValue(":temp", aTemp ? QVariant(temperature) : vide);
    if (intervalleEnBase()) {
        query.bindValue(":tmin", getTempMin());
        query.bindValue(":tmax", getTempMax());
    }
}

bool Local::alerteTemperature() const
{
    return aTemp && etat != HorsService && !temperatureOk(temperature);
}

QString Local::texteTemperature() const
{
    if (!aTemp)
        return QStringLiteral("pas encore mesurée (intervalle %1)").arg(texteIntervalle());
    return QStringLiteral("%1 °C (%2)").arg(temperature, 0, 'f', 1).arg(texteIntervalle());
}

// ---------- Create ----------
bool Local::ajouter()
{
    QSqlQuery query;
    const bool inter = intervalleEnBase();
    query.prepare(QString("INSERT INTO LOCAL (ID_LOCAL, NOM_LOCAL, TYPE, ETAGE, CAPACITE, "
                          "SPECIALITE, ETAT, ID_SERV, TEMPERATURE%1) "
                          "VALUES (:id, :name, :type, :floor, :capacity, :specialty, :etat, :service, :temp%2)")
                      .arg(inter ? ", TEMP_MIN, TEMP_MAX" : "", inter ? ", :tmin, :tmax" : ""));
    query.bindValue(":id", id);
    query.bindValue(":name", name.trimmed());
    query.bindValue(":type", type);
    query.bindValue(":floor", floor);
    query.bindValue(":capacity", capacity);
    query.bindValue(":specialty", specialty.trimmed());
    query.bindValue(":etat", etat);
    query.bindValue(":service", idService);
    bindTemperature(query);

    bool ok = query.exec();
    s_erreur = ok ? QString() : texteErreur(query.lastError());
    return ok;
}

// ---------- Read ----------
QSqlQueryModel *Local::afficher()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT ID_LOCAL, NOM_LOCAL, TYPE, ETAGE, CAPACITE, SPECIALITE, "
                    "ETAT, ID_SERV, TEMPERATURE"
                    + QString(intervalleEnBase() ? ", TEMP_MIN, TEMP_MAX" : "")
                    + " FROM LOCAL ORDER BY ID_LOCAL");
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Type"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Étage"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Capacité"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Spécialité"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("État"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Service"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("Température"));
    s_erreur = model->lastError().isValid() ? texteErreur(model->lastError()) : QString();
    return model;
}

// ---------- Update ----------
bool Local::modifier()
{
    QSqlQuery query;
    query.prepare(QString("UPDATE LOCAL SET NOM_LOCAL = :name, TYPE = :type, ETAGE = :floor, "
                  "CAPACITE = :capacity, SPECIALITE = :specialty, ETAT = :etat, "
                  "ID_SERV = :service, TEMPERATURE = :temp%1 "
                  "WHERE ID_LOCAL = :id")
                      .arg(intervalleEnBase() ? ", TEMP_MIN = :tmin, TEMP_MAX = :tmax" : ""));
    query.bindValue(":id", id);
    query.bindValue(":name", name.trimmed());
    query.bindValue(":type", type);
    query.bindValue(":floor", floor);
    query.bindValue(":capacity", capacity);
    query.bindValue(":specialty", specialty.trimmed());
    query.bindValue(":etat", etat);
    query.bindValue(":service", idService);
    bindTemperature(query);

    bool ok = query.exec();
    s_erreur = ok ? QString() : texteErreur(query.lastError());
    return ok;
}

// ---------- Delete ----------
bool Local::supprimer(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM LOCAL WHERE ID_LOCAL = :id");
    query.bindValue(":id", id);

    bool ok = query.exec();
    s_erreur = ok ? QString() : texteErreur(query.lastError());
    return ok;
}

// Prochain identifiant libre, calcule par Oracle (fiable meme si la liste en memoire est vide)
int Local::prochainId()
{
    QSqlQuery query;
    if (query.exec("SELECT NVL(MAX(ID_LOCAL), 100) + 1 FROM LOCAL") && query.next())
        return query.value(0).toInt();
    return 0;
}

// Liste des services (pour choisir le service d'un local dans le formulaire)
QList<QPair<int, QString>> Local::services()
{
    QList<QPair<int, QString>> liste;
    QSqlQuery query;
    if (query.exec("SELECT ID_SERV, CATEGORIE, PRESTATION FROM SERVICE ORDER BY ID_SERV")) {
        while (query.next())
            liste.append({ query.value(0).toInt(),
                           query.value(1).toString() + " - " + query.value(2).toString() });
    }
    return liste;
}

// Transforme une ligne du SELECT (meme ordre de colonnes que afficher()) en objet Local
Local Local::fromRecord(const QSqlRecord &r)
{
    Local l;
    l.id = r.value(0).toInt();
    l.name = r.value(1).toString();
    l.type = r.value(2).toString();
    l.floor = r.value(3).toInt();
    l.capacity = qMax(1, r.value(4).toInt());
    l.specialty = r.value(5).toString();
    l.etat = r.value(6).toString();
    l.idService = r.value(7).toInt();
    // temperature mesuree par le capteur (NULL = pas encore mesuree)
    if (!r.value(8).isNull())
        l.setTemperature(r.value(8).toDouble());
    if (r.count() > 10 && !r.value(9).isNull() && !r.value(10).isNull())
        l.setIntervalle(r.value(9).toDouble(), r.value(10).toDouble());

    // La table LOCAL n'a pas de colonne OCCUPATION (modele de l'equipe) :
    // le nombre d'animaux est garde en memoire. Un local "Occupé" relu dans la base
    // contient donc au moins 1 animal.
    if (!etats().contains(l.etat))
        l.etat = Disponible;
    l.occupancy = (l.etat == Occupe) ? 1 : 0;
    return l;
}

// =====================================================================
//  Regles de la salle de stock (utilisees par les cartes, le plan, le formulaire)
// =====================================================================

// Intervalle conseille selon le type de salle (modifiable salle par salle dans le formulaire)
QPair<double, double> Local::intervalleParDefaut(const QString &type)
{
    if (type == "Stock")           return { 2, 8 };      // vaccins
    if (type == "Chirurgie")       return { 18, 24 };
    if (type == "Imagerie")        return { 18, 24 };
    if (type == "Hospitalisation") return { 20, 25 };
    if (type == "Isolement")       return { 20, 25 };
    if (type == "Pension")         return { 16, 26 };
    return { 18, 25 };                                    // Consultation, Laboratoire...
}

bool Local::intervalleEnBase()
{
    static int present = -1;                              // verifie une seule fois
    if (present < 0 && Connection::createInstance().isOpen())
        present = Connection::createInstance().colonneExiste("LOCAL", "TEMP_MIN")
                  && Connection::createInstance().colonneExiste("LOCAL", "TEMP_MAX");
    return present == 1;
}

QString Local::texteIntervalle() const
{
    return QStringLiteral("%1 à %2 °C").arg(getTempMin()).arg(getTempMax());
}

// Controle de saisie : y a-t-il deja une AUTRE salle de stock dans la base ?
// (une seule salle de stock car il n'y a qu'un seul capteur)
bool Local::autreSalleStockExiste(int idExclu)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM LOCAL WHERE TYPE = :type AND ID_LOCAL <> :id");
    query.bindValue(":type", QStringLiteral("Stock"));
    query.bindValue(":id", idExclu);
    if (query.exec() && query.next())
        return query.value(0).toInt() > 0;
    return false;
}
