# Conception — Sujet 3 : Carte campus et restauration

- Rôle 1 (Conception) : Abdoulaye Fodi Hadiza
- Rôle 2 (Qualité) : Souleymane Gado Malika
- Rôle 3 (Livraison) : Hassan Adamou Nana Mariam

## 1. Sujet et périmètre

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

```mermaid
classDiagram
direction LR

class Montant {
  <<valeur>>
  -francs : long long
  +Montant(francs : long long)
  +francs() long long
  +operator+(autre : Montant) Montant
  +operator-(autre : Montant) Montant
  +operator<(autre : Montant) bool
  +operator<<(os : ostream, m : Montant) ostream
}

class TypeUsager {
  <<enum class>>
  Etudiant
  Personnel
  Visiteur
}

class Operateur {
  <<enum class>>
  AirtelMoney
  OrangeMoney
  MoovMoney
  Nita
  Amana
  Wave
}

class CarteCampus {
  -id : string
  -matricule : string
  -solde : Montant
  -bloquee : bool
  -repasAujourdhui : int
  +CarteCampus(id : string, matricule : string)
  +solde() Montant
  +estBloquee() bool
  +bloquer()
  +debloquer()
  +crediter(m : Montant)
  +debiter(m : Montant)
}

class MoyenPaiement {
  <<abstract>>
  +libelle() string
  +~MoyenPaiement()
}
class Especes {
  +libelle() string
}
class MobileMoney {
  -operateur : Operateur
  -numero : string
  +libelle() string
}
class Virement {
  -reference : string
  +libelle() string
}
MoyenPaiement <|-- Especes
MoyenPaiement <|-- MobileMoney
MoyenPaiement <|-- Virement
MobileMoney --> Operateur

class Operation {
  -carteId : string
  -type : string
  -montant : Montant
  -date : string
  -moyen : string
}

class Tarif {
  -prixEtudiant : Montant
  -prixPersonnel : Montant
  -prixVisiteur : Montant
  +prix(u : TypeUsager) Montant
}

class Plafonds {
  -soldeMax : Montant
  -repasParJourMax : int
  +soldeMax() Montant
  +repasParJourMax() int
}

class ServiceRestauration {
  -cartes : map~string, CarteCampus~
  -historique : vector~Operation~
  +associer(matricule : string) CarteCampus
  +trouver(id : string) optional~CarteCampus~
  +recharger(id : string, m : Montant, moyen : MoyenPaiement)
  +payer(id : string, u : TypeUsager)
  +historiqueDe(id : string) vector~Operation~
}

class PersistanceCsv {
  +charger(fichier : string) ServiceRestauration
  +sauvegarder(s : ServiceRestauration, fichier : string)
  +exporterHistorique(id : string, fichier : string)
}

class Rapports {
  +encaissementsParMoyen(s : ServiceRestauration) string
}

class ErreurRestauration {
  <<exception>>
  -message : string
}
class SoldeInsuffisant
class CarteBloquee
class PlafondDepasse
ErreurRestauration <|-- SoldeInsuffisant
ErreurRestauration <|-- CarteBloquee
ErreurRestauration <|-- PlafondDepasse

CarteCampus *-- Montant
CarteCampus ..> CarteBloquee : lance
CarteCampus ..> SoldeInsuffisant : lance
CarteCampus ..> PlafondDepasse : lance
ServiceRestauration o-- CarteCampus
ServiceRestauration o-- Operation
ServiceRestauration --> Tarif
ServiceRestauration --> Plafonds
ServiceRestauration ..> MoyenPaiement
ServiceRestauration ..> ErreurRestauration : lance
Tarif ..> TypeUsager
PersistanceCsv ..> ServiceRestauration
Rapports ..> ServiceRestauration
```

(Source : [diagramme.md](diagramme.md))

## 4. Classes principales (rôle, invariant, type)

| Classe | Rôle | Invariant | Type |
| --- | --- | --- | --- |
| `Montant` | Somme en francs CFA entiers | Nombre entier de francs, jamais un `double` | Objet valeur |
| `TypeUsager` | Étudiant, personnel ou visiteur | Une seule valeur à la fois | Énumération |
| `Operateur` | Opérateur de mobile money | Valeur parmi la liste connue | Énumération |
| `CarteCampus` | Carte rechargeable d'un usager | Solde entre 0 et le solde maximal ; une carte bloquée ne peut pas être débitée | Entité |
| `MoyenPaiement` | Moyen de recharge (classe abstraite) | Destructeur virtuel | Hiérarchie |
| `Especes` | Recharge en espèces | Aucune donnée supplémentaire | Objet valeur |
| `MobileMoney` | Recharge par mobile money | Opérateur valide, numéro non vide | Objet valeur |
| `Virement` | Recharge par virement | Référence non vide | Objet valeur |
| `Operation` | Trace d'une recharge ou d'un paiement | Immuable après création, montant positif | Objet valeur |
| `Tarif` | Prix d'un repas par type d'usager | Un prix défini pour chaque type | Service |
| `Plafonds` | Limites de solde et de repas par jour | Les deux valeurs sont strictement positives | Objet valeur |
| `ServiceRestauration` | Opérations sur les cartes | Identifiant de carte unique ; une opération qui échoue ne change rien | Service |
| `PersistanceCsv` | Lecture et écriture des fichiers CSV | Refuse les données invalides, avec fichier et cause | Service |
| `Rapports` | Statistiques, comme les encaissements par moyen | Lecture seule | Service |
| `ErreurRestauration` | Base des exceptions métier | Dérive de `uin::ErreurUIN` (socle), porte un message | Exception |

