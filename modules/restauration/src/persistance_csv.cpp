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

    // Si tu as besoin de Tarif/Plafonds par defaut, passe-les au constructeur de ServiceRestauration
    // puis appelle service.restaurer(cartes, operations);
    throw ErreurRestauration{"verifier le constructeur par defaut / Tarif & Plafonds de ServiceRestauration"};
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