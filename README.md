# UIN-Campus

Système de gestion académique de l'UIN.

## Versions des outils
- GCC / G++ : 14
- Clang / Clangd : (votre version)
- CMake : (votre version, ex: 3.25+)
- Ninja : (votre version)
- Git : (votre version)

## Commandes de construction
```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/uin-campus

## Construction, vérification et utilisation (module restauration)

    cmake -B build
    cmake --build build
    ./build/modules/restauration/verification_domaine modules/restauration/donnees
    ./build/modules/restauration/uin-restauration

Le programme `verification_domaine` affiche `[OK]` ou `[ECHEC]` pour chaque cas. Les données d'exemple sont dans `modules/restauration/donnees/`. Le dossier de conception est dans `modules/restauration/docs/`, le rapport dans `docs/rapport.md`.
