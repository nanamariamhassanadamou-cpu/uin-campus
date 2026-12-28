# Journal de bord — Projet intégrateur (Sujet 3 : Carte campus et restauration)

## Répartition des rôles
- **Rôle 1 (Responsable de conception)** : abdoulaye fodi hadiza
- **Rôle 2 (Responsable qualité)** : souleymane gado malikatou
- **Rôle 3 (Responsable de livraison)** : hassan adamou nana mariam

## Semaine courante
- Création de l'arborescence initiale `modules/restauration/` et rédaction du cadrage de conception pour le Sujet 3.
- Prochaine étape : rédaction de `modules/restauration/docs/conception.md` pour le Jalon 1 et mise en place du dépôt Git commun.
- 17 décembre 2026 : fusion de la PR #2 de Hadiza (conception, sections 1 à 9), fin du Jalon 1 et lancement de la phase code (Jalon 2).
- ### 18 décembre 2026
- Fusion des PR #4 à #11 sur `main` (domaine, plan de tests et programme de vérification de Malika).
- Vérification de la compilation (`cmake --build --preset debug` réussi).
- Synchronisation de `feat/cli-persistance` avec `main`.
- Ajout de la saisie sécurisée dans `main.cpp` et du header `persistance_csv.hpp`.


## Semaine 4 (22 au 28 décembre)
- Fait : domaine terminé (Montant, CarteCampus, moyens de paiement, Operation, Tarif, Plafonds, ServiceRestauration), rapports, programme de vérification du domaine, persistance CSV et menu, plan de tests, rapport et documentation.
- Difficultés : date de remise avancée au 28 décembre ; deux persistances écrites en parallèle (nous avons gardé celle de Mariam) ; charger() ne remplissait pas le service (corrigé par une ligne).
- Décisions : niveau de base seulement, CSV ; JSON et fonctionnalités avancées laissés de côté.

## 2026-12-27 — Branche `feat/cli-persistence` (Module Restauration)

- **Contexte** : Finalisation de la persistance CSV et de l'initialisation CLI sur `uin-campus` (`modules/restauration`).
- **Modifications** :
  - `modules/restauration/app/main.cpp` : alignement de l'initialisation et de la recharge.
  - `modules/restauration/src/persistance_csv.cpp` : correction de la construction de `ServiceRestauration` (`Tarif` et `Plafonds`) dans `charger()`, ajout du `return service;` pour lever l'avertissement `-Wreturn-type` et l'erreur runtime UBSan.
- **Validation** : Compilation `debug` OK, rechargement de `modules/restauration/donnees/restauration.csv` vérifié (carte `C001`, solde `25000`, opération `recharge` conservés entre deux exécutions).
- **Git & PR** : Commit `8d20501` poussé sur `origin/feat/cli-persistence`. Ordre de fusion retenu : PR #16 -> PR #18 -> PR #17 -> PR `feat/cli-persistence` (après resynchronisation avec `main`).


## 28 décembre 2026 — Clôture module restauration (uin-campus)
- Récupération locale de la branche de Malika (`tests/aller-retour-csv`, PR #26), alignement de `verification.cpp` sur `PersistanceCsv::charger(service, chemin)` (`3c54183`), fusion dans `main` (`8d178f7`) et suppression de la branche locale.
- Stabilisation des fixtures de test dans `verification_domaine.cpp` : ajout de `operations.csv`, passage de `copie_dir` à `sauvegarder`/`charger`, `C002` bloqué pour l'aller-retour (`92f95df`).
- Validation : build `debug` OK, menu interactif `uin-restauration` vérifié (paiement, historique, export CSV), `verification_domaine` à 44 cas / 0 échec.
- État dépôt : `main` synchronisé avec `origin/main` sur `92f95df`, copie de travail propre avant cet ajout.
