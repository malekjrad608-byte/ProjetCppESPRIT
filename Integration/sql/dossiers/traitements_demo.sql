-- ============================================================================
-- TRAITEMENTS DE DEMONSTRATION (STOCK + MEDICAL.TRAITEMENT)
-- SQL Developer, connexion rawand, touche F5. Application Qt fermee.
-- - Renomme les 2 articles de test, puis ajoute les traitements manquants dans STOCK.
-- - Un nouvel article copie les autres colonnes (prix, fournisseur, dates...) d'un article
--   existant : a corriger ensuite dans Gestion de stock.
-- - MEDICAL : remplit TRAITEMENT seulement si vide ou s'il contient un nom de test.
-- Aucun COMMIT automatique : verifier les 2 SELECT, puis COMMIT; ou ROLLBACK;
-- (UNISTR = lettres accentuees, pour eviter les problemes d'encodage)
-- ============================================================================
SET SERVEROUTPUT ON

UPDATE STOCK SET NOM_ARTICLE = 'Antibiotique'       WHERE TRIM(NOM_ARTICLE) = 'atttt';
UPDATE STOCK SET NOM_ARTICLE = 'Anti-inflammatoire', QUANTITE_DISP = 25 WHERE TRIM(NOM_ARTICLE) = 'dfgohliu';

DECLARE
  PROCEDURE ajouter(p_nom VARCHAR2, p_qte NUMBER) IS
    n NUMBER;
    r STOCK%ROWTYPE;
  BEGIN
    SELECT COUNT(*) INTO n FROM STOCK WHERE LOWER(TRIM(NOM_ARTICLE)) = LOWER(p_nom);
    IF n > 0 THEN
      DBMS_OUTPUT.PUT_LINE('Deja present : ' || p_nom);
      RETURN;
    END IF;
    SELECT * INTO r FROM STOCK WHERE ROWNUM = 1;
    SELECT MAX(ID_ARTICLE) + 1 INTO r.ID_ARTICLE FROM STOCK;
    r.NOM_ARTICLE   := p_nom;
    r.QUANTITE_DISP := p_qte;
    INSERT INTO STOCK VALUES r;
    DBMS_OUTPUT.PUT_LINE('Ajoute : ' || p_nom);
  END;
BEGIN
  ajouter('Antibiotique', 31);
  ajouter('Anti-inflammatoire', 25);
  ajouter('Antiparasitaire externe', 20);
  ajouter('Vermifuge', 35);
  ajouter('Probiotique', 15);
  ajouter('Nettoyant auriculaire', 12);
  ajouter('Antiseptique', 18);
  ajouter(TO_CHAR(UNISTR('Shampoing m\00E9dicamenteux')), 10);
  ajouter('Vaccin antirabique', 20);
END;
/

UPDATE MEDICAL SET TRAITEMENT =
  CASE
    WHEN LOWER(DIAGNOSTIC) LIKE '%gastr%'   THEN TO_CHAR(UNISTR('R\00E9gime digestif; Probiotique'))
    WHEN LOWER(DIAGNOSTIC) LIKE '%otite%'   THEN 'Nettoyant auriculaire; Antibiotique'
    WHEN LOWER(DIAGNOSTIC) LIKE '%dermat%'  THEN TO_CHAR(UNISTR('Shampoing m\00E9dicamenteux; Antiparasitaire externe'))
    WHEN LOWER(DIAGNOSTIC) LIKE '%respir%'  THEN 'Antibiotique; Repos au chaud'
    WHEN LOWER(DIAGNOSTIC) LIKE '%parasit%' THEN 'Vermifuge; Antiparasitaire externe'
    WHEN LOWER(DIAGNOSTIC) LIKE '%plaie%'   THEN 'Antiseptique; Pansement'
    WHEN LOWER(DIAGNOSTIC) LIKE '%routine%' THEN 'Vermifuge'
    ELSE NULL
  END
WHERE TRAITEMENT IS NULL
   OR LOWER(TRAITEMENT) LIKE '%atttt%'
   OR LOWER(TRAITEMENT) LIKE '%dfgohliu%';

SELECT ID_ARTICLE, NOM_ARTICLE, QUANTITE_DISP FROM STOCK ORDER BY NOM_ARTICLE;
SELECT ID_DOSSIER, NOM_ANIMAL, DBMS_LOB.SUBSTR(DIAGNOSTIC, 60, 1) AS DIAGNOSTIC, TRAITEMENT FROM MEDICAL ORDER BY ID_DOSSIER;

-- Si tout est correct :
-- COMMIT;
-- Sinon :
-- ROLLBACK;
