-- ANIWORLD - intervalle de temperature propre a chaque salle (table LOCAL)
-- A valider par l'equipe, puis a executer UNE seule fois (SQL Developer : F5).
-- Sans ce script l'application fonctionne : l'intervalle depend alors du type de salle.
-- Aucune donnee existante n'est modifiee ni supprimee.
ALTER TABLE LOCAL ADD (TEMP_MIN NUMBER(4,1), TEMP_MAX NUMBER(4,1));

-- NULL = intervalle par defaut du type. Se modifie ensuite dans Locaux > Modifier.
-- Pour annuler : ALTER TABLE LOCAL DROP (TEMP_MIN, TEMP_MAX);
