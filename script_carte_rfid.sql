-- =====================================================================
--  ANIWORLD - Carte RFID affectee a un employe : colonne EMPLOYER.UID_BADGE
--
--  Votre table contient DEJA la colonne UID_BADGE : n'executez pas le 1).
--  Le 2) est conseille : il empeche d'affecter la meme carte a deux employes.
-- =====================================================================

-- 1) Seulement si la colonne n'existe pas :
-- ALTER TABLE EMPLOYER ADD (UID_BADGE VARCHAR2(20));

-- 2) Une carte = un seul employe (plusieurs NULL restent autorises)
ALTER TABLE EMPLOYER ADD CONSTRAINT UQ_EMPLOYER_UID_BADGE UNIQUE (UID_BADGE);

-- Verifier :
--   SELECT ID_EMP, PRENOM, NOM, UID_BADGE FROM EMPLOYER ORDER BY ID_EMP;
