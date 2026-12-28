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
