# Module Stock

Code : `src/modules/stock` (page `StockWidget`, classe métier `Stock`, lecture/écriture SQL `StockRecord`).

## Base Oracle
- Table `STOCK` : ID_ARTICLE, REF_ARTICLE, NOM_ARTICLE, LOT, QUANTITE_DISP, TYPE_ARTICLE, SEUIL_MIN, DATE_ECHEANCE, ID_LOCAL.
- La vue `STOCK_LOTS` est utilisée si elle existe, sinon la requête équivalente sur `STOCK`.
- ID_ARTICLE : généré par Oracle, sinon MAX+1.
- Facultatif : `sql/stock/ajout_poids_lot.sql` pour enregistrer le poids du lot.
- Fournisseurs, historique des achats et journal des mouvements : fichier local `aniworld_features.ini` (dossier de données de l'application), pas dans Oracle.

## Import des factures PDF
Composant Qt « Qt PDF » recommandé (Maintenance Tool). Sans lui, l'application compile et essaie `pdftotext`, puis l'OCR (Poppler et Tesseract) s'ils sont installés.

## Arduino : appel d'un service
1. Téléverser `arduino/stock_services/services_usb/services_usb.ino` sur une Arduino UNO.
2. Bouton 1 entre D4 et GND, bouton 2 entre D5 et GND.
3. Fermer le Moniteur Série, puis ouvrir la page Stock : la connexion est automatique.
4. Bouton 1 : ouvre la liste puis passe au service suivant. Bouton 2 : confirme et affiche l'alerte.

Wokwi : `services_usb.ino` et `diagram.json` du même dossier. La simulation web ne communique pas avec l'application.
