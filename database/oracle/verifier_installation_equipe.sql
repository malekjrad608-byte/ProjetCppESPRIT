-- SQL Developer : F5 dans la connexion utilisateur de l'application.
SELECT USER AS utilisateur, SYS_CONTEXT('USERENV','CON_NAME') AS conteneur FROM dual;
SELECT table_name FROM user_tables ORDER BY table_name;

SELECT table_name, column_name FROM user_tab_columns
WHERE (table_name IN ('EMPLOYER','LOCAL') AND column_name='ID_SERV')
   OR (table_name='MEDICAL' AND column_name='ID_EMP')
ORDER BY table_name;

SELECT c.table_name, col.column_name, p.table_name AS table_parent,
       pc.column_name AS colonne_parent, c.status, c.validated
FROM user_constraints c
JOIN user_cons_columns col ON col.constraint_name=c.constraint_name
JOIN user_constraints p ON p.constraint_name=c.r_constraint_name
JOIN user_cons_columns pc ON pc.constraint_name=p.constraint_name AND pc.position=col.position
WHERE c.constraint_type='R'
ORDER BY c.table_name, col.position;

WITH attendues(nom) AS (
  SELECT 'EMPLOYES' FROM dual UNION ALL SELECT 'LOCAUX' FROM dual
  UNION ALL SELECT 'MEDICAL_RECORDS' FROM dual UNION ALL SELECT 'PLANNING_AFFECTATIONS' FROM dual
  UNION ALL SELECT 'SERVICES' FROM dual UNION ALL SELECT 'STOCK_LOTS' FROM dual
)
SELECT a.nom, NVL(o.object_type,'ABSENT') AS type_objet, o.status
FROM attendues a LEFT JOIN user_objects o ON o.object_name=a.nom
ORDER BY a.nom;
