# Jeux de données d'exemple

- `cartes.csv` et `operations.csv` : un jeu valide (3 cartes, 4 opérations).
  Séparateur point-virgule, montants en francs CFA entiers.
- `invalides/` : fichiers volontairement faux, pour vérifier que le chargement
  refuse les données invalides avec un message clair (fichier et cause) :
  solde négatif, identifiant de carte en double.
