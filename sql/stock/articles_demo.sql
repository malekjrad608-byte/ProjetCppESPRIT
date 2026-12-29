-- ============================================================================
-- ARTICLES DE DEMONSTRATION DU STOCK (facultatif)
-- SQL Developer, touche F5. Application Qt fermee.
-- Ajoute 19 articles dans STOCK. Un article dont la reference existe deja est ignore ;
-- aucun article existant n'est modifie ni supprime.
-- Le local et les autres colonnes (prix, fournisseur...) sont copies d'un article existant.
-- Aucun COMMIT automatique : verifier le SELECT, puis COMMIT; ou ROLLBACK;
-- (UNISTR = lettres accentuees, pour eviter les problemes d'encodage)
-- ============================================================================
SET SERVEROUTPUT ON
ALTER SESSION SET NLS_DATE_FORMAT = 'YYYY-MM-DD';
ALTER SESSION SET NLS_TIMESTAMP_FORMAT = 'YYYY-MM-DD';

DECLARE
  modele STOCK%ROWTYPE;
  PROCEDURE ajouter(p_nom VARCHAR2, p_type VARCHAR2, p_ref VARCHAR2, p_qte NUMBER, p_seuil NUMBER, p_date VARCHAR2) IS
    n NUMBER;
    r STOCK%ROWTYPE;
  BEGIN
    SELECT COUNT(*) INTO n FROM STOCK WHERE TRIM(REF_ARTICLE) = p_ref;
    IF n > 0 THEN
      DBMS_OUTPUT.PUT_LINE('Deja present : ' || p_ref);
      RETURN;
    END IF;
    r := modele;
    SELECT MAX(ID_ARTICLE) + 1 INTO r.ID_ARTICLE FROM STOCK;
    r.REF_ARTICLE   := p_ref;
    r.NOM_ARTICLE   := p_nom;
    r.LOT           := p_ref;
    r.TYPE_ARTICLE  := p_type;
    r.QUANTITE_DISP := p_qte;
    r.SEUIL_MIN     := p_seuil;
    r.DATE_ECHEANCE := p_date;
    INSERT INTO STOCK VALUES r;
    DBMS_OUTPUT.PUT_LINE('Ajoute : ' || p_ref);
  END;
BEGIN
  SELECT * INTO modele FROM STOCK WHERE ID_LOCAL IS NOT NULL AND ROWNUM = 1;
  ajouter('[CHIEN] Croquettes Royal Canin Adulte', 'Chiens', 'DOG-F-01', 15, 5, '2027-11-22');
  ajouter('[CHIEN] Shampooing Poils Longs', 'Chiens', 'DOG-S-02', 8, 5, '2028-05-10');
  ajouter('[CHIEN] Vaccin Rage/Parvovirose', 'Chiens', 'DOG-V-03', 2, 10, '2026-10-15');
  ajouter(TO_CHAR(UNISTR('[CHIEN] Vermifuge comprim\00E9s (Dwa)')), 'Chiens', 'DOG-M-04', 45, 15, '2028-01-05');
  ajouter(TO_CHAR(UNISTR('[CHAT] P\00E2t\00E9e Saumon (Chat St\00E9rilis\00E9)')), 'Chats', 'CAT-F-01', 24, 10, '2027-08-30');
  ajouter('[CHAT] Shampooing Sec Mousse', 'Chats', 'CAT-S-02', 5, 5, '2028-02-14');
  ajouter('[CHAT] Vaccin Typhus/Coryza', 'Chats', 'CAT-V-03', 12, 10, '2026-12-20');
  ajouter('[CHAT] Gouttes anti-puces (Dwa)', 'Chats', 'CAT-M-04', 3, 8, '2026-11-01');
  ajouter(TO_CHAR(UNISTR('[OISEAU] M\00E9lange Graines Canaris')), 'Oiseaux', 'BIRD-F-01', 2, 5, '2026-11-10');
  ajouter('[OISEAU] Spray Anti-parasites Plumes', 'Oiseaux', 'BIRD-S-02', 7, 3, '2028-09-25');
  ajouter(TO_CHAR(UNISTR('[OISEAU] Compl\00E9ment Vitamines (Dwa)')), 'Oiseaux', 'BIRD-M-03', 1, 3, '2026-10-20');
  ajouter('[POISSON] Flocons Alimentaires TetraMin', 'Poissons', 'FISH-F-01', 20, 10, '2029-01-01');
  ajouter('[POISSON] Traitement Eau Anti-chlore', 'Poissons', 'FISH-M-02', 4, 5, '2027-07-15');
  ajouter('[POISSON] Gouttes Anti-fongiques (Dwa)', 'Poissons', 'FISH-M-03', 12, 4, '2028-03-22');
  ajouter(TO_CHAR(UNISTR('[HAMSTER] M\00E9lange complet Rongeurs')), 'Rongeurs', 'HAM-F-01', 10, 5, '2027-06-18');
  ajouter('[HAMSTER] Shampooing poudre', 'Rongeurs', 'HAM-S-02', 6, 3, '2028-04-11');
  ajouter('[HAMSTER] Vitamines en gouttes (Dwa)', 'Rongeurs', 'HAM-M-03', 15, 5, '2027-09-09');
  ajouter(TO_CHAR(UNISTR('[MAT\00C9RIEL] Compresses st\00E9riles')), TO_CHAR(UNISTR('Mat\00E9riel Clinique')), 'CP-2606', 30, 20, '2026-10-31');
  ajouter(TO_CHAR(UNISTR('[MAT\00C9RIEL] Seringues 5ml')), TO_CHAR(UNISTR('Mat\00E9riel Clinique')), 'SER-05', 200, 50, '2029-12-31');
END;
/

SELECT ID_ARTICLE, REF_ARTICLE, NOM_ARTICLE, LOT, QUANTITE_DISP, SEUIL_MIN, DATE_ECHEANCE FROM STOCK ORDER BY ID_ARTICLE;
-- COMMIT;
