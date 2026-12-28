# Rapport final : Carte campus et restauration

**Programmation orientée objet en C++ moderne, projet intégrateur, sujet 3**
Université Islamique du Niger, année universitaire 2026-2027
Enseignant : M. M. S. Boureima. Remise : 28 décembre 2026.

**Équipe :** Abdoulaye Fodi Hadiza (conception), Souleymane Gado Malika (qualité), Hassan Adamou Nana Mariam (livraison).

## 1. Introduction

Le restaurant universitaire fonctionne avec une carte campus rechargeable. Notre module `restauration` gère les cartes, les rechargements (espèces, mobile money, virement), les paiements de repas selon le tarif de l'usager, l'historique des opérations et les plafonds. Il s'ajoute au projet UIN-Campus fourni, sans le modifier.

**Périmètre réalisé (niveau de base) :**

- RES-01 : association d'une carte à un matricule, blocage et déblocage.
- RES-02 : recharge par espèces, mobile money (opérateur et numéro) ou virement (référence).
- RES-03 : paiement d'un repas au tarif de l'usager, refusé si le solde est insuffisant ou la carte bloquée.
- RES-04 : historique des opérations, montants en francs CFA entiers (jamais en `double`).
- RES-05 : plafonds de solde et de repas par jour.
- Exigences communes : chargement et sauvegarde en CSV (EF-C01, EF-C02), refus des données invalides par une erreur (EF-C03), export CSV de l'historique d'une carte (EF-C06), rapports (classe `Rapports`, EF-C09) et menu en mode texte avec codes de retour 0, 1 et 2 (EF-C05, EF-C10). Confirmé (28 déc. 2026) : le menu CLI (`uin-restauration`) est branché sur le domaine et sauvegarde dans `modules/restauration/donnees/restauration.csv` (choix 1 à 6 et 0 vérifiés).
- Exigences communes : chargement et sauvegarde en CSV avec messages d'erreur précis (EF-C01 à C03), export CSV pour tableur (EF-C06), rapports à l'écran (EF-C09), menu en mode texte avec codes de retour 0, 1 et 2 (EF-C05, C10). Confirmé (28 déc. 2026) : le menu CLI (`uin-restauration`) est branché sur le domaine et sauvegarde dans `modules/restauration/donnees/restauration.csv`.

**Hors périmètre :** caisses en parallèle, annulation par un superviseur, tickets et réservations, format JSON. Ce sont des fonctionnalités d'approfondissement, que nous avons laissées de côté pour terminer proprement le niveau de base.

## 2. Analyse

**Acteurs :** le gestionnaire de cartes (crée, associe, bloque), le caissier (encaisse et recharge) et l'usager (étudiant, personnel ou visiteur).

**Cas d'utilisation :** créer et associer une carte, bloquer ou débloquer, recharger, payer un repas, consulter le solde et l'historique, définir tarifs et plafonds, charger et sauvegarder les données, exporter l'historique, afficher les rapports, utiliser le menu.

**Règles métier :**

- Le solde n'est jamais négatif et ne dépasse jamais le solde maximal.
- Une carte bloquée ne peut pas payer.
- Un paiement refusé ne modifie pas le solde.
- Le nombre de repas par jour est limité, et le compteur est remis à zéro chaque jour.
- Un matricule ne peut avoir qu'une seule carte.

- Toute donnée invalide lue dans un fichier (nombre incorrect, solde négatif, doublon, carte inconnue) est refusée par une erreur.

- Toute donnée invalide lue dans un fichier est refusée, avec le fichier, la ligne et la cause.


## 3. Conception

**Architecture en quatre couches**, les dépendances allant toujours vers le bas :

    application (menu, app/main.cpp)
        -> services (PersistanceCsv, Rapports)
            -> domaine (CarteCampus, Montant, ServiceRestauration...)
                -> socle UIN-Campus (ErreurUIN)

Le domaine ne fait ni affichage ni lecture de fichiers : il se teste sans menu ni disque. Le diagramme de classes complet est dans `modules/restauration/docs/diagramme.md`, et les contrats de chaque classe dans `interfaces.md`.

**Classes principales :**

- `Montant` : type fort, entier de francs, avec `+`, `-`, comparaisons et `<<`.
- `CarteCampus` : entité ; invariant : `0 <= solde <= solde maximal`, carte bloquée non débitable.
- `MoyenPaiement` (abstraite), `Especes`, `MobileMoney`, `Virement` : hiérarchie polymorphe.
- `Operation` : trace immuable d'une recharge ou d'un paiement, date validée.
- `Tarif`, `Plafonds` : valeurs de configuration, strictement positives.
- `ServiceRestauration` : associer, recharger, payer, historique, restauration.
- `PersistanceCsv`, `Rapports` : services de lecture, d'écriture et d'affichage.

