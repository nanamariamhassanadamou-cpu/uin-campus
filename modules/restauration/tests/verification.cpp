#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <fstream>
#include <iterator>

#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/carte_campus.hpp>
#include <uincampus/restauration/moyen_paiement.hpp>
#include <uincampus/restauration/plafonds.hpp>
#include <uincampus/restauration/service_restauration.hpp>
#include <uincampus/restauration/tarif.hpp>
#include <uincampus/restauration/types.hpp>
#include <uincampus/restauration/persistance_csv.hpp>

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
        using uin::restauration::CarteCampus;
            using uin::restauration::Especes;
    using uin::restauration::Plafonds;
        using uin::restauration::PersistanceCsv;
    using uin::restauration::ServiceRestauration;
    using uin::restauration::Tarif;
    using uin::restauration::TypeUsager;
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
        verifier("CarteCampus : debit quand solde == prix (500), solde = 0", [] {
        CarteCampus carte{"C1", "MAT001"};
        carte.crediter(Montant{500}, Montant{10000});
        carte.debiter(Montant{500});
        return carte.solde() == Montant{0};
    });

    verifier("ERREUR : solde insuffisant refuse, solde inchange", [] {
        CarteCampus carte{"C2", "MAT002"};
        carte.crediter(Montant{300}, Montant{10000});
        try {
            carte.debiter(Montant{500});
        } catch (const SoldeInsuffisant&) {
            return carte.solde() == Montant{300};
        }
        return false;
    });

    verifier("ERREUR : carte bloquee refuse le debit, solde inchange", [] {
        CarteCampus carte{"C3", "MAT003"};
        carte.crediter(Montant{1000}, Montant{10000});
        carte.bloquer();
        try {
            carte.debiter(Montant{500});
        } catch (const CarteBloquee&) {
            return carte.solde() == Montant{1000} && carte.estBloquee();
        }
        return false;
    });

    verifier("LIMITE : plafond atteint accepte, plafond + 1 refuse", [] {
        CarteCampus carte{"C4", "MAT004"};
        carte.crediter(Montant{10000}, Montant{10000});
        try {
            carte.crediter(Montant{1}, Montant{10000});
        } catch (const PlafondDepasse&) {
            return carte.solde() == Montant{10000};
        }
        return false;
    });

    verifier("ERREUR : matricule vide refuse a la creation", [] {
        try {
            [[maybe_unused]] CarteCampus carte{"C5", ""};
        } catch (const ErreurRestauration&) {
            return true;
        }
        return false;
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
        const auto creerService = [] {
        return ServiceRestauration{Tarif{Montant{200}, Montant{300}, Montant{500}},
                                   Plafonds{Montant{10000}, 2}};
    };

    verifier("Service : recharger 1000 puis payer (etudiant 200) -> solde 800", [&] {
        auto service = creerService();
        const auto carte = service.associer("MAT100");
        service.recharger(carte.id(), Montant{1000}, Especes{}, "2026-12-19");
        service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        const auto trouvee = service.trouver(carte.id());
        return trouvee.has_value() && trouvee->solde() == Montant{800} &&
               service.historiqueDe(carte.id()).size() == 2;
    });

    verifier("Service : paiement refuse (100 < 200), carte et historique inchanges", [&] {
        auto service = creerService();
        const auto carte = service.associer("MAT101");
        service.recharger(carte.id(), Montant{100}, Especes{}, "2026-12-19");
        try {
            service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        } catch (const SoldeInsuffisant&) {
            const auto trouvee = service.trouver(carte.id());
            return trouvee.has_value() && trouvee->solde() == Montant{100} &&
                   trouvee->repasAujourdhui() == 0 &&
                   service.historiqueDe(carte.id()).size() == 1;
        }
        return false;
    });

    verifier("ERREUR : carte inconnue refusee par le service", [&] {
        auto service = creerService();
        try {
            service.payer("C999", TypeUsager::Etudiant, "2026-12-19");
        } catch (const ErreurRestauration&) {
            return true;
        }
        return false;
    });

    verifier("LIMITE : 2 repas/jour OK, le 3e refuse, OK apres nouvelleJournee", [&] {
        auto service = creerService();
        const auto carte = service.associer("MAT102");
        service.recharger(carte.id(), Montant{2000}, Especes{}, "2026-12-19");
        service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        bool refuse = false;
        try {
            service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        } catch (const PlafondDepasse&) {
            refuse = true;
        }
        service.nouvelleJournee();
        service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-20");
        return refuse;
    });

    verifier("ERREUR : deux cartes pour le meme matricule refusees", [&] {
        auto service = creerService();
        [[maybe_unused]] const auto premiere = service.associer("MAT103");
        try {
            [[maybe_unused]] const auto seconde = service.associer("MAT103");
        } catch (const ErreurRestauration&) {
            return true;
        }
        return false;
    });
        const auto lireFichier = [](const std::string& chemin) {
        std::ifstream flux{chemin};
        return std::string{std::istreambuf_iterator<char>{flux},
                           std::istreambuf_iterator<char>{}};
    };

    verifier("CSV : sauvegarder ecrit cartes et operations au format attendu", [&] {
        auto service = creerService();
        const auto carte = service.associer("MAT300");
        service.recharger(carte.id(), Montant{1000}, Especes{}, "2026-12-19");
        service.payer(carte.id(), TypeUsager::Etudiant, "2026-12-19");
        const std::string fichier = "/tmp/verif_sauvegarde.csv";
        PersistanceCsv::sauvegarder(service, fichier);
        const std::string contenu = lireFichier(fichier);
        return contenu.find("[CARTES]") != std::string::npos &&
               contenu.find("C001;MAT300;800;0;1") != std::string::npos &&
               contenu.find("[OPERATIONS]") != std::string::npos &&
               contenu.find("C001;paiement;200;2026-12-19") != std::string::npos;
    });

    verifier("CSV : exporterHistorique ecrit l'en-tete et les operations", [&] {
        auto service = creerService();
        const auto carte = service.associer("MAT301");
        service.recharger(carte.id(), Montant{500}, Especes{}, "2026-12-19");
        const std::string fichier = "/tmp/verif_historique.csv";
        PersistanceCsv::exporterHistorique(service, carte.id(), fichier);
        const std::string contenu = lireFichier(fichier);
        return contenu.find("carte_id;type;montant;date;moyen") != std::string::npos &&
               contenu.find("C001;recharge;500;2026-12-19") != std::string::npos;
    });

    verifier("ERREUR : charger un fichier CSV inexistant refuse", [&] {
        try {
            [[maybe_unused]] const auto service =
                ServiceRestauration srv = creerService();
                    PersistanceCsv::charger(srv, "/tmp/n_existe_pas.csv");
        } catch (const ErreurRestauration&) {
            return true;
        }
        return false;
    });

    verifier("ERREUR : sauvegarder dans un dossier inexistant refuse", [&] {
        auto service = creerService();
        try {
            PersistanceCsv::sauvegarder(service, "/dossier_inexistant/x.csv");
        } catch (const ErreurRestauration&) {
            return true;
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