-- =====================================================================
--  ANIWORLD - Salle de stock : temperature mesuree par le capteur (table LOCAL)
--  Intervalle UNIQUE pour toutes les salles de stock : 2 a 8 degres (dans le code, pas en base)
--  SQL Developer : coller puis F5 (Executer le script)
-- =====================================================================

-- 1) TEMPERATURE optionnelle : NULL pour les locaux qui ne sont pas des stocks
--    et pour une salle de stock pas encore mesuree par le capteur
ALTER TABLE LOCAL MODIFY (TEMPERATURE DEFAULT NULL NULL);
UPDATE LOCAL SET TEMPERATURE = NULL WHERE TYPE <> 'Stock';

-- 2) SEULEMENT si tu avais ajoute TEMP_MIN / TEMP_MAX avant (sinon ignore les erreurs) :
ALTER TABLE LOCAL DROP CONSTRAINT CK_LOCAL_INTERVALLE;
ALTER TABLE LOCAL DROP (TEMP_MIN, TEMP_MAX);

COMMIT;

SELECT ID_LOCAL, NOM_LOCAL, TYPE, TEMPERATURE FROM LOCAL ORDER BY ID_LOCAL;