**Relations et propriété.** La carte désigne son usager par son **matricule** (identifiant), car l'usager appartient au socle et notre module ne le possède pas. `ServiceRestauration` possède les cartes dans une `std::map` et l'historique dans un `std::vector`, tous deux par valeur. Les moyens de paiement polymorphes se manipulent avec `std::unique_ptr` : un seul propriétaire, aucun `new` ni `delete` dans le code.

**Hiérarchie plutôt que `std::variant`.** Chaque moyen de paiement porte des données différentes (opérateur et numéro, référence de virement). Le niveau de base demande une classe de base abstraite avec destructeur virtuel : c'est ce que nous avons fait, et les classes dérivées sont `final`. Ajouter un moyen de paiement ne demande que d'ajouter une classe.

**Gestion des erreurs.** Les exceptions métier (`SoldeInsuffisant`, `CarteBloquee`, `PlafondDepasse`) dérivent de `ErreurRestauration`, qui dérive de `uin::ErreurUIN` (socle). `std::optional` exprime l'absence d'une carte. **Garantie forte** : chaque opération travaille sur une copie de la carte et ne la remplace qu'à la fin, donc un échec laisse le service inchangé. Le chargement d'un fichier a la même garantie.


**Persistance.** Un seul fichier CSV à séparateur point-virgule contient deux sections, `[CARTES]` et `[OPERATIONS]`, chacune avec sa ligne d'en-tête ; les montants sont des francs entiers :

    [CARTES]
    id;matricule;solde;bloquee;repas
    C001;M12345;4500;0;1

    [OPERATIONS]
    carte_id;type;montant;date;moyen
    C001;recharge;5000;2026-12-20;MobileMoney:Nita

`PersistanceCsv::charger` lit le fichier, vérifie chaque carte (solde positif) et chaque opération (montant et date valides), puis remplit le service avec `restaurer`, qui refuse les doublons d'identifiant, les soldes au-dessus du plafond et les opérations sur une carte inconnue, en laissant le service inchangé. Le tarif (500, 1000 et 1500 FCFA) et les plafonds (100 000 FCFA, 3 repas par jour) ne sont pas dans le fichier : ils sont fixés dans `charger`. `sauvegarder` réécrit le fichier, et `exporterHistorique` écrit l'historique d'une carte dans un fichier CSV lisible dans un tableur.

**Persistance.** Deux fichiers CSV à séparateur point-virgule, montants en francs entiers :

    cartes.csv      : id;matricule;solde;bloquee;repas_aujourdhui
    operations.csv  : carte_id;type;montant;date;moyen

À l'écriture, chaque fichier est d'abord écrit à côté puis renommé : un échec ne détruit jamais le fichier précédent. L'export de l'historique commence par un BOM pour s'ouvrir correctement dans un tableur.


## 4. Réalisation

**Organisation du code.** Le module est dans `modules/restauration/` : en-têtes dans `include/uincampus/restauration/`, implémentation dans `src/`, menu dans `app/main.cpp`, tests dans `tests/`, exemples de données dans `donnees/` (avec un dossier `invalides/` pour tester les refus), documentation dans `docs/`.

**Points techniques remarquables :**

- Le domaine est presque entièrement en en-têtes, ce qui le rend simple à intégrer et à tester.
- `restaurer` recharge un service depuis des données lues, avec contrôle du plafond, des doublons et des cartes inconnues, et recalcule le prochain identifiant.
- L'identifiant d'une carte est une lettre suivie de chiffres ; seuls les identifiants entièrement numériques comptent pour le calcul du suivant (correction apportée après une relecture).
- La date d'une opération est validée au format AAAA-MM-JJ.

**Difficultés et solutions :**

- *Travail à trois sur un même dépôt.* Nous avons adopté une branche par tâche, des demandes de fusion relues par un autre membre, et une branche principale toujours compilable.
- *Divergence de noms* entre le contrat (`Carte`, `ServiceCartes`) et le code de l'équipe : nous avons aligné sur `CarteCampus` et `ServiceRestauration`, et mis à jour la documentation.
- *Choix CSV ou JSON.* Le niveau de base demande du CSV ; le JSON reste possible plus tard sans toucher au domaine, grâce à la séparation des couches.
- *Calendrier.* La date de remise a été avancée au 28 décembre : nous avons réduit le périmètre au niveau de base.
- *Connexion lente* et prise en main de Git et de GitHub : nous avons travaillé en ligne de commande et documenté les étapes dans `JOURNAL.md`.

