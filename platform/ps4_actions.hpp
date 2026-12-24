// Execution des actions PS4 demandees par l'assistant (API systeme OpenOrbis).
#pragma once

#include <cstdint>
#include <string>

#include "core/actions.hpp"
#include "core/log.hpp"

namespace apollon {

// Execute une action systeme sur la PS4 (Capture, Infos, Notif, Manette, Lancer, Accueil,
// Extinction, Redemarrage). Langue est geree par App (stockage + interface).
// Retourne true si l'action a reussi ; *detail contient un texte ASCII court (infos ou code).
// pad_handle < 0 si la manette n'est pas ouverte. Ne journalise jamais de secret.
bool ps4_run_action(ActionKind kind, const std::string& arg, int32_t pad_handle, Log& log, std::string* detail);

}  // namespace apollon
