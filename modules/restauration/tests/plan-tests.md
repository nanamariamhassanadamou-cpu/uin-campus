# Plan de tests — Sujet 3 : Carte campus et restauration

**Responsable qualité :** Souleymane Gado Malikatou  
**Branche de travail :** `tests/plan-tests  
**Cibles concernées :** `uincampus_restauration`, `uin-restauration` (`uin::restauration`)

---

## 1. Cas nominaux (socle fonctionnel RES-01 à RES-05)
- **Association et état de carte (`RES-01`) :** associer une carte à un étudiant ou personnel du socle ; vérifier qu'elle n'est pas bloquée initialement, puis vérifier le blocage et le déblocage.
- **Rechargement (`RES-02`) :** recharger en espèces, en mobile money (avec opérateur et numéro) et par virement (avec référence) ; vérifier l'augmentation exacte du solde en `Montant` (francs CFA entiers, jamais en `double`).
- **Paiement d'un repas (`RES-03`) :** payer un repas selon le `TypeUsager` (`Etudiant`, `Personnel`, `Visiteur`) ; vérifier la décrémentation du solde et l'incrémentation du compteur de repas du jour.
- **Historique (`RES-04`) :** vérifier l'enregistrement des opérations (`Operation`) et la consultation via `historiqueDe(id)`.
- **Plafonds (`RES-05`) :** vérifier le respect du solde maximal (`soldeMax`) et du nombre maximal de repas par jour (`repasParJourMax`).

---

## 2. Cas aux limites (tests incontournables)
- **Solde exactement égal au prix :** payer un repas lorsque le solde est égal au tarif de l'usager ; vérifier que le paiement passe et que le solde tombe à `0`.
- **Plafonds aux limites :** recharger jusqu'à atteindre exactement `soldeMax` ; payer jusqu'à atteindre exactement `repasParJourMax`.

---

## 3. Cas d'erreur et garanties
- **Solde insuffisant :** tenter de payer un repas au-dessus du solde ; vérifier le refus (`SoldeInsuffisant`) et que le solde ne change pas (garantie forte).
- **Carte bloquée :** tenter de payer ou d'utiliser une carte bloquée ; vérifier le refus (`CarteBloquee`) sans altération de l'état/solde.
- **Plafond dépassé :** tenter un rechargement dépassant `soldeMax` ou un repas dépassant `repasParJourMax` ; vérifier le refus (`PlafondDepasse`).
- **Saisies et fichiers invalides :** montant négatif, matricule inconnu, doublon : refus avec message clair.

## 4. Programme de vérification (niveau de base)
- Au moins 5 cas, dont 2 cas d'erreur, avec le résultat de chacun affiché.
- Aller-retour CSV : sauvegarder, recharger, comparer.
- Export CSV lisible dans un tableur.
- Compilation sans avertissement avec `-Wall -Wextra`.

## 5. Bonus (facultatif)
- Tests GoogleTest, couverture, concurrence (N caisses, M paiements).
