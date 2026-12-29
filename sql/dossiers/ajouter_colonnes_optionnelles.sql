-- ============================================================================
-- OPTIONNEL : colonnes supplémentaires de la table MEDICAL
-- À lancer dans SQL Developer (F5) pour que ces informations soient ENREGISTRÉES dans Oracle
-- (sinon elles restent en mémoire jusqu'à la fermeture de l'application).
-- Ajoute seulement les colonnes manquantes ; ne modifie ni ne supprime rien d'existant.
-- Peut être relancé sans erreur. À valider par l'équipe si la base est partagée.
-- ============================================================================
SET SERVEROUTPUT ON
DECLARE
  PROCEDURE ajouter(p_col VARCHAR2, p_type VARCHAR2) IS
    n NUMBER;
  BEGIN
    SELECT COUNT(*) INTO n FROM USER_TAB_COLUMNS
     WHERE TABLE_NAME = 'MEDICAL' AND COLUMN_NAME = p_col;
    IF n = 0 THEN
      EXECUTE IMMEDIATE 'ALTER TABLE MEDICAL ADD (' || p_col || ' ' || p_type || ')';
      DBMS_OUTPUT.PUT_LINE('Colonne ' || p_col || ' ajoutée.');
    ELSE
      DBMS_OUTPUT.PUT_LINE('Colonne ' || p_col || ' déjà présente.');
    END IF;
  END;
BEGIN
  ajouter('EMAIL',              'VARCHAR2(100)');
  ajouter('TRAITEMENT',         'VARCHAR2(500)');
  ajouter('SEXE',               'VARCHAR2(10)');
  ajouter('VACCINATIONS',       'VARCHAR2(200)');
  ajouter('ALLERGIES',          'VARCHAR2(200)');
  ajouter('OBSERVATIONS',       'VARCHAR2(500)');
  ajouter('STATUT_VACCINATION', 'VARCHAR2(30)');
END;
/
-- Vérification :
-- DESC MEDICAL;
-- Fermer puis relancer l'application après l'exécution.
