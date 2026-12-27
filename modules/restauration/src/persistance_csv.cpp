
#include <uincampus/restauration/persistance_csv.hpp>

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <uincampus/restauration/operation.hpp>

namespace uin::restauration {
namespace {

struct Ligne {
    int numero;
    std::vector<std::string> champs;
};

std::vector<std::string> decouper(const std::string& texte) {
    std::vector<std::string> champs;
    std::size_t debut = 0;
    while (true) {
        const auto fin = texte.find(';', debut);
        if (fin == std::string::npos) {
            champs.push_back(texte.substr(debut));
            return champs;
        }
        champs.push_back(texte.substr(debut, fin - debut));
        debut = fin + 1;
    }
}

[[noreturn]] void echec(const std::string& fichier, int ligne, const std::string& cause) {
    throw ErreurRestauration{fichier + " ligne " + std::to_string(ligne) + " : " + cause};
}

long long nombre(const std::string& fichier, int ligne, const std::string& texte, const char* nom) {
    long long valeur = 0;
    const auto r = std::from_chars(texte.data(), texte.data() + texte.size(), valeur);
    if (texte.empty() || r.ec != std::errc{} || r.ptr != texte.data() + texte.size()) {
        echec(fichier, ligne, std::string{nom} + " n'est pas un nombre entier : '" + texte + "'");
    }
    return valeur;
}

std::vector<Ligne> lire(const std::filesystem::path& chemin, const std::string& entete,
                        std::size_t colonnes) {
    const std::string nom = chemin.filename().string();
    std::ifstream f{chemin};
    if (!f) {
        throw ErreurRestauration{nom + " : fichier introuvable ou illisible (" + chemin.string() + ")"};
    }
    std::vector<Ligne> lignes;
    std::string texte;
    int numero = 0;
    while (std::getline(f, texte)) {
        ++numero;
        if (!texte.empty() && texte.back() == '\r') {
            texte.pop_back();
        }
        if (numero == 1) {
            if (texte.rfind("\xEF\xBB\xBF", 0) == 0) {
                texte.erase(0, 3);
            }
            if (texte != entete) {
                echec(nom, 1, "en-tete invalide (attendu : " + entete + ")");
            }
            continue;
        }
        if (texte.empty()) {
            continue;
        }
        auto champs = decouper(texte);
        if (champs.size() != colonnes) {
            echec(nom, numero, std::to_string(colonnes) + " colonnes attendues, "
                                   + std::to_string(champs.size()) + " trouvees");
        }
        lignes.push_back({numero, std::move(champs)});
    }
    if (numero == 0) {
        echec(nom, 1, "fichier vide");
    }
    return lignes;
}

void verifierChamp(const std::string& texte, const char* nom) {
    if (texte.find_first_of(";\r\n") != std::string::npos) {
        throw ErreurRestauration{std::string{nom}
                                 + " contient un caractere interdit (; ou saut de ligne) : '" + texte + "'"};
    }
}

void ecrireSansRisque(const std::filesystem::path& chemin, const std::string& contenu) {
    const std::string nom = chemin.filename().string();
    const std::filesystem::path temporaire = chemin.string() + ".tmp";
    {
        std::ofstream f{temporaire, std::ios::binary | std::ios::trunc};
        if (!f) {
            throw ErreurRestauration{nom + " : impossible d'ecrire dans " + chemin.parent_path().string()};
        }
        f << contenu;
        f.flush();
        if (!f) {
            throw ErreurRestauration{nom + " : erreur pendant l'ecriture"};
        }
    }
    std::error_code ec;
    std::filesystem::rename(temporaire, chemin, ec);
    if (ec) {
        throw ErreurRestauration{nom + " : remplacement impossible : " + ec.message()};
    }
}

}  // namespace

void PersistanceCsv::charger(ServiceRestauration& service, const std::string& dossier) {
    const std::filesystem::path base{dossier};

    std::vector<CarteCampus> cartes;
    for (const auto& l : lire(base / "cartes.csv", "id;matricule;solde;bloquee;repas_aujourdhui", 5)) {
        const auto& c = l.champs;
        if (c[3] != "0" && c[3] != "1") {
            echec("cartes.csv", l.numero, "bloquee doit valoir 0 ou 1 : '" + c[3] + "'");
        }
        const long long solde = nombre("cartes.csv", l.numero, c[2], "solde");
        const long long repas = nombre("cartes.csv", l.numero, c[4], "repas_aujourdhui");
        if (repas < 0 || repas > 1000000) {
            echec("cartes.csv", l.numero, "repas_aujourdhui hors limites");
        }
        try {
            cartes.push_back(CarteCampus::restaurer(c[0], c[1], Montant{solde}, c[3] == "1",
                                                    static_cast<int>(repas)));
        } catch (const ErreurRestauration& e) {
            echec("cartes.csv", l.numero, e.what());
        }
    }

    std::vector<Operation> operations;
    for (const auto& l : lire(base / "operations.csv", "carte_id;type;montant;date;moyen", 5)) {
        const auto& c = l.champs;
        if (c[1] != "recharge" && c[1] != "paiement") {
            echec("operations.csv", l.numero, "type doit valoir recharge ou paiement : '" + c[1] + "'");
        }
        const long long montant = nombre("operations.csv", l.numero, c[2], "montant");
        try {
            operations.emplace_back(c[0], c[1], Montant{montant}, c[3], c[4]);
        } catch (const ErreurRestauration& e) {
            echec("operations.csv", l.numero, e.what());
        }
    }

    try {
        service.restaurer(std::move(cartes), std::move(operations));
    } catch (const ErreurRestauration& e) {
        throw ErreurRestauration{dossier + " : " + e.what()};
    }
}

void PersistanceCsv::sauvegarder(const ServiceRestauration& service, const std::string& dossier) {
    std::string cartes = "id;matricule;solde;bloquee;repas_aujourdhui\n";
    for (const auto& c : service.cartes()) {
        verifierChamp(c.id(), "identifiant");
        verifierChamp(c.matricule(), "matricule");
        cartes += c.id() + ';' + c.matricule() + ';' + std::to_string(c.solde().francs()) + ';'
                  + (c.estBloquee() ? "1" : "0") + ';' + std::to_string(c.repasAujourdhui()) + '\n';
    }
    std::string operations = "carte_id;type;montant;date;moyen\n";
    for (const auto& o : service.historique()) {
        verifierChamp(o.moyen(), "moyen");
        operations += o.carteId() + ';' + o.type() + ';' + std::to_string(o.montant().francs()) + ';'
                      + o.date() + ';' + o.moyen() + '\n';
    }

    const std::filesystem::path base{dossier};
    std::error_code ec;
    std::filesystem::create_directories(base, ec);
    if (ec) {
        throw ErreurRestauration{dossier + " : dossier impossible a creer : " + ec.message()};
    }
    ecrireSansRisque(base / "cartes.csv", cartes);
    ecrireSansRisque(base / "operations.csv", operations);
}

void PersistanceCsv::exporterHistorique(const ServiceRestauration& service, const std::string& idCarte,
                                        const std::string& fichier) {
    if (!service.trouver(idCarte).has_value()) {
        throw ErreurRestauration{"carte inconnue : " + idCarte};
    }
    std::string contenu = "\xEF\xBB\xBF" "carte_id;type;montant;date;moyen\n";
    for (const auto& o : service.historiqueDe(idCarte)) {
        contenu += o.carteId() + ';' + o.type() + ';' + std::to_string(o.montant().francs()) + ';'
                   + o.date() + ';' + o.moyen() + '\n';
    }
    const std::filesystem::path chemin{fichier};
    if (chemin.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(chemin.parent_path(), ec);
    }
    ecrireSansRisque(chemin, contenu);
}

}  // namespace uin::restauration
#include "uincampus/restauration/persistance_csv.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "uincampus/restauration/carte_campus.hpp"
#include "uincampus/restauration/erreurs.hpp"
#include "uincampus/restauration/montant.hpp"
#include "uincampus/restauration/operation.hpp"
#include "uincampus/restauration/service_restauration.hpp"

