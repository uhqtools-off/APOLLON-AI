#include "core/i18n.hpp"

#include <cstddef>

namespace apollon {

namespace {

#define S(fr, en, es) {fr, en, es}

const char* const kTable[static_cast<int>(Str::Count)][3] = {
    // Commun
    S("NEURAL DESKTOP", "NEURAL DESKTOP", "NEURAL DESKTOP"),
    S("SYSTEME SECURISE", "SYSTEM SECURE", "SISTEMA SEGURO"),
    S("Options : menu principal", "Options: main menu", "Opciones: menu principal"),
    S("Rond : quitter", "Circle: quit", "Circulo: salir"),
    S("Rond : retour a l'accueil", "Circle: back to home", "Circulo: volver al inicio"),
    S("Triangle : dire bonjour a Orbi", "Triangle: say hi to Orbi", "Triangulo: saluda a Orbi"),
    S("Note : ", "Note: ", "Nota: "),
    // Accueil
    S("ASSISTANT IA  /  GROQ CLOUD", "AI ASSISTANT  /  GROQ CLOUD", "ASISTENTE IA  /  GROQ CLOUD"),
    S("Bonjour, je suis Apollon.", "Hello, I am Apollon.", "Hola, soy Apollon."),
    S("Votre copilote IA vit sur votre PS4. Connexion chiffree, memoire locale et donnees sous votre controle.",
      "Your AI copilot lives on your PS4. Encrypted connection, local memory and data under your control.",
      "Tu copiloto de IA vive en tu PS4. Conexion cifrada, memoria local y datos bajo tu control."),
    S("CONNEXION", "CONNECTION", "CONEXION"),
    S("STOCKAGE", "STORAGE", "ALMACENAMIENTO"),
    S("SESSION", "SESSION", "SESION"),
    S("Prete", "Ready", "Lista"),
    S("Indisponible", "Unavailable", "No disponible"),
    S("OK - 6/6", "OK - 6/6", "OK - 6/6"),
    S("Erreur", "Error", "Error"),
    S("Demarrage #%d", "Boot #%d", "Arranque #%d"),
    S("Boot ID %s", "Boot ID %s", "Boot ID %s"),
    S("Cle API : presente", "API key: present", "Clave API: presente"),
    S("Cle API : absente", "API key: missing", "Clave API: ausente"),
    S("Chiffrement TLS actif", "TLS encryption active", "Cifrado TLS activo"),
    S("DERNIER TEST", "LAST TEST", "ULTIMO TEST"),
    S("Aucun test pour le moment.", "No test yet.", "Ninguna prueba por ahora."),
    S("Croix : ecrire a l'IA", "Cross: write to the AI", "Cruz: escribir a la IA"),
    S("Reglages", "Settings", "Ajustes"),
    S("Activite", "Activity", "Actividad"),
    S("Systeme", "System", "Sistema"),
    S("Runtime : C++17 natif", "Runtime: native C++17", "Runtime: C++17 nativo"),
    S("Cle API : presente (%s)", "API key: present (%s)", "Clave API: presente (%s)"),
    S("Cle API : absente (%s)", "API key: missing (%s)", "Clave API: ausente (%s)"),
    S("Manette : detectee", "Controller: detected", "Mando: detectado"),
    S("Manette : detectee - boutons : %s", "Controller: detected - buttons: %s", "Mando: detectado - botones: %s"),
    S("Manette : absente - boutons : aucun", "Controller: missing - buttons: none", "Mando: ausente - botones: ninguno"),
    S("aucun", "none", "ninguno"),
    S("Stockage indisponible : le test HTTPS est desactive.",
      "Storage unavailable: the HTTPS test is disabled.",
      "Almacenamiento no disponible: la prueba HTTPS esta desactivada."),
    S("ORBI", "ORBI", "ORBI"),
    S("COMPAGNON IA", "AI COMPANION", "COMPANERO IA"),
    S("EN LIGNE", "ONLINE", "EN LINEA"),
    S("Pret ! Appuie sur Croix pour ecrire a Orbi.", "Ready! Press Cross to write to Orbi.",
      "Listo! Pulsa Cruz para escribir a Orbi."),
    S("Ajoute ta cle API dans Reglages pour utiliser Groq.", "Add your API key in Settings to use Groq.",
      "Anade tu clave API en Ajustes para usar Groq."),
    S("Le stockage pose probleme. Verifie le journal.", "Storage has a problem. Check the log.",
      "El almacenamiento tiene un problema. Revisa el registro."),
    S("Ouvre Reglages pour changer la langue ou ta cle API.", "Open Settings to change the language or your API key.",
      "Abre Ajustes para cambiar el idioma o tu clave API."),
    S("Ouvre Activite pour revoir les evenements reels.", "Open Activity to review real events.",
      "Abre Actividad para ver los eventos reales."),
    S("Ouvre Systeme pour voir tous les diagnostics.", "Open System to see all diagnostics.",
      "Abre Sistema para ver todos los diagnosticos."),
    S("Coucou ! Moi, c'est Orbi !", "Hi there! I am Orbi!", "Hola! Soy Orbi!"),
    S("Equipe pour explorer le cloud !", "Built to explore the cloud!", "Listo para explorar la nube!"),
    S("Tu veux tester la connexion ?", "Want to test the connection?", "Quieres probar la conexion?"),
    S("J'adore quand tu appuies sur Triangle !", "I love it when you press Triangle!", "Me encanta cuando pulsas Triangulo!"),
    // Applications / menu
    S("AI Assistant", "AI Assistant", "AI Assistant"),
    S("AI Agent", "AI Agent", "AI Agent"),
    S("File Explorer", "File Explorer", "File Explorer"),
    S("Console Manager", "Console Manager", "Console Manager"),
    S("Memory Center", "Memory Center", "Memory Center"),
    S("Activity Center", "Activity Center", "Activity Center"),
    S("Plugin Center", "Plugin Center", "Plugin Center"),
    S("Web Center", "Web Center", "Web Center"),
    S("PS4 AI Academy", "PS4 AI Academy", "PS4 AI Academy"),
    S("Settings", "Settings", "Settings"),
    S("Assistant IA, connexion Groq et compagnon Orbi.", "AI assistant, Groq connection and Orbi companion.",
      "Asistente IA, conexion Groq y companero Orbi."),
    S("Actions autonomes encadrees par des confirmations.", "Autonomous actions guarded by confirmations.",
      "Acciones autonomas con confirmaciones."),
    S("Parcourir les fichiers de la console.", "Browse files on the console.", "Explorar archivos de la consola."),
    S("Diagnostics, stockage, manette et journal.", "Diagnostics, storage, controller and log.",
      "Diagnosticos, almacenamiento, mando y registro."),
    S("Memoire persistante et notes de contexte.", "Persistent memory and context notes.", "Memoria persistente y notas de contexto."),
    S("Historique reel des evenements de la console.", "Real history of console events.", "Historial real de eventos de la consola."),
    S("Decouvrir et gerer les extensions.", "Discover and manage extensions.", "Descubrir y gestionar extensiones."),
    S("Acces web et contenus en ligne.", "Web access and online content.", "Acceso web y contenidos en linea."),
    S("Apprendre l'IA directement sur PS4.", "Learn AI directly on PS4.", "Aprender IA directamente en PS4."),
    S("Langue, cle API et securite.", "Language, API key and security.", "Idioma, clave API y seguridad."),
    S("BIENTOT", "SOON", "PRONTO"),
    S("PRET", "READY", "LISTO"),
    S("MENU PRINCIPAL", "MAIN MENU", "MENU PRINCIPAL"),
    S("Applications", "Applications", "Aplicaciones"),
    S("Le bureau Apollon : choisis une application.", "The Apollon desktop: choose an application.",
      "El escritorio Apollon: elige una aplicacion."),
    S("Bientot disponible : %s", "Coming soon: %s", "Proximamente: %s"),
    S("Options : fermer", "Options: close", "Opciones: cerrar"),
    S("Croix : ouvrir", "Cross: open", "Cruz: abrir"),
    // Reglages
    S("PARAMETRES SYSTEME", "SYSTEM SETTINGS", "AJUSTES DEL SISTEMA"),
    S("Reglages", "Settings", "Ajustes"),
    S("Personnalise Apollon et garde le controle de tes donnees.",
      "Personalize Apollon and stay in control of your data.",
      "Personaliza Apollon y controla tus datos."),
    S("LANGUE DE L'INTERFACE", "INTERFACE LANGUAGE", "IDIOMA DE LA INTERFAZ"),
    S("Applique immediatement et enregistre dans config.json.",
      "Applied immediately and saved to config.json.",
      "Se aplica al instante y se guarda en config.json."),
    S("Langue par defaut", "Default language", "Idioma por defecto"),
    S("English (US)", "English (US)", "English (US)"),
    S("Espanol (Espana)", "Espanol (Espana)", "Espanol (Espana)"),
    S("CLE API GROQ", "GROQ API KEY", "CLAVE API GROQ"),
    S("Cle enregistree (masquee)", "Key saved (masked)", "Clave guardada (oculta)"),
    S("Aucune cle enregistree", "No key saved", "Ninguna clave guardada"),
    S("Fichier : groq_key.txt - jamais affichee, jamais journalisee.",
      "File: groq_key.txt - never displayed, never logged.",
      "Archivo: groq_key.txt - nunca visible, nunca registrada."),
    S("Ajoute ta cle Groq pour te connecter a l'API.", "Add your Groq key to connect to the API.",
      "Anade tu clave Groq para conectar con la API."),
    S("Modifier la cle", "Change key", "Cambiar clave"),
    S("Supprimer la cle", "Delete key", "Eliminar clave"),
    S("Aucune cle a supprimer.", "No key to delete.", "No hay clave que eliminar."),
    S("Verification TLS active par defaut - cle jamais journalisee.",
      "TLS verification on by default - key never logged.",
      "Verificacion TLS activa por defecto - clave nunca registrada."),
    S("Haut/Bas : section - Gauche/Droite : langue - Croix : ouvrir",
      "Up/Down: section - Left/Right: language - Cross: open",
      "Arriba/Abajo: seccion - Izq/Der: idioma - Cruz: abrir"),
    S("Langue appliquee : %s", "Language applied: %s", "Idioma aplicado: %s"),
    S("Cle API enregistree (masquee).", "API key saved (masked).", "Clave API guardada (oculta)."),
    S("Cle API supprimee.", "API key deleted.", "Clave API eliminada."),
    S("Enregistrement impossible : %s", "Could not save: %s", "No se pudo guardar: %s"),
    S("Suppression impossible : %s", "Could not delete: %s", "No se pudo eliminar: %s"),
    S("Aucune cle a supprimer.", "No key to delete.", "No hay clave que eliminar."),
    S("Choisis ta langue ou remplace ta cle API. Je garde tout en securite.",
      "Pick your language or change your API key. I keep everything safe.",
      "Elige tu idioma o cambia tu clave API. Yo lo mantengo seguro."),
    // Editeur de cle
    S("SECURITE  /  GROQ CLOUD", "SECURITY  /  GROQ CLOUD", "SEGURIDAD  /  GROQ CLOUD"),
    S("Nouvelle cle API", "New API key", "Nueva clave API"),
    S("Saisis ta cle avec la manette ou un clavier USB. Elle reste masquee, puis ecrite dans groq_key.txt.",
      "Type your key with the controller or a USB keyboard. It stays masked, then written to groq_key.txt.",
      "Escribe tu clave con el mando o un teclado USB. Permanece oculta y se guarda en groq_key.txt."),
    S("Saisis ta cle Groq...", "Enter your Groq key...", "Escribe tu clave Groq..."),
    S("Cle masquee", "Masked key", "Clave oculta"),
    S("%d caracteres", "%d characters", "%d caracteres"),
    S("Limite de 512 caracteres atteinte.", "512 character limit reached.", "Limite de 512 caracteres alcanzado."),
    S("Saisis une cle API avant d'enregistrer.", "Enter an API key before saving.", "Escribe una clave API antes de guardar."),
    S("123", "123", "123"),
    S("ABC", "ABC", "ABC"),
    S("abc", "abc", "abc"),
    S("Effacer", "Delete", "Borrar"),
    S("Annuler", "Cancel", "Cancelar"),
    S("Enregistrer", "Save", "Guardar"),
    S("Croix : taper - Carre : effacer - Triangle : minuscules / majuscules / 123 - Options : enregistrer - Rond : annuler",
      "Cross: type - Square: delete - Triangle: lowercase / uppercase / 123 - Options: save - Circle: cancel",
      "Cruz: escribir - Cuadrado: borrar - Triangulo: minusculas / mayusculas / 123 - Opciones: guardar - Circulo: cancelar"),
    S("Clavier USB : tapez la cle, Entree enregistre, Echap annule, Retour arriere efface.",
      "USB keyboard: type the key, Enter saves, Escape cancels, Backspace deletes.",
      "Teclado USB: escribe la clave, Intro guarda, Esc cancela, Retroceso borra."),
    S("Tape avec Croix ou ton clavier USB. Carre efface. Options enregistre.",
      "Type with Cross or your USB keyboard. Square deletes. Options saves.",
      "Escribe con Cruz o tu teclado USB. Cuadrado borra. Opciones guarda."),
    // Confirmation
    S("Supprimer la cle API ?", "Delete the API key?", "Eliminar la clave API?"),
    S("La cle enregistree sera effacee de groq_key.txt. Cette action est definitive.",
      "The saved key will be erased from groq_key.txt. This cannot be undone.",
      "La clave guardada se borrara de groq_key.txt. Esta accion es definitiva."),
    S("Annuler", "Cancel", "Cancelar"),
    S("Supprimer", "Delete", "Eliminar"),
    S("Supprimer la cle ? Choisis Annuler si tu hesites.", "Delete the key? Choose Cancel if unsure.",
      "Eliminar la clave? Elige Cancelar si dudas."),
    // Activite
    S("CENTRE D'ACTIVITE", "ACTIVITY CENTER", "CENTRO DE ACTIVIDAD"),
    S("Activite", "Activity", "Actividad"),
    S("Les derniers evenements reels enregistres sur cette console.",
      "The latest real events recorded on this console.",
      "Los ultimos eventos reales registrados en esta consola."),
    S("Aucun evenement pour le moment.", "No events yet.", "Ningun evento por ahora."),
    S("%d evenements", "%d events", "%d eventos"),
    S("RESUME", "SUMMARY", "RESUMEN"),
    S("Evenements", "Events", "Eventos"),
    S("Tests HTTPS", "HTTPS tests", "Pruebas HTTPS"),
    S("Demarrages", "Boots", "Arranques"),
    S("Documents", "Documents", "Documentos"),
    S("Haut/Bas : faire defiler", "Up/Down: scroll", "Arriba/Abajo: desplazar"),
    S("Demarrage", "Boot", "Arranque"),
    S("Controle stockage", "Storage check", "Control de almacenamiento"),
    S("Test HTTPS", "HTTPS test", "Prueba HTTPS"),
    S("Cle API modifiee", "API key changed", "Clave API modificada"),
    S("Cle API supprimee", "API key deleted", "Clave API eliminada"),
    S("Langue modifiee", "Language changed", "Idioma modificado"),
    S("Evenement", "Event", "Evento"),
    S("Demarrage #%d - boot_id %s", "Boot #%d - boot ID %s", "Arranque #%d - boot ID %s"),
    S("%d/%d documents - aller-retour %s", "%d/%d documents - roundtrip %s", "%d/%d documentos - ida y vuelta %s"),
    S("HTTP %s - %s - %d ms", "HTTP %s - %s - %d ms", "HTTP %s - %s - %d ms"),
    S("%s - %s", "%s - %s", "%s - %s"),
    S("Cle API mise a jour (valeur masquee)", "API key updated (value masked)", "Clave API actualizada (valor oculto)"),
    S("Cle API supprimee", "API key deleted", "Clave API eliminada"),
    S("Langue : %s", "Language: %s", "Idioma: %s"),
    S("OK", "OK", "OK"),
    S("ECHEC", "FAILED", "FALLO"),
    S("Voici ce que j'ai vraiment vecu sur la console.", "Here is what I really lived on the console.",
      "Esto es lo que vivi de verdad en la consola."),
    // Systeme
    S("CONSOLE MANAGER", "CONSOLE MANAGER", "CONSOLE MANAGER"),
    S("Systeme", "System", "Sistema"),
    S("Diagnostics en direct du runtime Apollon.", "Live diagnostics from the Apollon runtime.",
      "Diagnosticos en vivo del runtime Apollon."),
    S("Version", "Version", "Version"),
    S("Runtime", "Runtime", "Runtime"),
    S("C++17 natif / OpenOrbis", "Native C++17 / OpenOrbis", "C++17 nativo / OpenOrbis"),
    S("Stockage", "Storage", "Almacenamiento"),
    S("Documents JSON", "JSON documents", "Documentos JSON"),
    S("%d/%d - aller-retour %s", "%d/%d - roundtrip %s", "%d/%d - ida y vuelta %s"),
    S("Demarrage", "Boot", "Arranque"),
    S("#%d - %s", "#%d - %s", "#%d - %s"),
    S("Manette", "Controller", "Mando"),
    S("detectee", "detected", "detectado"),
    S("absente", "missing", "ausente"),
    S("Boutons", "Buttons", "Botones"),
    S("Journal", "Log", "Registro"),
    S("Verification TLS", "TLS verification", "Verificacion TLS"),
    S("Active (defaut)", "Active (default)", "Activa (por defecto)"),
    S("Mode debug detecte", "Debug mode detected", "Modo debug detectado"),
    S("Cle API", "API key", "Clave API"),
    S("presente", "present", "presente"),
    S("absente", "missing", "ausente"),
    S("Images affichees", "Frames shown", "Imagenes mostradas"),
    S("Tests HTTPS", "HTTPS tests", "Pruebas HTTPS"),
    S(" (secours temporaire)", " (temporary fallback)", " (respaldo temporal)"),
    S("SECURITE & JOURNAL", "SECURITY & LOG", "SEGURIDAD Y REGISTRO"),
    S("Aucune cle API n'est ecrite dans les journaux ou les JSON.",
      "No API key is ever written to logs or JSON files.",
      "Ninguna clave API se escribe en registros o JSON."),
    S("Verification TLS par callback, sauf fichier insecure_tls_debug.txt.",
      "TLS callback verification, except insecure_tls_debug.txt.",
      "Verificacion TLS por callback, salvo insecure_tls_debug.txt."),
    S("Tous les diagnostics de ton systeme Apollon.", "All diagnostics from your Apollon system.",
      "Todos los diagnosticos de tu sistema Apollon."),
    // Attente
    S("Test HTTPS Groq en cours", "Groq HTTPS test in progress", "Prueba HTTPS Groq en curso"),
    S("Connexion a api.groq.com/openai/v1/models ...", "Connecting to api.groq.com/openai/v1/models ...",
      "Conectando a api.groq.com/openai/v1/models ..."),
    S("Attente de la reponse HTTPS (une seule requete a la fois).",
      "Waiting for the HTTPS response (one request at a time).",
      "Esperando la respuesta HTTPS (una sola peticion a la vez)."),
    S("Cle API : presente", "API key: present", "Clave API: presente"),
    S("Cle API : absente", "API key: missing", "Clave API: ausente"),
    S("Duree : %.1f s - delai reseau : %d s - garde ecran : %d s",
      "Elapsed: %.1f s - network timeout: %d s - screen guard: %d s",
      "Duracion: %.1f s - limite red: %d s - guarda pantalla: %d s"),
    S("Patientez : la barre continue tant que le fil HTTPS travaille.",
      "Please wait: the animation continues while the HTTPS thread works.",
      "Espera: la animacion continua mientras el hilo HTTPS trabaja."),
    S("Je verifie la connexion Groq... un instant !", "Checking the Groq connection... one moment!",
      "Comprobando la conexion Groq... un momento!"),
    S("Requete securisee en cours", "Secure request in progress", "Peticion segura en curso"),
    S("Temps ecoule", "Elapsed", "Tiempo"),
    S("Delai depasse (%d s) sans reponse du fil HTTPS.", "Timeout (%d s) with no response from the HTTPS thread.",
      "Tiempo agotado (%d s) sin respuesta del hilo HTTPS."),
    S("Test HTTPS en cours : attendez avant de quitter", "HTTPS test running: wait before quitting",
      "Prueba HTTPS en curso: espera antes de salir"),
    S("Test HTTPS deja en cours : patientez", "HTTPS test already running: please wait",
      "Prueba HTTPS ya en curso: espera"),
    S("Test HTTPS indisponible : stockage en erreur", "HTTPS test unavailable: storage error",
      "Prueba HTTPS no disponible: error de almacenamiento"),
    // Resultat
    S("DIAGNOSTIC RESEAU  /  GROQ CLOUD", "NETWORK DIAGNOSTIC  /  GROQ CLOUD", "DIAGNOSTICO DE RED  /  GROQ CLOUD"),
    S("Resultat du test HTTPS Groq", "Groq HTTPS test result", "Resultado de la prueba HTTPS Groq"),
    S("TLS", "TLS", "TLS"),
    S("HTTP", "HTTP", "HTTP"),
    S("Latence", "Latency", "Latencia"),
    S("Modeles", "Models", "Modelos"),
    S("Cle API", "API key", "Clave API"),
    S("Resultat", "Result", "Resultado"),
    S("OK (certificat verifie)", "OK (certificate verified)", "OK (certificado verificado)"),
    S("OK (non verifie)", "OK (not verified)", "OK (no verificado)"),
    S("ECHEC", "FAILED", "FALLO"),
    S("aucun", "none", "ninguno"),
    S("presente", "present", "presente"),
    S("absente", "missing", "ausente"),
    S("Connexion reussie", "Connection successful", "Conexion exitosa"),
    S("Cle API requise", "API key required", "Clave API requerida"),
    S("Cle API refusee", "API key rejected", "Clave API rechazada"),
    S("Erreur HTTP", "HTTP error", "Error HTTP"),
    S("Reponse invalide", "Invalid response", "Respuesta invalida"),
    S("Erreur reseau / TLS", "Network / TLS error", "Error de red / TLS"),
    S("Erreur interne", "Internal error", "Error interno"),
    S("MESSAGE", "MESSAGE", "MENSAJE"),
    S("Connexion reussie ! Tout est vert.", "Connection successful! Everything is green.",
      "Conexion exitosa! Todo esta en verde."),
    S("Aucune cle API : ajoute-la dans Reglages.", "No API key: add it in Settings.",
      "Sin clave API: anadela en Ajustes."),
    S("La cle API a ete refusee. Verifie-la dans Reglages.", "The API key was rejected. Check it in Settings.",
      "La clave API fue rechazada. Revisala en Ajustes."),
    S("Oups... regarde le diagnostic, on va reparer ca.", "Oops... check the diagnostic, we will fix it.",
      "Ups... mira el diagnostico, lo arreglaremos."),
    S("Croix : relancer le test HTTPS", "Cross: run the HTTPS test again", "Cruz: repetir la prueba HTTPS"),
    S("Rond : retour a l'accueil", "Circle: back to home", "Circulo: volver al inicio"),
    // Ajouts en fin de table (l'ordre doit suivre l'enum).
    S("Systeme", "System", "Sistema"),
    S("Langue non enregistree : %s", "Language not saved: %s", "Idioma no guardado: %s"),
    S("aucune", "none", "ninguna"),
    S("TLS DEBUG", "TLS DEBUG", "TLS DEBUG"),
    S("MODE DEBUG TLS", "TLS DEBUG MODE", "MODO DEBUG TLS"),
    S("libc++ PS4 - rendu logiciel 1080p", "libc++ PS4 - software rendering 1080p",
      "libc++ PS4 - renderizado por software 1080p"),
    // Accueil, clavier et assistant IA (0.53)
    S("Tester", "Test", "Probar"),
    S("Croix : tester la connexion Groq.", "Cross: test the Groq connection.", "Cruz: probar la conexion con Groq."),
    S("Espace", "Space", "Espacio"),
    S("ASSISTANT IA  /  GROQ CLOUD", "AI ASSISTANT  /  GROQ CLOUD", "ASISTENTE IA  /  GROQ CLOUD"),
    S("Assistant IA", "AI Assistant", "Asistente IA"),
    S("VOTRE MESSAGE", "YOUR MESSAGE", "TU MENSAJE"),
    S("Ecrivez votre message...", "Write your message...", "Escribe tu mensaje..."),
    S("Ecrivez a Orbi", "Write to Orbi", "Escribe a Orbi"),
    S("Tapez votre message avec le clavier virtuel ou un clavier USB, puis envoyez-le.",
      "Type your message with the virtual keyboard or a USB keyboard, then send it.",
      "Escribe tu mensaje con el teclado virtual o un teclado USB y luego envialo."),
    S("Envoyer", "Send", "Enviar"),
    S("Croix : taper - Carre : effacer - Triangle : mode - Options : envoyer - L1/R1 : defiler - Rond : retour",
      "Cross: type - Square: delete - Triangle: mode - Options: send - L1/R1: scroll - Circle: back",
      "Cruz: escribir - Cuadrado: borrar - Triangulo: modo - Opciones: enviar - L1/R1: desplazar - Circulo: volver"),
    S("Clavier USB : tapez votre message, Entree envoie, Echap retour, Retour arriere efface.",
      "USB keyboard: type your message, Enter sends, Escape goes back, Backspace deletes.",
      "Teclado USB: escribe tu mensaje, Intro envia, Esc vuelve, Retroceso borra."),
    S("CLAVIER VIRTUEL", "VIRTUAL KEYBOARD", "TECLADO VIRTUAL"),
    S("VOUS", "YOU", "TU"),
    S("ORBI", "ORBI", "ORBI"),
    S("ERREUR", "ERROR", "ERROR"),
    S("Orbi reflechit", "Orbi is thinking", "Orbi esta pensando"),
    S("Reponse en cours : patientez.", "Reply in progress: please wait.", "Respuesta en curso: espera."),
    S("Ecrivez un message avant d'envoyer.", "Write a message before sending.", "Escribe un mensaje antes de enviar."),
    S("Aucune cle API : ajoute-la dans Reglages.", "No API key: add it in Settings.", "Sin clave API: anadela en Ajustes."),
    S("Limite de 1000 caracteres atteinte.", "1000 character limit reached.", "Limite de 1000 caracteres alcanzado."),
    S("Reponse d'Orbi prete.", "Orbi's reply is ready.", "La respuesta de Orbi esta lista."),
    S("Reponse en cours : attendez avant de quitter.", "Reply in progress: wait before quitting.",
      "Respuesta en curso: espera antes de salir."),
    S("Stockage indisponible : l'assistant est desactive.", "Storage unavailable: the assistant is disabled.",
      "Almacenamiento no disponible: el asistente esta desactivado."),
    S("Aucune cle API. Ajoute-la dans Reglages.", "No API key. Add it in Settings.", "Sin clave API. Anadela en Ajustes."),
    S("La cle API a ete refusee. Verifie-la dans Reglages.", "The API key was rejected. Check it in Settings.",
      "La clave API fue rechazada. Revisala en Ajustes."),
    S("Reseau ou TLS : %s", "Network or TLS: %s", "Red o TLS: %s"),
    S("Le serveur a refuse la demande : %s", "The server refused the request: %s",
      "El servidor rechazo la solicitud: %s"),
    S("Reponse de l'IA illisible. Reessaie.", "AI response unreadable. Try again.",
      "Respuesta de la IA ilegible. Intenta de nuevo."),
    S("Delai depasse (%d s) sans reponse de l'IA.", "Timeout (%d s) with no AI response.",
      "Tiempo agotado (%d s) sin respuesta de la IA."),
    S("Tu es Orbi, l'assistant amical d'Apollon sur PS4. Reponds en francais, simplement, avec des phrases courtes et claires. "
      "Tu peux demander une action sur la PS4 avec une seule balise, seule sur la derniere ligne de ta reponse : "
      "[ACTION:CAPTURE] capture d'ecran, [ACTION:INFOS] infos de la console, [ACTION:NOTIF texte] notification PS4, "
      "[ACTION:MANETTE couleur] couleur de la manette (rouge, vert, bleu, jaune, violet, cyan, rose, blanc, orange), "
      "[ACTION:LANGUE fr|en|es] langue d'Apollon, [ACTION:LANCER CUSA00001] lancer une application, "
      "[ACTION:ACCUEIL] revenir au menu PS4, [ACTION:EXTINCTION] eteindre la PS4, [ACTION:REDEMARRAGE] redemarrer la PS4. "
      "L'utilisateur confirme chaque action dans l'application. Ne dis jamais qu'une action est deja faite. "
      "Demande l'identifiant (exemple CUSA00001) si tu ne le connais pas.",
      "You are Orbi, the friendly Apollon assistant on PS4. Answer in English, simply, with short clear sentences. "
      "You can request one action on the PS4 with a single tag, alone on the last line of your reply: "
      "[ACTION:CAPTURE] screenshot, [ACTION:INFOS] console info, [ACTION:NOTIF text] PS4 notification, "
      "[ACTION:MANETTE color] controller color (red, green, blue, yellow, purple, cyan, pink, white, orange), "
      "[ACTION:LANGUE fr|en|es] Apollon language, [ACTION:LANCER CUSA00001] launch an application, "
      "[ACTION:ACCUEIL] return to the PS4 menu, [ACTION:EXTINCTION] turn off the PS4, [ACTION:REDEMARRAGE] restart the PS4. "
      "The user confirms each action in the application. Never say an action is already done. "
      "Ask for the title ID (example CUSA00001) if you do not know it.",
      "Eres Orbi, el asistente amigable de Apollon en PS4. Responde en espanol, de forma sencilla y con frases cortas y claras. "
      "Puedes pedir una accion en la PS4 con una sola etiqueta, sola en la ultima linea de tu respuesta: "
      "[ACTION:CAPTURE] captura de pantalla, [ACTION:INFOS] informacion de la consola, [ACTION:NOTIF texto] notificacion PS4, "
      "[ACTION:MANETTE color] color del mando (rojo, verde, azul, amarillo, morado, cian, rosa, blanco, naranja), "
      "[ACTION:LANGUE fr|en|es] idioma de Apollon, [ACTION:LANCER CUSA00001] iniciar una aplicacion, "
      "[ACTION:ACCUEIL] volver al menu de la PS4, [ACTION:EXTINCTION] apagar la PS4, [ACTION:REDEMARRAGE] reiniciar la PS4. "
      "El usuario confirma cada accion en la aplicacion. Nunca digas que una accion ya esta hecha. "
      "Pide el identificador (ejemplo CUSA00001) si no lo conoces."),
    S("Reponse IA en cours : attendez avant de tester.", "AI reply in progress: wait before testing.",
      "Respuesta IA en curso: espera antes de probar."),
    // Actions PS4 de l'assistant (0.54)
    S("ACTION", "ACTION", "ACCION"),
    S("ORBI DEMANDE", "ORBI ASKS", "ORBI PIDE"),
    S("Executer", "Run", "Ejecutar"),
    S("Refuser", "Refuse", "Rechazar"),
    S("Clavier USB : Entree execute, Echap refuse.", "USB keyboard: Enter runs, Escape refuses.",
      "Teclado USB: Intro ejecuta, Esc rechaza."),
    S("Prendre une capture d'ecran", "Take a screenshot", "Hacer una captura de pantalla"),
    S("Lire les infos de la PS4", "Read the PS4 info", "Leer la informacion de la PS4"),
    S("Afficher la notification : %s", "Show the notification: %s", "Mostrar la notificacion: %s"),
    S("Couleur de la manette : %s", "Controller color: %s", "Color del mando: %s"),
    S("Changer la langue d'Apollon : %s", "Change the Apollon language: %s", "Cambiar el idioma de Apollon: %s"),
    S("Lancer l'application %s", "Launch the application %s", "Iniciar la aplicacion %s"),
    S("Fermer Apollon et revenir au menu PS4", "Close Apollon and return to the PS4 menu",
      "Cerrar Apollon y volver al menu de la PS4"),
    S("Eteindre la PS4", "Turn off the PS4", "Apagar la PS4"),
    S("Redemarrer la PS4", "Restart the PS4", "Reiniciar la PS4"),
    S("Apollon va se fermer.", "Apollon will close.", "Apollon se va a cerrar."),
    S("Apollon passe en arriere-plan.", "Apollon goes to the background.", "Apollon pasa a segundo plano."),
    S("La PS4 va s'eteindre.", "The PS4 will turn off.", "La PS4 se va a apagar."),
    S("La PS4 va redemarrer.", "The PS4 will restart.", "La PS4 se va a reiniciar."),
    S("%s : OK", "%s: OK", "%s: OK"),
    S("%s : echec - %s", "%s: failed - %s", "%s: fallo - %s"),
    S("Infos PS4 : %s", "PS4 info: %s", "Info PS4: %s"),
    S("Action refusee.", "Action refused.", "Accion rechazada."),
    S("Action demandee inconnue ou invalide : ignoree.", "Unknown or invalid requested action: ignored.",
      "Accion solicitada desconocida o invalida: ignorada."),
    S("raison inconnue", "unknown reason", "razon desconocida"),
};

#undef S

}  // namespace

const char* tr(Lang lang, Str id) {
    const int l = static_cast<int>(lang);
    const int i = static_cast<int>(id);
    if (i < 0 || i >= static_cast<int>(Str::Count)) {
        return "";
    }
    const char* s = kTable[i][(l >= 0 && l < 3) ? l : 0];
    return s != nullptr ? s : "";
}

const char* lang_code(Lang lang) {
    switch (lang) {
        case Lang::En:
            return "en";
        case Lang::Es:
            return "es";
        default:
            return "fr";
    }
}

Lang lang_from_code(const std::string& code) {
    if (code == "en") {
        return Lang::En;
    }
    if (code == "es") {
        return Lang::Es;
    }
    return Lang::Fr;
}

Lang lang_next(Lang lang, int direction) {
    int v = static_cast<int>(lang);
    v = (v + (direction >= 0 ? 1 : -1) + 3) % 3;
    return static_cast<Lang>(v);
}

const char* lang_native_name(Lang lang) {
    switch (lang) {
        case Lang::En:
            return "English";
        case Lang::Es:
            return "Español";
        default:
            return "Français";
    }
}

const char* lang_subtitle(Lang display, Lang target) {
    switch (target) {
        case Lang::En:
            return tr(display, Str::LangEnSub);
        case Lang::Es:
            return tr(display, Str::LangEsSub);
        default:
            return tr(display, Str::LangFrSub);
    }
}

const char* outcome_label(Lang lang, const std::string& outcome) {
    if (outcome == "ok") {
        return tr(lang, Str::OutOk);
    }
    if (outcome == "auth_required") {
        return tr(lang, Str::OutAuthRequired);
    }
    if (outcome == "auth_failed") {
        return tr(lang, Str::OutAuthFailed);
    }
    if (outcome == "http_error") {
        return tr(lang, Str::OutHttpError);
    }
    if (outcome == "invalid_response") {
        return tr(lang, Str::OutInvalid);
    }
    if (outcome == "network_error") {
        return tr(lang, Str::OutNetwork);
    }
    return tr(lang, Str::OutInternal);
}

const char* event_kind_label(Lang lang, const std::string& kind) {
    if (kind == "probe_boot") {
        return tr(lang, Str::EvtBoot);
    }
    if (kind == "probe_roundtrip") {
        return tr(lang, Str::EvtRoundtrip);
    }
    if (kind == "probe_https") {
        return tr(lang, Str::EvtHttps);
    }
    if (kind == "api_key_updated") {
        return tr(lang, Str::EvtKeyUpdated);
    }
    if (kind == "api_key_deleted") {
        return tr(lang, Str::EvtKeyDeleted);
    }
    if (kind == "language_changed") {
        return tr(lang, Str::EvtLang);
    }
    return tr(lang, Str::EvtOther);
}

}  // namespace apollon
