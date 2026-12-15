# Cadrage de conception — Sujet 3 : Carte campus et restauration

## 1. Objectif et périmètre
- **Sujet** : Sujet 3 — Carte campus et restauration (`uin::restauration`, bibliothèque `uincampus_restauration`, exécutable `uin-restauration`).
- **Socle fonctionnel obligatoire (RES-01 à RES-05)** :
  1. Associer une carte à un étudiant ou personnel du socle ; bloquer / débloquer une carte.
  2. Recharger une carte (espèces, mobile money avec opérateur et numéro, virement avec référence).
  3. Payer un repas selon le tarif de l'usager (étudiant, personnel, visiteur) ; refuser si solde insuffisant ou carte bloquée.
  4. Historique des opérations d'une carte ; **montants en francs CFA entiers** (jamais en `double`).
  5. Plafonds : solde maximal et nombre de repas par jour.
- **Exigences communes (EF-C01 à EF-C10)** : chargement socle, persistance JSON dédiée, sauvegarde sûre, refus propre des données invalides, menu interactif (gestion `Ctrl+D` -> code `2`), exports/imports CSV, journalisation (`uin::Journal`), rapports, options CLI (`--aide`, `--version`, etc.).
- **Fonctionnalités avancées visées (approfondissement)** : simulation de plusieurs caisses en parallèle avec conservation de la somme totale, rapprochement par moyen de paiement, annulation de paiement.

## 2. Règles d'architecture et C++ moderne
- **Règle d'or** : ne pas modifier les fichiers du socle ; passer par l'interface publique du socle et référencer les entités du socle proprement (par identifiant/matricule ou types du socle). Toute demande d'évolution du socle doit être listée (Annexe D).
- **Couches** :
  - Domaine (`include/uincampus/restauration` + `src`) : indépendant de la console, des fichiers et de JSON.
  - Services / persistance / exports / rapports : s'appuient sur le domaine et les abstractions du socle.
  - Application (`app/main.cpp`) : assemblage, menu, options CLI.
- **Contraintes de code** : invariants vérifiés dès la construction et préservés à chaque opération ; `explicit`, `[[nodiscard]]`, `noexcept` quand pertinent ; aucun `new`/`delete` ; aucun `using namespace` dans les en-têtes ; aucun cast à la C ; commentaire `///` (rôle + invariant) sur chaque classe.

## 3. Livrable attendu pour le Jalon 1 (`docs/conception.md`)
1. Périmètre retenu (socle + avancées).
2. Acteurs et cas d'utilisation principaux.
3. Diagramme de classes (Mermaid ou UML) et liens avec le socle.
4. Responsabilités, invariants et nature (objet valeur, entité, service) de chaque classe.
5. Choix des relations, de la propriété et des types/patrons.
6. Exemple de fichier JSON de persistance.
7. Plan des tests (cas nominaux, limites, erreurs, concurrence).
