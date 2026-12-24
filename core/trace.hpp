// Trace de demarrage et gestion des crashs (PS4 uniquement).
// Sur PC (tests hote, apercus), toutes les fonctions sont des no-op.
#pragma once

namespace apollon {
namespace trace {

#ifdef __PS4__
// Ouvre /data/apollon/logs/boot_trace.log (secours /temp/apollon/logs) en ajout.
void begin();
// Ajoute une ligne "<ms> <tag>" au fichier de trace (sans stdio, sans allocation).
void mark(const char* tag);
void mark_int(const char* tag, long long value);
// Gestionnaire de signal (SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT) : ecrit le registre fautif.
void install_crash_handler();
// Gestionnaire std::terminate : ecrit un marqueur avant de quitter.
void install_terminate_handler();
#else
inline void begin() {}
inline void mark(const char*) {}
inline void mark_int(const char*, long long) {}
inline void install_crash_handler() {}
inline void install_terminate_handler() {}
#endif

}  // namespace trace
}  // namespace apollon
