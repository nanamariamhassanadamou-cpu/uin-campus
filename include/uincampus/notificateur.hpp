#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace uin {

/// Classe abstraite de notification selon l'idiome NVI.
class Notificateur {
public:
  virtual ~Notificateur() = default;

  /// @throws std::invalid_argument si le message est vide ou le destinataire
  /// invalide
  void envoyer(std::string_view destinataire, std::string_view message);

  [[nodiscard]] int nombreEnvois() const { return nombreEnvois_; }
  [[nodiscard]] virtual std::string_view canal() const = 0;

protected:
  Notificateur() = default;
  Notificateur(const Notificateur &) = default;
  Notificateur &operator=(const Notificateur &) = default;
  Notificateur(Notificateur &&) noexcept = default;
  Notificateur &operator=(Notificateur &&) noexcept = default;

private:
  [[nodiscard]] virtual bool
  destinataireValide(std::string_view destinataire) const = 0;
  virtual void transmettre(std::string_view destinataire,
                           std::string_view message) = 0;

  int nombreEnvois_{0};
};

/// Capacité facultative : suivre la bonne réception d'un message.
class AvecAccuseReception {
public:
  virtual ~AvecAccuseReception() = default;

  [[nodiscard]] virtual bool
  accuseRecu(std::string_view destinataire) const = 0;

protected:
  AvecAccuseReception() = default;
  AvecAccuseReception(const AvecAccuseReception &) = default;
  AvecAccuseReception &operator=(const AvecAccuseReception &) = default;
  AvecAccuseReception(AvecAccuseReception &&) noexcept = default;
  AvecAccuseReception &operator=(AvecAccuseReception &&) noexcept = default;
};

class NotificateurSMS final : public Notificateur {
public:
  static constexpr std::size_t longueurMax = 160;

  [[nodiscard]] std::string_view canal() const override { return "SMS"; }

private:
  [[nodiscard]] bool destinataireValide(std::string_view numero) const override;
  void transmettre(std::string_view numero, std::string_view message) override;
};

class NotificateurCourriel final : public Notificateur,
                                   public AvecAccuseReception {
public:
  [[nodiscard]] std::string_view canal() const override { return "Courriel"; }
  [[nodiscard]] bool accuseRecu(std::string_view adresse) const override;

private:
  [[nodiscard]] bool
  destinataireValide(std::string_view adresse) const override;
  void transmettre(std::string_view adresse, std::string_view message) override;

  std::string dernierDestinataire_;
};

} // namespace uin
