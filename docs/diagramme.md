# Diagramme de classes : Carte campus et restauration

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

class Carte {
  -id : string
  -matricule : string
  -solde : Montant
  -bloquee : bool
  -repasAujourdhui : int
  +Carte(id : string, matricule : string)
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

class ServiceCartes {
  -cartes : map~string, Carte~
  -historique : vector~Operation~
  +associer(matricule : string) Carte
  +trouver(id : string) optional~Carte~
  +recharger(id : string, m : Montant, moyen : MoyenPaiement)
  +payer(id : string, u : TypeUsager)
  +historiqueDe(id : string) vector~Operation~
}

class PersistanceCsv {
  +charger(fichier : string) ServiceCartes
  +sauvegarder(s : ServiceCartes, fichier : string)
  +exporterHistorique(id : string, fichier : string)
}

class Rapports {
  +encaissementsParMoyen(s : ServiceCartes) string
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

Carte *-- Montant
Carte ..> CarteBloquee : lance
Carte ..> SoldeInsuffisant : lance
Carte ..> PlafondDepasse : lance
ServiceCartes o-- Carte
ServiceCartes o-- Operation
ServiceCartes --> Tarif
ServiceCartes --> Plafonds
ServiceCartes ..> MoyenPaiement
ServiceCartes ..> ErreurRestauration : lance
Tarif ..> TypeUsager
PersistanceCsv ..> ServiceCartes
Rapports ..> ServiceCartes
```