## 5. Qualité

- Compilation sans aucun avertissement avec `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`.
- Aucun `new` ni `delete`, aucun `using namespace` dans un en-tête, aucune variable globale, aucun cast à la C.
- Un commentaire au-dessus de chaque classe donne son rôle et son invariant.

- Programme de vérification : `tests/verification.cpp`, qui exécute les cas du plan de tests (`tests/plan-tests.md`) et affiche `[OK]` ou `[ECHEC]` pour chacun. Programme du domaine : `tests/verification_domaine.cpp`, dernier résultat : 44 cas, 1 echec(s).
- Programme de vérification : `tests/verification.cpp`, qui exécute les cas du plan de tests (`tests/plan-tests.md`) et affiche `[OK]` ou `[ECHEC]` pour chacun. Test manuel CLI exécuté le 28 déc. 2026 sur `./build/debug/modules/restauration/uin-restauration` : association de cartes (`C001`, `C002`), sortie propre (`0`) et persistance CSV confirmée (`modules/restauration/donnees/restauration.csv`).

- Cas couverts : paiement avec un solde exactement égal au prix, paiement refusé sans modification du solde, carte bloquée, recharge au-dessus du plafond, plafond de repas par jour, carte inconnue, aller-retour par fichier, fichiers corrompus.

## 6. Bilan

**Écarts avec le dossier de conception :** les noms `CarteCampus` et `ServiceRestauration` ; les exceptions dérivent de `uin::ErreurUIN` ; l'ajout des fonctions `restaurer`, `cartes()` et `historique()` pour la persistance.


**Limites :** la validation du matricule avec la classe `uin::Matricule` du socle n'est pas branchée, car ce format concerne les étudiants ; les erreurs de lecture d'un fichier n'indiquent pas la ligne en cause, et une ligne qui n'a pas cinq colonnes est ignorée ; le tarif et les plafonds sont fixés dans le code ; le JSON et les fonctionnalités avancées ne sont pas réalisés.

**Limites :** la validation du matricule avec la classe `uin::Matricule` du socle n'est pas branchée, car ce format concerne les étudiants ; le JSON et les fonctionnalités avancées ne sont pas réalisés.


**Perspectives :** caisses en parallèle avec ThreadSanitizer, annulation d'un paiement par un superviseur, tickets et réservations de repas, configuration des tarifs en JSON.

## 7. Annexes

**Demandes de modification du socle :** aucune. Les fichiers du socle (`src/`, `include/`, `app/`) n'ont pas été modifiés. Seule la ligne `add_subdirectory(modules/restauration)` a été ajoutée dans le `CMakeLists.txt` racine, comme prévu par l'arborescence du cahier des charges (section 6.1).

**Déclaration d'usage d'outils d'assistance (section 12 du cahier des charges).**

- Outil : Claude (Anthropic).
- Usage : explication du cahier des charges, aide à la conception (diagramme de classes, invariants, contrats d'interfaces), rédaction de premières versions du code du domaine, de la persistance, des rapports et des tests, et relecture.
- Parties concernées : conception, domaine, persistance CSV, rapports, tests, documentation.
- Chaque membre de l'équipe a relu, compilé, testé et compris le code livré, et peut l'expliquer à la soutenance.

- `- **Hassan Adamou Nana Mariam (livraison, branches, journal, CLI/persistance)** : VS Code, Git/GitHub, CMake/Ninja/GCC (Ubuntu 26.04), assistants IA (Gemini / Claude).
- **Souleymane Gado Malika (qualité, tests, compilation sans avertissement)** : éditeur local, Git/GitHub, vérifications de compilation et tests.`

- `- **Hassan Adamou Nana Mariam (livraison, branches, journal, CLI/persistance)** : VS Code, Git/GitHub, CMake/Ninja/GCC (Ubuntu 26.04), assistants IA (Gemini / Claude).
- **Souleymane Gado Malika (qualité, tests, compilation sans avertissement)** : éditeur local, Git/GitHub, vérifications de compilation et tests.`


**Sources :** cahier des charges du projet intégrateur (M. Boureima), socle UIN-Campus fourni. Aucun code externe n'a été repris.
