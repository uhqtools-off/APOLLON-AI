// Actions PS4 que l'assistant IA peut demander avec une balise [ACTION:...] dans sa reponse.
// Lecture, validation et normalisation pures (testables sur hote, sans API PS4).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace apollon {

enum class ActionKind {
    None = 0,
    Capture,      // capture d'ecran
    Infos,        // infos de la console (firmware, nom, utilisateur, langue)
    Notif,        // notification PS4 : arg = texte (ASCII, 120 caracteres max)
    Manette,      // couleur de la manette : arg = "#RRGGBB"
    Langue,       // langue d'Apollon : arg = "fr", "en" ou "es"
    Lancer,       // lancer une application : arg = identifiant (CUSA00001)
    Accueil,      // fermer Apollon et revenir au menu PS4
    Extinction,   // eteindre la PS4
    Redemarrage,  // redemarrer la PS4
};

inline constexpr std::size_t kMaxNotifChars = 120;

struct AssistantAction {
    ActionKind kind = ActionKind::None;
    std::string arg;
};

// Extrait la premiere action valide d'une reponse IA (balise [ACTION:...], insensible a la
// casse) et retire toutes les balises [ACTION:...] du texte affiche. Une balise inconnue ou
// un argument invalide est retiree ; *invalid vaut true si aucune action valide n'a ete trouvee.
AssistantAction extract_assistant_action(std::string* reply, bool* invalid = nullptr);

// Vrai si l'identifiant est au format PS4 : 4 lettres A-Z puis 5 chiffres (ex. CUSA00001).
bool valid_title_id(const std::string& id);

// Normalise une couleur : nom (rouge, vert, bleu, jaune, violet, cyan, rose, blanc, orange,
// turquoise, en FR/EN/ES) ou #RRGGBB. Ecrit "#RRGGBB" majuscule dans *out.
bool normalize_color(const std::string& input, std::string* out);

// Normalise une langue : fr/francais/french..., en/english..., es/espanol/spanish...
// Retourne "fr", "en", "es" ou "" si inconnue.
std::string normalize_language(const std::string& input);

// Texte libre d'action : ASCII imprimable, espaces reduits, longueur maximale max_len.
std::string sanitize_action_text(const std::string& input, std::size_t max_len);

// "#RRGGBB" ou "RRGGBB" -> composantes RVB (false si invalide).
bool parse_hex_color(const std::string& hex, uint8_t* r, uint8_t* g, uint8_t* b);

// Nom technique pour le journal : "CAPTURE", "INFOS", "NOTIF", ... ou "AUCUNE".
const char* action_name(ActionKind kind);

}  // namespace apollon
