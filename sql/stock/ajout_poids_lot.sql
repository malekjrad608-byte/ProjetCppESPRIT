-- ANIWORLD - Module Stock : poids du lot (facultatif)
-- Sans cette colonne, le module fonctionne ; seul le champ "Poids du lot (kg)" ne peut pas etre enregistre.
-- A executer une seule fois.
ALTER TABLE STOCK ADD POIDS_LOT NUMBER(7,2);
