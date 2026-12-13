#include "uincampus/notificateur.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <stdexcept>

namespace uin {

void Notificateur::envoyer(std::string_view destinataire,
                           std::string_view message) {
  if (message.empty()) {
    throw std::invalid_argument("Message vide");
  }
  if (!destinataireValide(destinataire)) {
    throw std::invalid_argument(std::format(
        "Destinataire invalide pour {} : {}", canal(), destinataire));
  }
  transmettre(destinataire, message);
  ++nombreEnvois_;
}

bool NotificateurSMS::destinataireValide(std::string_view numero) const {
  constexpr std::string_view indicatif{"+227"};
  return numero.size() == indicatif.size() + 8 &&
         numero.starts_with(indicatif) &&
         std::ranges::all_of(numero.substr(indicatif.size()),
                             [](char c) { return c >= '0' && c <= '9'; });
}

void NotificateurSMS::transmettre(std::string_view numero,
                                  std::string_view message) {
  std::cout << std::format("[SMS {}] {}\n", numero,
                           message.substr(0, longueurMax));
}

bool NotificateurCourriel::destinataireValide(std::string_view adresse) const {
  const auto arobase = adresse.find('@');
  return arobase != std::string_view::npos && arobase > 0 &&
         adresse.find('.', arobase) != std::string_view::npos;
}

void NotificateurCourriel::transmettre(std::string_view adresse,
                                       std::string_view message) {
  std::cout << std::format("[Courriel {}] {}\n", adresse, message);
  dernierDestinataire_ = adresse;
}

bool NotificateurCourriel::accuseRecu(std::string_view adresse) const {
  return adresse == dernierDestinataire_;
}

} // namespace uin
