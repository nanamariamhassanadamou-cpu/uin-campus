# Interfaces des classes (contrat commun)

Toute modification d'une signature est annoncée au responsable de conception
avant d'être codée. Espace de noms : `uin::restauration`.

| Classe | Fonction | Prend / retourne | Exceptions |
| --- | --- | --- | --- |
| `Montant` | `explicit Montant(long long francs)` | francs entiers | aucune |
| `Montant` | `francs() const` | `long long` | aucune |
| `Montant` | `+`, `-`, `<`, `==`, `<<` | opérateurs | aucune |
| `CarteCampus` | `CarteCampus(std::string id, std::string matricule)` | construit une carte à solde 0 | `ErreurRestauration` si id ou matricule vide |
| `CarteCampus` | `solde() const`, `estBloquee() const`, `repasAujourdhui() const` | `Montant`, `bool`, `int` | aucune |
| `CarteCampus` | `bloquer()`, `debloquer()` | rien | aucune |
| `CarteCampus` | `crediter(Montant m, Montant soldeMax)` | rien | `PlafondDepasse` |
| `CarteCampus` | `debiter(Montant m)` | rien | `CarteBloquee`, `SoldeInsuffisant` |
| `MoyenPaiement` | `libelle() const` (virtuelle pure) | `std::string` | aucune |
| `Especes` | `Especes()` | construit | aucune |
| `MobileMoney` | `MobileMoney(Operateur op, std::string numero)` | construit | `ErreurRestauration` si numéro vide |
| `Virement` | `Virement(std::string reference)` | construit | `ErreurRestauration` si référence vide |
| `Operation` | `Operation(carteId, type, Montant, date, moyen)` | construit, ne change plus | `ErreurRestauration` si montant <= 0 |
| `Tarif` | `Tarif(Montant etu, Montant pers, Montant vis)` | construit | aucune |
| `Tarif` | `prix(TypeUsager u) const` | `Montant` | aucune |
| `Plafonds` | `Plafonds(Montant soldeMax, int repasParJour)` | construit | `ErreurRestauration` si valeur <= 0 |
| `ServiceRestauration` | `ServiceRestauration(Tarif, Plafonds)` | construit | aucune |
| `ServiceRestauration` | `associer(std::string matricule)` | crée et retourne la carte | `ErreurRestauration` |
| `ServiceRestauration` | `trouver(std::string id) const` | `std::optional<CarteCampus>` | aucune |
| `ServiceRestauration` | `recharger(id, Montant, const MoyenPaiement&, date)` | rien, ajoute une `Operation` | `PlafondDepasse` |
| `ServiceRestauration` | `payer(id, TypeUsager, date)` | rien, ajoute une `Operation` | `CarteBloquee`, `SoldeInsuffisant`, `PlafondDepasse` |
| `ServiceRestauration` | `bloquer(id)`, `debloquer(id)` | rien | `ErreurRestauration` si carte inconnue |
| `ServiceRestauration` | `historiqueDe(id) const` | `std::vector<Operation>` | aucune |
| `ServiceRestauration` | `cartes() const`, `historique() const` | `std::vector<CarteCampus>`, `const std::vector<Operation>&` | aucune |
| `ServiceRestauration` | `restaurer(cartes, operations)` | rien, remplace le contenu | `PlafondDepasse`, `ErreurRestauration` si doublon ou carte inconnue |
| `CarteCampus` | `static restaurer(id, matricule, solde, bloquee, repas)` | `CarteCampus` | `ErreurRestauration` si donnees invalides |
| `PersistanceCsv` | `charger(fichier)`, `sauvegarder(service, fichier)` | `ServiceRestauration`, rien | `ErreurRestauration` (fichier et cause) |
| `PersistanceCsv` | `exporterHistorique(id, fichier)` | rien | `ErreurRestauration` |
| `PersistanceJson` | `charger(fichier)`, `sauvegarder(service, fichier)` | `ServiceRestauration`, rien | `ErreurRestauration` (fichier et cause) |
| `Rapports` | `encaissementsParMoyen(const ServiceRestauration&)` | `std::string` | aucune |

Règle de garantie : toute vérification se fait avant toute modification.
Une opération refusée laisse donc le solde inchangé.


Persistance : le CSV (`PersistanceCsv`) est le format du niveau de base ;
le JSON (`PersistanceJson`) est une option avec la même interface. Le domaine ne dépend d'aucun des deux.