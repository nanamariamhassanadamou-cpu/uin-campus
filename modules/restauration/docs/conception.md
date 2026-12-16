# Conception — Sujet 3 : Carte campus et restauration

- Rôle 1 (Conception) : Abdoulaye Fodi Hadiza
- Rôle 2 (Qualité) : Souleymane Gado Malika
- Rôle 3 (Livraison) : Hassan Adamou Nana Mariam

Le restaurant universitaire fonctionne avec une carte campus rechargeable.
Notre module `restauration` gère les cartes, les rechargements (espèces,
mobile money, virement) et les paiements de repas, aux tarifs de chaque
type d'usager (étudiant, personnel, visiteur).

**Périmètre retenu (niveau de base) :**

- RES-01 : associer une carte à un usager (par matricule), la bloquer ou la débloquer
- RES-02 : recharger une carte (espèces ; mobile money avec opérateur et numéro ; virement avec référence)
- RES-03 : payer un repas selon le tarif, avec refus si le solde est insuffisant ou la carte bloquée
- RES-04 : historique des opérations, montants en francs CFA entiers
- RES-05 : plafonds (solde maximal, nombre de repas par jour)

**Opérateurs de mobile money :** Airtel Money, Orange Money, Moov Money, Nita, Amana, Wave.

**Hors périmètre pour l'instant :** caisses en parallèle, annulation par un
superviseur, tickets et réservations. Ces fonctionnalités avancées seront
ajoutées seulement si le niveau de base est terminé.
## 2. Cas d'utilisation
**Acteurs :**

- **Gestionnaire de cartes** : crée les cartes, les associe à un usager, les bloque ou les débloque.
- **Caissier** : encaisse les repas et recharge les cartes.
- **Usager** (étudiant, personnel ou visiteur) : possède une carte et paie ses repas.

**Cas d'utilisation principaux :**

| Cas | Acteur | Résultat attendu |
|---|---|---|
| Créer et associer une carte | Gestionnaire | La carte existe, liée à un matricule |
| Bloquer ou débloquer une carte | Gestionnaire | Une carte bloquée ne peut plus payer |
| Recharger une carte | Caissier | Le solde augmente, refus si le plafond est dépassé |
| Payer un repas | Caissier | Le solde diminue du tarif de l'usager |
| Consulter l'historique | Gestionnaire, usager | Liste des recharges et paiements |

**Scénario nominal :** l'usager présente sa carte, le caissier lance le paiement,
le système vérifie que la carte n'est pas bloquée et que le solde suffit, puis
débite le tarif et enregistre l'opération.

**Cas d'erreur :** solde insuffisant, carte bloquée, plafond de solde dépassé,
plafond de repas par jour atteint. Dans chaque cas, le solde reste inchangé.
## 3. Diagramme de classes

Voir [diagramme.md](diagramme.md).

## 4. Classes principales (rôle, invariant, type)

## 5. Relations entre objets

## 6. Choix de conception

## 7. Persistance (CSV)

## 8. Stratégie de test

## 9. Planning et rôles