namespace uin::restauration {

namespace {
std::vector<std::string> decouperLigne(const std::string& ligne, char separateur = ';') {
    std::vector<std::string> champs;
    std::stringstream ss(ligne);
    std::string cellule;
    while (std::getline(ss, cellule, separateur)) {
        champs.push_back(cellule);
    }
    return champs;
}
} // namespace

void PersistanceCsv::sauvegarder(const ServiceRestauration& service,
                                 const std::string& cheminFichier) {
    std::ofstream out(cheminFichier);
    if (!out.is_open()) {
        throw ErreurRestauration{"impossible d'ouvrir le fichier en ecriture : " + cheminFichier};
    }

    // Section cartes
    out << "[CARTES]\n";
    out << "id;matricule;solde;bloquee;repas\n";
    for (const auto& carte : service.cartes()) {
        // Adapte solde/bloquee/repas selon les getters exacts de CarteCampus
        out << carte.id() << ';'
            << carte.matricule() << ';'
            << carte.solde().francs() << ';'
            << (carte.estBloquee() ? 1 : 0) << ';'
            << carte.repasAujourdhui() << '\n';
    }

    // Section operations
    out << "[OPERATIONS]\n";
    out << "carte_id;type;montant;date;moyen\n";
    for (const auto& op : service.historique()) {
        // Adapte les getters exacts selon operation.hpp
        out << op.carteId() << ';'
            << op.type() << ';'
            << op.montant().francs() << ';'
            << op.date() << ';'
            << op.moyen() << '\n';
    }
}

ServiceRestauration PersistanceCsv::charger(const std::string& cheminFichier) {
    std::ifstream in(cheminFichier);
    if (!in.is_open()) {
        throw ErreurRestauration{"impossible d'ouvrir le fichier en lecture : " + cheminFichier};
    }

    enum class Section { Aucune, Cartes, Operations };
    Section section = Section::Aucune;

    std::vector<CarteCampus> cartes;
    std::vector<Operation> operations;
    std::string ligne;

    while (std::getline(in, ligne)) {
        if (ligne.empty()) {
            continue;
        }
        if (ligne == "[CARTES]") {
            section = Section::Cartes;
            std::getline(in, ligne); // saute l'en-tete
            continue;
        }
        if (ligne == "[OPERATIONS]") {
            section = Section::Operations;
            std::getline(in, ligne); // saute l'en-tete
            continue;
        }

        const auto champs = decouperLigne(ligne);
        if (section == Section::Cartes && champs.size() == 5) {
            const Montant solde{std::stoll(champs[2])};
            const bool bloquee = (champs[3] == "1");
            const int repas = std::stoi(champs[4]);
            cartes.push_back(CarteCampus::restaurer(champs[0], champs[1], solde, bloquee, repas));
        } else if (section == Section::Operations && champs.size() == 5) {
            const Montant montant{std::stoll(champs[2])};
            operations.emplace_back(champs[0], champs[1], montant, champs[3], champs[4]);
        }
    }

    Tarif tarif{Montant{500}, Montant{1000}, Montant{1500}};
Plafonds plafonds{Montant{100000}, 3};
ServiceRestauration service(tarif, plafonds);
return service;
}

void PersistanceCsv::exporterHistorique(const ServiceRestauration& service,
                                        const std::string& idCarte,
                                        const std::string& cheminFichier) {
    std::ofstream out(cheminFichier);
    if (!out.is_open()) {
        throw ErreurRestauration{"impossible d'ouvrir le fichier d'export : " + cheminFichier};
    }

    out << "carte_id;type;montant;date;moyen\n";
    for (const auto& op : service.historiqueDe(idCarte)) {
        out << op.carteId() << ';'
            << op.type() << ';'
            << op.montant().francs() << ';'
            << op.date() << ';'
            << op.moyen() << '\n';
    }
}

} // namespace uin::restauration
