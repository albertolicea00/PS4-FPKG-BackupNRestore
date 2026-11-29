#include "i18n.h"

#include <array>
#include <cstddef>

namespace {
constexpr std::size_t LanguageCount = static_cast<std::size_t>(Language::Count);
constexpr std::size_t TextCount = static_cast<std::size_t>(TextId::Count);
using Row = std::array<const char*, TextCount>;

constexpr Row English = {
    "BACKUP & RESTORE", "CONTROLLER READY", "CONNECT A CONTROLLER", "OFFLINE",
    "OFFLINE BY DESIGN", "No accounts, remote catalog, or network requests", "SELECT", "BACK", "TOGGLE", "INFO", "SECTIONS",
    "Your packages,", "under control.", "One focused place to back up, restore,", "and install your local game packages.",
    "Interface preview", "Platform services are not connected yet.",
    "Backup", "Restore", "Package Installer", "Settings",
    "Copy installed FPKGs to USB. The original game stays untouched.", "Restore packages from a backup", "Browse and queue local PKGs", "Controller and display preferences",
    "MAIN MENU", "PREFERENCES", "PROJECT STATUS", "ON", "OFF", "PRESS X TO OPEN", "SELECT TO OPEN", "OPEN", "BACKUP IS DIFFERENT FROM A GAME DUMP", "A dump extracts game contents and may not be an installable PKG.",
    "HOME", "Backup. Restore. Install.", "Back up installed FPKGs", "Restore a game from USB", "Install a local PKG", "Make the interface yours",
    "PLATFORM ADAPTER PENDING", "PENDING",
    "No installed titles were found.", "Installed titles", "Installed-title scan complete", "Unable to access installed-title paths",
    "Installed-title discovery is available in the PS4 build", "Square marks titles. Backup copying is not connected yet.", "Version unavailable", "TYPE UNKNOWN", "FPKG",
    "RETAIL PKG", "PATCH", "selected", "USB status unavailable", "Total size unavailable", "The original game will not be modified.",
    "Connected USB backups and package metadata will appear here.", "The restore planner will order base game, update, and add-on packages.", "Package type and compatibility must come from metadata where available.",
    "A local USB PKG browser and package details will appear here.", "The installer will use the native service and its actual completion status.", "No network access is required or used by this application.",
    "CURRENT STATE", "Idle - no operation has been queued",
    "These interface preferences apply for this session.", "Show television safe-area guide", "Show controller button hints", "Cross confirms / Circle goes back", "Language",
    "The app does not connect to the internet.",
    "Controller guide", "D-Pad / left stick    Move focus", "Cross                  Select / confirm", "Circle                 Go back", "Square                 Toggle selected item", "Triangle               Show or close this guide", "L1 / R1                Move between sections"
};

constexpr Row Spanish = {
    "COPIA Y RESTAURACIÓN", "MANDO CONECTADO", "CONECTA UN MANDO", "SIN CONEXIÓN",
    "DISEÑADA SIN CONEXIÓN", "Sin cuentas, catálogo remoto ni conexiones de red", "SELECCIONAR", "VOLVER", "MARCAR", "AYUDA", "SECCIONES",
    "Tus paquetes,", "bajo control.", "Un solo lugar para respaldar, restaurar", "e instalar tus paquetes locales.",
    "Vista previa", "Los servicios de la consola aún no están conectados.",
    "Copia", "Restaurar", "Instalar PKG", "Ajustes",
    "Copia tus FPKG instalados a USB. El juego original queda intacto.", "Restaura paquetes desde una copia", "Busca y encola PKG locales", "Preferencias de mando y pantalla",
    "MENÚ PRINCIPAL", "PREFERENCIAS", "ESTADO DEL PROYECTO", "ACTIVADO", "DESACTIVADO", "PULSA X PARA ABRIR", "SELECCIONA PARA ABRIR", "ABRIR", "COPIAR NO ES LO MISMO QUE VOLCAR", "Un volcado extrae contenido y puede no ser un PKG instalable.",
    "INICIO", "Copiar. Restaurar. Instalar.", "Respaldar FPKG instalados", "Restaurar un juego desde USB", "Instalar un PKG local", "Personaliza la interfaz",
    "ADAPTADOR PENDIENTE", "PENDIENTE",
    "No se encontraron juegos instalados.", "Juegos instalados", "Búsqueda de juegos completada", "No se pudo acceder a las rutas de juegos",
    "La detección de juegos funciona en la versión PS4", "Cuadrado marca juegos. La copia aún no está conectada.", "Versión no disponible", "TIPO DESCONOCIDO", "FPKG",
    "PKG OFICIAL", "ACTUALIZACIÓN", "seleccionados", "Estado del USB no disponible", "Tamaño total no disponible", "El juego original no se modificará.",
    "Aquí aparecerán copias USB y sus metadatos.", "La restauración ordenará juego base, actualización y DLC.", "El tipo y la compatibilidad se obtendrán de metadatos cuando sea posible.",
    "Aquí aparecerá el explorador local de PKG.", "La instalación usará el servicio nativo y su estado real.", "La aplicación no necesita ni usa conexión a internet.",
    "ESTADO ACTUAL", "Inactivo: no hay operaciones en cola",
    "Estos ajustes de interfaz solo duran esta sesión.", "Mostrar zona segura para TV", "Mostrar ayudas del mando", "X confirma / Círculo vuelve", "Idioma",
    "La aplicación no se conecta a internet.",
    "Guía del mando", "Cruceta / stick    Mover selección", "X                  Seleccionar / confirmar", "Círculo            Volver", "Cuadrado           Marcar elemento", "Triángulo          Abrir o cerrar esta guía", "L1 / R1            Cambiar de sección"
};

constexpr Row Portuguese = {
    "CÓPIA E RESTAURAÇÃO", "CONTROLE CONECTADO", "CONECTE UM CONTROLE", "OFFLINE",
    "FEITO PARA USO OFFLINE", "Sem contas, catálogo remoto ou conexões de rede", "SELECIONAR", "VOLTAR", "MARCAR", "AJUDA", "SEÇÕES",
    "Seus pacotes,", "sob controle.", "Um só lugar para copiar, restaurar", "e instalar seus pacotes locais.",
    "Prévia da interface", "Os serviços do console ainda não estão conectados.",
    "Cópia", "Restaurar", "Instalar PKG", "Configurações",
    "Copie os FPKGs instalados para USB. O jogo original fica intacto.", "Restaurar pacotes de um backup", "Procurar e enfileirar PKGs locais", "Preferências de controle e tela",
    "MENU PRINCIPAL", "PREFERÊNCIAS", "STATUS DO PROJETO", "ATIVADO", "DESATIVADO", "PRESSIONE X PARA ABRIR", "SELECIONE PARA ABRIR", "ABRIR", "CÓPIA É DIFERENTE DE DUMP", "Um dump extrai conteúdo e pode não ser um PKG instalável.",
    "INÍCIO", "Copiar. Restaurar. Instalar.", "Copiar FPKGs instalados", "Restaurar jogo do USB", "Instalar PKG local", "Personalize a interface",
    "ADAPTADOR PENDENTE", "PENDENTE",
    "Nenhum jogo instalado foi encontrado.", "Jogos instalados", "Busca de jogos concluída", "Não foi possível acessar as pastas de jogos",
    "A detecção de jogos está disponível na versão PS4", "Quadrado marca jogos. A cópia ainda não está conectada.", "Versão indisponível", "TIPO DESCONHECIDO", "FPKG",
    "PKG OFICIAL", "ATUALIZAÇÃO", "selecionados", "Status do USB indisponível", "Tamanho total indisponível", "O jogo original não será modificado.",
    "Backups USB e metadados aparecerão aqui.", "A restauração ordenará jogo base, atualização e DLC.", "Tipo e compatibilidade virão dos metadados quando possível.",
    "O navegador local de PKGs aparecerá aqui.", "A instalação usará o serviço nativo e o status real.", "O aplicativo não precisa nem usa conexão com a internet.",
    "ESTADO ATUAL", "Inativo: nenhuma operação na fila",
    "Estas preferências valem apenas nesta sessão.", "Mostrar área segura da TV", "Mostrar dicas do controle", "X confirma / Círculo volta", "Idioma",
    "O aplicativo não se conecta à internet.",
    "Guia do controle", "Setas / analógico    Mover seleção", "X                  Selecionar / confirmar", "Círculo            Voltar", "Quadrado           Marcar item", "Triângulo          Abrir ou fechar o guia", "L1 / R1            Mudar de seção"
};

constexpr Row French = {
    "SAUVEGARDE ET RESTAURATION", "MANETTE CONNECTÉE", "CONNECTEZ UNE MANETTE", "HORS LIGNE",
    "CONÇU POUR LE HORS LIGNE", "Sans compte, catalogue distant ni connexion réseau", "CHOISIR", "RETOUR", "MARQUER", "AIDE", "SECTIONS",
    "Vos paquets,", "sous contrôle.", "Un seul endroit pour sauvegarder, restaurer", "et installer vos paquets locaux.",
    "Aperçu de l’interface", "Les services de la console ne sont pas encore connectés.",
    "Sauvegarde", "Restaurer", "Installer un PKG", "Paramètres",
    "Copiez les FPKG installés sur USB. Le jeu original reste intact.", "Restaurer des paquets sauvegardés", "Parcourir et mettre en file les PKG", "Préférences de manette et d’écran",
    "MENU PRINCIPAL", "PRÉFÉRENCES", "ÉTAT DU PROJET", "ACTIVÉ", "DÉSACTIVÉ", "APPUYEZ SUR X POUR OUVRIR", "CHOISIR POUR OUVRIR", "OUVRIR", "SAUVEGARDE ≠ DUMP DE JEU", "Un dump extrait le contenu et n’est pas forcément un PKG installable.",
    "ACCUEIL", "Sauvegarder. Restaurer. Installer.", "Sauvegarder les FPKG installés", "Restaurer un jeu depuis USB", "Installer un PKG local", "Personnaliser l’interface",
    "ADAPTATEUR EN ATTENTE", "EN ATTENTE",
    "Aucun jeu installé trouvé.", "Jeux installés", "Recherche des jeux terminée", "Impossible d’accéder aux dossiers des jeux",
    "La détection est disponible dans la version PS4", "Carré marque les jeux. La copie n’est pas encore connectée.", "Version indisponible", "TYPE INCONNU", "FPKG",
    "PKG OFFICIEL", "MISE À JOUR", "sélectionnés", "État USB indisponible", "Taille totale indisponible", "Le jeu original ne sera pas modifié.",
    "Les sauvegardes USB et leurs métadonnées apparaîtront ici.", "La restauration classera jeu de base, mise à jour et DLC.", "Le type et la compatibilité viendront des métadonnées si possible.",
    "Le navigateur local de PKG apparaîtra ici.", "L’installation utilisera le service natif et son état réel.", "L’application n’a pas besoin d’internet et ne s’y connecte pas.",
    "ÉTAT ACTUEL", "Inactif : aucune opération en attente",
    "Ces préférences ne durent que pendant cette session.", "Afficher la zone de sécurité TV", "Afficher les aides de manette", "X confirme / Cercle revient", "Langue",
    "L’application ne se connecte pas à internet.",
    "Guide de la manette", "Croix directionnelle / stick    Déplacer", "X                  Choisir / confirmer", "Cercle             Retour", "Carré              Marquer l’élément", "Triangle           Ouvrir ou fermer le guide", "L1 / R1            Changer de section"
};

constexpr Row German = {
    "SICHERN UND WIEDERHERSTELLEN", "CONTROLLER VERBUNDEN", "CONTROLLER VERBINDEN", "OFFLINE",
    "FÜR OFFLINE-NUTZUNG", "Keine Konten, Online-Kataloge oder Netzwerkverbindungen", "AUSWÄHLEN", "ZURÜCK", "MARKIEREN", "HILFE", "BEREICHE",
    "Deine Pakete,", "unter Kontrolle.", "Ein Ort zum Sichern und Wiederherstellen", "und Installieren lokaler Pakete.",
    "Oberflächenvorschau", "Konsolendienste sind noch nicht verbunden.",
    "Sichern", "Wiederherstellen", "PKG installieren", "Einstellungen",
    "Installierte FPKGs auf USB sichern. Das Original bleibt unverändert.", "Pakete aus einer Sicherung wiederherstellen", "Lokale PKGs durchsuchen und einreihen", "Controller- und Anzeigeoptionen",
    "HAUPTMENÜ", "EINSTELLUNGEN", "PROJEKTSTATUS", "EIN", "AUS", "X ZUM ÖFFNEN DRÜCKEN", "ZUM ÖFFNEN WÄHLEN", "ÖFFNEN", "SICHERUNG IST KEIN GAME-DUMP", "Ein Dump extrahiert Inhalte und ist nicht zwingend ein installierbares PKG.",
    "START", "Sichern. Wiederherstellen. Installieren.", "Installierte FPKGs sichern", "Spiel von USB wiederherstellen", "Lokales PKG installieren", "Oberfläche anpassen",
    "PLATTFORMADAPTER AUSSTEHEND", "OFFEN",
    "Keine installierten Spiele gefunden.", "Installierte Spiele", "Suche nach Spielen abgeschlossen", "Spielpfade sind nicht erreichbar",
    "Spieleerkennung gibt es im PS4-Build", "Quadrat markiert Spiele. Kopieren ist noch nicht verfügbar.", "Version nicht verfügbar", "TYP UNBEKANNT", "FPKG",
    "OFFIZIELLES PKG", "UPDATE", "ausgewählt", "USB-Status nicht verfügbar", "Gesamtgröße nicht verfügbar", "Das Originalspiel wird nicht geändert.",
    "USB-Sicherungen und Paketinfos erscheinen hier.", "Wiederherstellung ordnet Basis, Update und DLC.", "Typ und Kompatibilität kommen wenn möglich aus Metadaten.",
    "Ein lokaler PKG-Browser erscheint hier.", "Die Installation nutzt den nativen Dienst und den echten Status.", "Die App benötigt kein Internet und verbindet sich nicht damit.",
    "AKTUELLER STATUS", "Inaktiv - keine Aufgabe in der Warteschlange",
    "Diese Einstellungen gelten nur für diese Sitzung.", "TV-Sicherheitsbereich anzeigen", "Controller-Hinweise anzeigen", "X bestätigt / Kreis zurück", "Sprache",
    "Die App verbindet sich nicht mit dem Internet.",
    "Controllerhilfe", "Steuerkreuz / Stick    Fokus bewegen", "X                  Auswählen / bestätigen", "Kreis              Zurück", "Quadrat            Element markieren", "Dreieck            Hilfe öffnen oder schließen", "L1 / R1            Bereich wechseln"
};

constexpr Row Italian = {
    "BACKUP E RIPRISTINO", "CONTROLLER CONNESSO", "COLLEGA UN CONTROLLER", "OFFLINE",
    "PROGETTATA PER L’USO OFFLINE", "Senza account, cataloghi remoti o connessioni di rete", "SELEZIONA", "INDIETRO", "CONTRASSEGNA", "AIUTO", "SEZIONI",
    "I tuoi pacchetti,", "sotto controllo.", "Un solo posto per salvare e ripristinare", "e installare pacchetti locali.",
    "Anteprima interfaccia", "I servizi della console non sono ancora collegati.",
    "Backup", "Ripristina", "Installa PKG", "Impostazioni",
    "Copia gli FPKG installati su USB. Il gioco originale resta intatto.", "Ripristina pacchetti da un backup", "Sfoglia e accoda PKG locali", "Preferenze controller e schermo",
    "MENU PRINCIPALE", "PREFERENZE", "STATO DEL PROGETTO", "ATTIVO", "DISATTIVATO", "PREMI X PER APRIRE", "SELEZIONA PER APRIRE", "APRI", "BACKUP E DUMP SONO DIVERSI", "Un dump estrae contenuti e potrebbe non essere un PKG installabile.",
    "HOME", "Backup. Ripristina. Installa.", "Salva FPKG installati", "Ripristina un gioco da USB", "Installa un PKG locale", "Personalizza l’interfaccia",
    "ADATTATORE IN ATTESA", "IN ATTESA",
    "Nessun gioco installato trovato.", "Giochi installati", "Ricerca giochi completata", "Impossibile accedere ai percorsi dei giochi",
    "La scansione giochi è disponibile nella versione PS4", "Quadrato contrassegna i giochi. La copia non è ancora collegata.", "Versione non disponibile", "TIPO SCONOSCIUTO", "FPKG",
    "PKG UFFICIALE", "AGGIORNAMENTO", "selezionati", "Stato USB non disponibile", "Dimensione totale non disponibile", "Il gioco originale non verrà modificato.",
    "Backup USB e metadati appariranno qui.", "Il ripristino ordinerà gioco base, aggiornamento e DLC.", "Tipo e compatibilità verranno dai metadati quando possibile.",
    "Qui apparirà il browser locale dei PKG.", "L’installazione userà il servizio nativo e il suo stato reale.", "L’app non richiede né usa la connessione Internet.",
    "STATO ATTUALE", "Inattivo: nessuna operazione in coda",
    "Queste preferenze valgono solo per questa sessione.", "Mostra area sicura TV", "Mostra suggerimenti controller", "X conferma / Cerchio torna indietro", "Lingua",
    "L’app non si connette a Internet.",
    "Guida controller", "Croce direzionale / stick    Muovi selezione", "X                  Seleziona / conferma", "Cerchio            Indietro", "Quadrato           Contrassegna elemento", "Triangolo          Apri o chiudi la guida", "L1 / R1            Cambia sezione"
};

constexpr Row Rows[] = {English, Spanish, Portuguese, French, German, Italian};
constexpr const char* LanguageNames[] = {"English", "Español", "Português", "Français", "Deutsch", "Italiano"};

constexpr bool allRowsComplete() {
    for (const auto& row : Rows)
        for (const auto* value : row)
            if (!value) return false;
    return true;
}
static_assert(allRowsComplete(), "Every interface string must exist in every language.");
}

const char* tr(Language language, TextId id) {
    const auto lang = static_cast<std::size_t>(language);
    const auto text = static_cast<std::size_t>(id);
    if (lang >= LanguageCount || text >= TextCount) return "";
    return Rows[lang][text];
}

const char* languageName(Language language) {
    const auto index = static_cast<std::size_t>(language);
    return index < LanguageCount ? LanguageNames[index] : LanguageNames[0];
}
