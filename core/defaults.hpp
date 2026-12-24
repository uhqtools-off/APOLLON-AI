// Valeurs par defaut : modele Groq et cle API locale optionnelle (jamais dans le source).
#pragma once

namespace apollon {

// Modele Groq utilise par l'assistant IA.
inline constexpr const char* kDefaultModel = "openai/gpt-oss-120b";

// Cle API par defaut, lue a la compilation dans un en-tete local ignore par git
// (ps4/x64/Release/generated/local_key.hpp, genere depuis secrets/groq_default_key.local).
// Un source public sans ce fichier n'embarque aucune cle : kLocalDefaultApiKey vaut "".
#if defined(__has_include)
#if __has_include("local_key.hpp")
#include "local_key.hpp"
#define APOLLON_HAS_LOCAL_DEFAULT_KEY 1
#endif
#endif
#ifndef APOLLON_HAS_LOCAL_DEFAULT_KEY
inline constexpr const char* kLocalDefaultApiKey = "";
#endif

}  // namespace apollon
