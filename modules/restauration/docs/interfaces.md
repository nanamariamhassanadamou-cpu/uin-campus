# Interfaces des classes (contrat commun)

Toute modification d'une signature est annoncée au responsable de conception
avant d'être codée. Espace de noms : `uin::restauration`.

| Classe | Fonction | Prend / retourne | Exceptions |
| --- | --- | --- | --- |
| `Montant` | `explicit Montant(long long francs)` | francs entiers | aucune |
| `Montant` | `francs() const` | `long long` | aucune |
| `Montant` | `+`, `-`, `<`, `==`, `<<` | opérateurs | aucune |
| `Carte` | `Carte(std::string id, std::string matricule)` | construit une carte à solde 0 | `ErreurRestauration` si id ou matricule vide |
| `Carte` | `solde() const`, `estBloquee() const`, `repasAujourdhui() const` | `Montant`, `bool`, `int` | aucune |
| `Carte` | `bloquer()`, `debloquer()` | rien | aucune |
| `Carte` | `crediter(Montant m, Montant soldeMax)` | rien | `PlafondDepasse` |
| `Carte` | `debiter(Montant m)` | rien | `CarteBloquee`, `SoldeInsuffisant` |
| `MoyenPaiement` | `libelle() const` (virtuelle pure) | `std::string` | aucune |
| `Especes` | `Especes()` | construit | aucune |
| `MobileMoney` | `MobileMoney(Operateur op, std::string numero)` | construit | `ErreurRestauration` si numéro vide |
| `Virement` | `Virement(std::string reference)` | construit | `ErreurRestauration` si référence vide |
| `Operation` | `Operation(carteId, type, Montant, date, moyen)` | construit, ne change plus | `ErreurRestauration` si montant <= 0 |
| `Tarif` | `Tarif(Montant etu, Montant pers, Montant vis)` | construit | aucune |
| `Tarif` | `prix(TypeUsager u) const` | `Montant` | aucune |
| `Plafonds` | `Plafonds(Montant soldeMax, int repasParJour)` | construit | `ErreurRestauration` si valeur <= 0 |
| `ServiceCartes` | `ServiceCartes(Tarif, Plafonds)` | construit | aucune |
| `ServiceCartes` | `associer(std::string matricule)` | crée et retourne la carte | `ErreurRestauration` |
| `ServiceCartes` | `trouver(std::string id) const` | `std::optional<Carte>` | aucune |
| `ServiceCartes` | `recharger(id, Montant, const MoyenPaiement&, date)` | rien, ajoute une `Operation` | `PlafondDepasse` |
| `ServiceCartes` | `payer(id, TypeUsager, date)` | rien, ajoute une `Operation` | `CarteBloquee`, `SoldeInsuffisant`, `PlafondDepasse` |
| `ServiceCartes` | `bloquer(id)`, `debloquer(id)` | rien | `ErreurRestauration` si carte inconnue |
| `ServiceCartes` | `historiqueDe(id) const` | `std::vector<Operation>` | aucune |
| `PersistanceCsv` | `charger(fichier)`, `sauvegarder(service, fichier)` | `ServiceCartes`, rien | `ErreurRestauration` (fichier et cause) |
| `PersistanceCsv` | `exporterHistorique(id, fichier)` | rien | `ErreurRestauration` |
| `Rapports` | `encaissementsParMoyen(const ServiceCartes&)` | `std::string` | aucune |

Règle de garantie : toute vérification se fait avant toute modification.
Une opération refusée laisse donc le solde inchangé.
