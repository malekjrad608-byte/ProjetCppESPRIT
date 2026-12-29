-- ============================================================================
--  E-MAIL DU PROPRIÉTAIRE (remplace le téléphone pour les rappels) : colonne EMAIL dans MEDICAL
--  À VALIDER PAR L'ÉQUIPE avant de lancer (modification de la structure de la table MEDICAL).
--  - Ajoute UNE colonne facultative VARCHAR2(100) ; ne modifie ni ne supprime aucune donnée ni colonne
--    (l'ancienne colonne TELEPHONE reste en place, simplement plus utilisée par l'application).
--  - Sans cette colonne, l'application fonctionne quand même : les e-mails saisis restent en mémoire
--    jusqu'à la fermeture de l'application (elle ne crée jamais la colonne toute seule).
--  À lancer UNE seule fois dans SQL Developer (F5), puis fermer et relancer l'application.
-- ============================================================================
DECLARE
  n NUMBER;
BEGIN
  SELECT COUNT(*) INTO n FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'MEDICAL' AND COLUMN_NAME = 'EMAIL';
  IF n = 0 THEN
    EXECUTE IMMEDIATE 'ALTER TABLE MEDICAL ADD (EMAIL VARCHAR2(100))';
    DBMS_OUTPUT.PUT_LINE('Colonne EMAIL ajoutée.');
  ELSE
    DBMS_OUTPUT.PUT_LINE('Colonne EMAIL déjà présente : rien à faire.');
  END IF;
END;
/
-- Vérification :
-- DESC MEDICAL;
-- Pour annuler (supprime seulement cette colonne) :
-- ALTER TABLE MEDICAL DROP COLUMN EMAIL;
