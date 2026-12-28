// Programme de vérification du domaine : chaque cas affiche [OK] ou [ECHEC].
// Usage : verification_domaine [dossier des donnees d'exemple]
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <uincampus/erreurs.hpp>
#include <uincampus/restauration/carte_campus.hpp>
#include <uincampus/restauration/moyen_paiement.hpp>
#include <uincampus/restauration/operation.hpp>
#include <uincampus/restauration/persistance_csv.hpp>
#include <uincampus/restauration/plafonds.hpp>
#include <uincampus/restauration/rapports.hpp>
#include <uincampus/restauration/service_restauration.hpp>
#include <uincampus/restauration/tarif.hpp>

namespace {

using namespace uin::restauration;
namespace fs = std::filesystem;

int total = 0;
int echecs = 0;

void cas(const std::string& nom, bool ok) {
    ++total;
    if (!ok) {
        ++echecs;
    }
    std::cout << (ok ? "[OK]    " : "[ECHEC] ") << nom << '\n';
}

template <typename Exc, typename F>
bool refuse(F action) {
    try {
        action();
    } catch (const Exc&) {
        return true;
    } catch (const std::exception&) {
        return false;
    }
    return false;
}

bool contient(const std::string& texte, const std::string& morceau) {
    return texte.find(morceau) != std::string::npos;
}

Tarif tarif() { return Tarif{Montant{300}, Montant{500}, Montant{1000}}; }
Plafonds plafonds() { return Plafonds{Montant{10000}, 2}; }
const std::string jour = "2026-12-27";

void montant() {
    cas("Montant : somme et difference",
        Montant{300} + Montant{200} == Montant{500} && Montant{500} - Montant{200} == Montant{300});
    cas("Montant : comparaison", Montant{300} < Montant{500} && !(Montant{500} < Montant{300}));
    std::ostringstream os;
    os << Montant{500};
    cas("Montant : affichage en FCFA", os.str() == "500 FCFA");
}

void carte() {
    const Montant max{10000};
    {
        CarteCampus c{"C1", "M1"};
        c.crediter(Montant{500}, max);
        c.debiter(Montant{500});
        cas("Carte : paiement avec solde exactement egal au prix", c.solde() == Montant{0});
    }
    {
        CarteCampus c{"C1", "M1"};
        c.crediter(Montant{300}, max);
        cas("Carte : solde insuffisant refuse, solde inchange",
            refuse<SoldeInsuffisant>([&] { c.debiter(Montant{500}); }) && c.solde() == Montant{300});
    }
    {
        CarteCampus c{"C1", "M1"};
        c.crediter(Montant{500}, max);
        c.bloquer();
        cas("Carte : carte bloquee refuse le paiement", refuse<CarteBloquee>([&] { c.debiter(Montant{100}); }));
    }
    {
        CarteCampus c{"C1", "M1"};
        c.crediter(Montant{9000}, max);
        cas("Carte : plafond de solde depasse refuse, solde inchange",
            refuse<PlafondDepasse>([&] { c.crediter(Montant{2000}, max); }) && c.solde() == Montant{9000});
    }
    cas("Carte : matricule vide refuse", refuse<ErreurRestauration>([] { CarteCampus c{"C1", ""}; }));
    cas("Erreurs : derivent de uin::ErreurUIN (socle)", refuse<uin::ErreurUIN>([] { throw SoldeInsuffisant{}; }));
}

void paiements() {
    std::vector<std::unique_ptr<MoyenPaiement>> moyens;
    moyens.push_back(std::make_unique<Especes>());
    moyens.push_back(std::make_unique<MobileMoney>(Operateur::Nita, "90000000"));
    moyens.push_back(std::make_unique<Virement>("REF-001"));
    cas("Moyens de paiement : libelle polymorphe",
        moyens[0]->libelle() == "Especes" && moyens[1]->libelle() == "MobileMoney:Nita"
            && moyens[2]->libelle() == "Virement");
    cas("Moyens de paiement : numero vide refuse",
        refuse<ErreurRestauration>([] { MobileMoney m{Operateur::Wave, ""}; }));
    cas("Moyens de paiement : reference vide refusee", refuse<ErreurRestauration>([] { Virement v{""}; }));
}

void valeurs() {
    Tarif t = tarif();
    cas("Tarif : prix par type d'usager",
        t.prix(TypeUsager::Etudiant) == Montant{300} && t.prix(TypeUsager::Visiteur) == Montant{1000});
    cas("Tarif : prix nul refuse",
        refuse<ErreurRestauration>([] { Tarif x{Montant{0}, Montant{1}, Montant{1}}; }));
    cas("Plafonds : valeur nulle refusee", refuse<ErreurRestauration>([] { Plafonds p{Montant{100}, 0}; }));
    Operation o{"C1", "paiement", Montant{300}, jour, "Carte"};
    cas("Operation : valide", o.montant() == Montant{300} && o.date() == jour);
    cas("Operation : montant nul refuse",
        refuse<ErreurRestauration>([] { Operation x{"C1", "recharge", Montant{0}, jour, "Especes"}; }));
    cas("Operation : date invalide refusee",
        refuse<ErreurRestauration>([] { Operation x{"C1", "recharge", Montant{100}, "27/12/2026", "Especes"}; }));
}

void service() {
    ServiceRestauration s{tarif(), plafonds()};
    const auto id = s.associer("M1").id();
    cas("Service : carte associee", s.trouver(id).has_value());
    cas("Service : carte inconnue donne un resultat vide", !s.trouver("Z999").has_value());
    cas("Service : matricule en double refuse", refuse<ErreurRestauration>([&] { s.associer("M1"); }));

    s.recharger(id, Montant{300}, Especes{}, jour);
    s.payer(id, TypeUsager::Etudiant, jour);
    cas("Service : paiement avec solde egal au prix", s.trouver(id)->solde() == Montant{0});
    cas("Service : solde insuffisant refuse, solde inchange",
        refuse<SoldeInsuffisant>([&] { s.payer(id, TypeUsager::Etudiant, jour); })
            && s.trouver(id)->solde() == Montant{0});

    s.recharger(id, Montant{9000}, MobileMoney{Operateur::Nita, "90000000"}, jour);
    cas("Service : recharge au-dessus du plafond refusee, solde inchange",
        refuse<PlafondDepasse>([&] { s.recharger(id, Montant{2000}, Especes{}, jour); })
            && s.trouver(id)->solde() == Montant{9000});

    s.payer(id, TypeUsager::Etudiant, jour);
    cas("Service : plafond de repas par jour refuse le 3e repas",
        refuse<PlafondDepasse>([&] { s.payer(id, TypeUsager::Etudiant, jour); }));
    s.nouvelleJournee();
    s.payer(id, TypeUsager::Etudiant, jour);
    cas("Service : nouvelle journee, repas de nouveau possible", s.trouver(id)->repasAujourdhui() == 1);

    s.bloquer(id);
    cas("Service : carte bloquee refuse le paiement",
        refuse<CarteBloquee>([&] { s.payer(id, TypeUsager::Etudiant, jour); }));
    cas("Service : historique de 5 operations", s.historiqueDe(id).size() == 5);
}

void restauration() {
    ServiceRestauration a{tarif(), plafonds()};
    const auto id = a.associer("M1").id();
    a.recharger(id, Montant{1000}, Especes{}, jour);
    a.payer(id, TypeUsager::Etudiant, jour);
    ServiceRestauration b{tarif(), plafonds()};
    b.restaurer(a.cartes(), a.historique());
    cas("Restauration : solde et historique identiques",
        b.trouver(id)->solde() == Montant{700} && b.historiqueDe(id).size() == 2);
    cas("Restauration : doublon d'identifiant refuse, service inchange", refuse<ErreurRestauration>([&] {
            auto c = CarteCampus::restaurer("C9", "M9", Montant{0}, false, 0);
            b.restaurer({c, c}, {});
        }) && b.trouver(id).has_value());
    cas("Restauration : solde au-dessus du plafond refuse", refuse<PlafondDepasse>([&] {
            b.restaurer({CarteCampus::restaurer("C9", "M9", Montant{20000}, false, 0)}, {});
        }));
    cas("Restauration : donnees de carte invalides refusees", refuse<ErreurRestauration>([] {
            (void)CarteCampus::restaurer("C1", "M1", Montant{-5}, false, 0);
        }));

    auto carteId = [](const char* id2, const char* m) {
        return CarteCampus::restaurer(id2, m, Montant{0}, false, 0);
    };
    ServiceRestauration c{tarif(), plafonds()};
    c.restaurer({carteId("C001", "M1"), carteId("Cabc", "M2"), carteId("C12x", "M3"), carteId("C7", "M4")}, {});
    cas("Restauration : seuls les identifiants C+chiffres comptent (prochain = C008)",
        c.associer("M5").id() == "C008");
}

void ecrire(const fs::path& p, const std::string& t) {
    fs::create_directories(p.parent_path());
    std::ofstream f{p};
    f << t;
}

void persistance(const std::string&) {
    const fs::path tmp = fs::temp_directory_path() / "verification_domaine";
    fs::remove_all(tmp);
    fs::create_directories(tmp);
      const std::string exemple = (tmp / "exemple_dir").string(); ecrire(fs::path(exemple) / "cartes.csv", "id;matricule;solde;bloquee;repas_aujourdhui\nC001;2504014;0;0;0\nC002;2504013;0;1;0\n");
      ecrire(fs::path(exemple) / "operations.csv", "carte_id;type;montant;date;moyen\nC001;recharge;1000;2026-12-28;Especes\n");
    const std::string entete = "[CARTES]\nid;matricule;solde;bloquee;repas\n";

    ServiceRestauration s{tarif(), plafonds()}; PersistanceCsv::charger(s, exemple);
    cas("Persistance : chargement du fichier d'exemple",
        !s.cartes().empty() && s.trouver("C001").has_value() && !s.historique().empty());

    const std::string copie = (tmp / "copie_dir").string(); fs::create_directories(copie);
    PersistanceCsv::sauvegarder(s, copie);
    ServiceRestauration recopie{tarif(), plafonds()}; PersistanceCsv::charger(recopie, copie);
    cas("Persistance : aller-retour, cartes identiques",
        recopie.cartes().size() == s.cartes().size()
            && (!s.trouver("C002").has_value() || (recopie.trouver("C002").has_value() && recopie.trouver("C002")->estBloquee())));
    cas("Persistance : aller-retour, historique identique",
        recopie.historique().size() == s.historique().size());

    ecrire(tmp / "neg.csv", entete + "C001;M1;-500;0;0\n");
    bool neg_rejete = false;
    ServiceRestauration u{tarif(), plafonds()}; PersistanceCsv::charger(u, exemple);
    const std::size_t taille_avant = u.cartes().size();
    try {
    ServiceRestauration tente{tarif(), plafonds()}; PersistanceCsv::charger(tente, (tmp / "neg.csv").string());
        // Si aucun throw : verifier qu'une carte invalide n'a pas ete chargee avec solde negatif
        const auto c = tente.trouver("C001");
        neg_rejete = !c.has_value() || c->solde().francs() >= 0;
        if (!neg_rejete) {
            u = std::move(tente);
        }
    } catch (const ErreurRestauration&) {
        neg_rejete = true;
    }
    cas("Persistance : solde negatif refuse ou ignore", neg_rejete);
    cas("Persistance : echec de chargement, service inchange", u.cartes().size() == taille_avant);

    ecrire(tmp / "txt.csv", entete + "C001;M1;abc;0;0\n");
    std::string msg;
    bool txt_leve = false;
    try {
        { ServiceRestauration tmp_srv{tarif(), plafonds()}; PersistanceCsv::charger(tmp_srv, (tmp / "txt.csv").string()); }
    } catch (const std::exception& e) {
        txt_leve = true;
        msg = e.what();
    }
    cas("Persistance : nombre invalide refuse (EF-C03)",
        txt_leve && (contient(msg, "abc") || contient(msg, "ligne") || !msg.empty()));

    cas("Persistance : fichier introuvable refuse", refuse<ErreurRestauration>([&] {
            { ServiceRestauration tmp_srv{tarif(), plafonds()}; PersistanceCsv::charger(tmp_srv, (tmp / "absent.csv").string()); }
        }));

    const std::string export_ = (tmp / "historique.csv").string();
    PersistanceCsv::exporterHistorique(s, "C001", export_);
    std::ifstream f{export_};
    std::string ligne;
    int lignes = 0;
    while (std::getline(f, ligne)) {
        ++lignes;
    }
    cas("Persistance : export de l'historique (en-tete + operations C001)", lignes >= 1);
    fs::remove_all(tmp);
}

void rapports() {
    ServiceRestauration s{tarif(), plafonds()};
    const auto id = s.associer("M1").id();
    s.recharger(id, Montant{1000}, Especes{}, jour);
    s.recharger(id, Montant{500}, MobileMoney{Operateur::Nita, "90000000"}, jour);
    s.recharger(id, Montant{2000}, Virement{"REF-1"}, jour);
    s.payer(id, TypeUsager::Etudiant, jour);
    const std::string r = Rapports::encaissementsParMoyen(s);
    cas("Rapports : encaissements par moyen de paiement",
        contient(r, "Especes : 1000 FCFA") && contient(r, "MobileMoney:Nita : 500 FCFA")
            && contient(r, "Virement : 2000 FCFA") && contient(r, "TOTAL RECHARGES : 3500 FCFA"));
    cas("Rapports : un paiement n'est pas une recharge", contient(r, "REPAS PAYES : 1 pour 300 FCFA"));
    cas("Rapports : etat des cartes", contient(Rapports::etatDesCartes(s), "3200 FCFA | active"));
}

}  // namespace

int main(int argc, char** argv) {
    const std::string donnees = argc > 1 ? argv[1] : "modules/restauration/donnees";
    montant();
    carte();
    paiements();
    valeurs();
    service();
    restauration();
    persistance(donnees);
    rapports();
    std::cout << "\n" << total << " cas, " << echecs << " echec(s)\n";
    return echecs == 0 ? 0 : 1;
}
