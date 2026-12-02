-- ============================================================================
--  CHAÎNE DU FROID DES VACCINS : table des mesures de température (NOUVELLE table indépendante)
--  À VALIDER PAR L'ÉQUIPE avant de lancer (modification de la base Oracle).
--  - Crée UNE table : aucune clé étrangère, aucune autre table n'est modifiée ni lue.
--  - L'application ne la crée pas toute seule : sans cette table, les mesures restent en mémoire
--    (l'application l'indique clairement dans la fenêtre « Frigo »). Avec la table, elle enregistre
--    une ligne à chaque changement d'état Normal/Danger, puis au plus 1 mesure par minute (15 s en danger).
--  À lancer UNE seule fois dans SQL Developer (F5), connecté avec le même utilisateur que l'application.
-- ============================================================================
DECLARE
  n NUMBER;
BEGIN
  SELECT COUNT(*) INTO n FROM USER_TABLES WHERE TABLE_NAME = 'FRIGO_TEMPERATURE';
  IF n = 0 THEN
    EXECUTE IMMEDIATE '
      CREATE TABLE FRIGO_TEMPERATURE (
        ID_MESURE      NUMBER(10)    NOT NULL,
        DATE_MESURE    TIMESTAMP     DEFAULT SYSTIMESTAMP NOT NULL,
        TEMPERATURE    NUMBER(4,1)   NOT NULL,
        ETAT           VARCHAR2(10)  NOT NULL,
        PORTE          NUMBER(1)     DEFAULT 0,
        SOURCE_MESURE  VARCHAR2(30),
        CONSTRAINT FRIGO_TEMPERATURE_PK PRIMARY KEY (ID_MESURE),
        CONSTRAINT FRIGO_TEMPERATURE_ETAT_CK CHECK (ETAT IN (''Normal'', ''Danger''))
      )';
    DBMS_OUTPUT.PUT_LINE('Table FRIGO_TEMPERATURE créée.');
  ELSE
    DBMS_OUTPUT.PUT_LINE('Table FRIGO_TEMPERATURE déjà présente : rien à faire.');
  END IF;
END;
/
-- Vérification :
-- DESC FRIGO_TEMPERATURE;
-- SELECT * FROM FRIGO_TEMPERATURE ORDER BY ID_MESURE DESC;
--
-- Pour annuler (supprime seulement cette table, aucune autre) :
-- DROP TABLE FRIGO_TEMPERATURE;