## 5. Relations entre objets

- `CarteCampus` désigne son usager par le **matricule** (identifiant), car l'usager appartient au socle et le module ne le possède pas.
- `ServiceRestauration` **possède** les cartes (`std::map<string, Carte>`, par valeur) et l'historique (`std::vector<Operation>`).
- `Operation` désigne sa carte par son **identifiant**, sans pointeur.
- Les moyens de paiement, polymorphes, sont manipulés par `std::unique_ptr<MoyenPaiement>` : un seul propriétaire, pas de `new` ni de `delete`.
- `Tarif` et `Plafonds` sont donnés à `ServiceRestauration` à sa construction (injection), sans variable globale.
- Le domaine ne dépend ni de la console ni des fichiers : seuls `PersistanceCsv` et l'application s'en occupent.

## 6. Choix de conception

- **Hiérarchie plutôt que `std::variant` pour `MoyenPaiement`** : chaque moyen a des données différentes (opérateur et numéro, référence de virement), et le niveau de base demande une classe de base abstraite avec destructeur virtuel.
- **Type fort `Montant`** : un entier de francs, pour ne jamais mélanger un prix et un nombre quelconque, et ne jamais utiliser de `double` pour de l'argent.
- **Énumérations `TypeUsager` et `Operateur`** : une faute de frappe devient impossible.
- **Erreurs** : exceptions métier (`SoldeInsuffisant`, `CarteBloquee`, `PlafondDepasse`) pour les opérations refusées, `std::optional` quand une carte peut ne pas exister.
- **Garantie forte** : toute vérification se fait avant la modification, donc une opération refusée laisse le solde inchangé.
- **Couches** : application, services, domaine, socle. Les dépendances vont vers le bas.
- **Pas de base de données** : les données sont en mémoire pendant l'exécution, sauvegardées en CSV.

## 7. Persistance (CSV)

```text
[CARTES]
id;matricule;solde;bloquee;repas
C001;M12345;4500;0;1
C002;M67890;0;1;0

[OPERATIONS]
carte_id;type;montant;date;moyen
C001;recharge;5000;2026-12-20;MobileMoney:Nita
C001;paiement;500;2026-12-20;Carte
```

Un seul fichier CSV à séparateur point-virgule, avec une section `[CARTES]` et une section `[OPERATIONS]`, chacune avec sa ligne d'en-tête. Les montants sont des francs entiers. Au chargement, une donnée invalide (solde négatif, nombre incorrect, identifiant en double, opération sur une carte inconnue) est refusée par une erreur et le service reste inchangé. Le tarif et les plafonds sont fixés dans le code. Un fichier d'exemple est fourni : `modules/restauration/donnees/donnees_exemple.csv`.

## 8. Stratégie de test

| N° | Cas | Type |
| --- | --- | --- |
| 1 | Paiement avec un solde exactement égal au prix : accepté, solde à 0 | Nominal |
| 2 | Paiement avec un solde insuffisant : refusé, solde inchangé | Erreur |
| 3 | Paiement avec une carte bloquée : refusé | Erreur |
| 4 | Recharge au-dessus du solde maximal : refusée | Erreur |
| 5 | Sauvegarde puis rechargement du CSV : données identiques | Aller-retour |
| 6 | Plafond de repas par jour atteint exactement, puis dépassé | Limite |
| 7 | Carte inconnue : résultat vide (`std::optional`) | Erreur |

Ces cas forment un programme de vérification qui affiche `[OK]` ou `[ECHEC]` pour chacun. À valider avec le responsable qualité.

## 9. Planning et rôles

| Rôle | Responsable | Mission |
| --- | --- | --- |
| Conception | Abdoulaye Fodi Hadiza | Diagramme, architecture, règle d'or |
| Qualité | Souleymane Gado Malika | Tests, compilation sans avertissement |
| Livraison | Hassan Adamou Nana Mariam | Planning, branches, journal, README, rapport |

**Planning (dépôt final le 28/12/2026 à 9h) :**

| Dates | Objectif |
| --- | --- |
| 17 au 20 déc. | Dossier de conception complet (fait) |
| 20 au 26 déc. | Domaine, persistance CSV, rapports (fait) |
| 27 déc. | Menu branché, programme de vérification, README, rapport |
| 28 déc. avant 9h | Essai sur un clone propre, étiquette `v2.0`, dépôt |

