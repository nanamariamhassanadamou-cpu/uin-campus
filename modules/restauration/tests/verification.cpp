#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>

#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/erreurs.hpp>

namespace {

int nbEchecs = 0;

// Exécute un cas de test et affiche son résultat.
void verifier(const std::string& nom, const std::function<bool()>& cas) {
    bool ok = false;
    try {
        ok = cas();
    } catch (const std::exception& e) {
        std::cout << "  (exception inattendue : " << e.what() << ")\n";
    }
    std::cout << (ok ? "[OK]     " : "[ECHEC]  ") << nom << '\n';
    if (!ok) { ++nbEchecs; }
}

}  // namespace

int main() {
    using uin::restauration::Montant;
    using uin::restauration::CarteBloquee;
    using uin::restauration::ErreurRestauration;
    using uin::restauration::PlafondDepasse;
    using uin::restauration::SoldeInsuffisant;

    verifier("Montant : addition 500 + 300 = 800", [] {
        return Montant{500} + Montant{300} == Montant{800};
    });

    verifier("Montant : soustraction 500 - 500 = 0 (solde égal au prix)", [] {
        return Montant{500} - Montant{500} == Montant{0};
    });

    verifier("Montant : comparaison 300 < 500", [] {
        return Montant{300} < Montant{500};
    });
    verifier("Montant : limite 500 < 500 est faux", [] {
        return !(Montant{500} < Montant{500});
    });

    verifier("ERREUR : SoldeInsuffisant attrapable comme ErreurRestauration", [] {
        try {
            throw SoldeInsuffisant{};
        } catch (const ErreurRestauration& e) {
            return std::string{e.what()} == "solde insuffisant";
        }
        return false;
    });

    verifier("ERREUR : CarteBloquee a un message clair", [] {
        try {
            throw CarteBloquee{};
        } catch (const ErreurRestauration& e) {
            return std::string{e.what()} == "carte bloquée";
        }
        return false;
    });

    verifier("ERREUR : PlafondDepasse a un message clair", [] {
        try {
            throw PlafondDepasse{};
        } catch (const ErreurRestauration& e) {
            return std::string{e.what()} == "plafond dépassé";
        }
        return false;
    });

    static_assert(std::is_base_of_v<ErreurRestauration, PlafondDepasse>,
                  "PlafondDepasse doit deriver de ErreurRestauration");

    verifier("Montant : affichage '500 FCFA'", [] {
        std::ostringstream flux;
        flux << Montant{500};
        return flux.str() == "500 FCFA";
    });

    // Vérification à la compilation : le constructeur est bien explicit.
    static_assert(!std::is_convertible_v<long long, Montant>,
                  "Montant doit etre construit explicitement");

    std::cout << nbEchecs << " échec(s)\n";
    return nbEchecs == 0 ? 0 : 1;
}