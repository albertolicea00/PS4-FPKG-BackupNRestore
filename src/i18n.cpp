#include "i18n.h"

#include <array>
#include <cstddef>

namespace {
constexpr std::size_t LanguageCount = static_cast<std::size_t>(Language::Count);
constexpr std::size_t TextCount = static_cast<std::size_t>(TextId::Count);

struct Entry {
    TextId id;
    const char* text[LanguageCount]; // English, Spanish, Portuguese, French, German, Italian
};

// One row per string, in TextId order. English is the default language.
constexpr Entry Entries[] = {
    // Shell
    {TextId::ControllerReady, {"Controller ready", "Mando listo", "Controle pronto", "Manette prête", "Controller bereit", "Controller pronto"}},
    {TextId::ConnectController, {"Connect a controller", "Conecta un mando", "Conecte um controle", "Connectez une manette", "Controller verbinden", "Collega un controller"}},
    {TextId::Offline, {"Offline", "Sin conexión", "Offline", "Hors ligne", "Offline", "Offline"}},
    {TextId::Select, {"Select", "Seleccionar", "Selecionar", "Choisir", "Auswählen", "Seleziona"}},
    {TextId::Back, {"Back", "Atrás", "Voltar", "Retour", "Zurück", "Indietro"}},
    {TextId::Toggle, {"Mark", "Marcar", "Marcar", "Marquer", "Markieren", "Contrassegna"}},
    {TextId::Options, {"Options", "Opciones", "Opções", "Options", "Optionen", "Opzioni"}},
    {TextId::CopyToUsb, {"Copy to USB", "Copiar a USB", "Copiar para USB", "Copier sur USB", "Auf USB kopieren", "Copia su USB"}},
    {TextId::RestoreAction, {"Restore game", "Restaurar juego", "Restaurar jogo", "Restaurer le jeu", "Spiel wiederherstellen", "Ripristina gioco"}},
    {TextId::InstallAction, {"Install", "Instalar", "Instalar", "Installer", "Installieren", "Installa"}},
    {TextId::OpenAction, {"Open", "Abrir", "Abrir", "Ouvrir", "Öffnen", "Apri"}},
    {TextId::BackupLabel, {"Backup", "Backup", "Backup", "Sauvegarde", "Sichern", "Backup"}},
    {TextId::RestoreLabel, {"Restore", "Restore", "Restaurar", "Restaurer", "Wiederherstellen", "Ripristina"}},
    {TextId::InstallerLabel, {"Install PKG", "Instalar PKG", "Instalar PKG", "Installer un PKG", "PKG installieren", "Installa PKG"}},
    {TextId::SettingsLabel, {"Settings", "Ajustes", "Configurações", "Paramètres", "Einstellungen", "Impostazioni"}},
    {TextId::BackupDesc, {"Copy your installed FPKGs to USB. The original game is not modified.", "Copia tus FPKG instalados a un USB. El juego original no se modifica.", "Copie seus FPKGs instalados para USB. O jogo original não é modificado.", "Copiez vos FPKG installés sur USB. Le jeu original n’est pas modifié.", "Installierte FPKGs auf USB kopieren. Das Originalspiel bleibt unverändert.", "Copia gli FPKG installati su USB. Il gioco originale non viene modificato."}},
    {TextId::RestoreDesc, {"Reinstall a backed-up game: base, update, then add-ons.", "Reinstala un juego respaldado: base, actualización y DLC.", "Reinstale um jogo salvo: base, atualização e DLC.", "Réinstallez un jeu sauvegardé : base, mise à jour, puis DLC.", "Gesichertes Spiel neu installieren: Basis, Update, dann DLC.", "Reinstalla un gioco salvato: base, aggiornamento e DLC."}},
    {TextId::InstallerDesc, {"Browse USB storage and install PKG files one by one or as a queue.", "Explora el USB e instala archivos PKG sueltos o en cola.", "Navegue no USB e instale PKGs avulsos ou em fila.", "Parcourez l’USB et installez des PKG un par un ou en file.", "USB durchsuchen und PKGs einzeln oder als Warteschlange installieren.", "Sfoglia l’USB e installa PKG singoli o in coda."}},
    {TextId::SettingsDesc, {"Language, controller, display and backup destination.", "Idioma, mando, pantalla y destino de las copias.", "Idioma, controle, tela e destino dos backups.", "Langue, manette, affichage et destination des sauvegardes.", "Sprache, Controller, Anzeige und Sicherungsziel.", "Lingua, controller, schermo e destinazione dei backup."}},
    {TextId::OpenSection, {"Start", "Iniciar", "Iniciar", "Commencer", "Starten", "Inizia"}},
    {TextId::Info, {"Information", "Información", "Informações", "Informations", "Informationen", "Informazioni"}},
    {TextId::InfoScrollHint, {"Up/Down scroll · Left/Right page · L1/R1 other section", "Arriba/Abajo desplazar · Izquierda/Derecha página · L1/R1 otra sección", "Cima/Baixo rolar · Esquerda/Direita página · L1/R1 outra seção", "Haut/Bas défiler · Gauche/Droite page · L1/R1 autre section", "Hoch/Runter scrollen · Links/Rechts Seite · L1/R1 anderer Bereich", "Su/Giù scorri · Sinistra/Destra pagina · L1/R1 altra sezione"}},
    {TextId::PageHomeTitle, {"Backup. Restore. Install.", "Backup. Restore. Instalar.", "Backup. Restaurar. Instalar.", "Sauvegarder. Restaurer. Installer.", "Sichern. Wiederherstellen. Installieren.", "Backup. Ripristina. Installa."}},
    {TextId::PageBackupTitle, {"Back up installed games", "Backup de juegos instalados", "Backup de jogos instalados", "Sauvegarder les jeux installés", "Installierte Spiele sichern", "Backup dei giochi installati"}},
    {TextId::PageRestoreTitle, {"Restore a game from USB", "Restaurar un juego desde USB", "Restaurar um jogo do USB", "Restaurer un jeu depuis l’USB", "Spiel von USB wiederherstellen", "Ripristina un gioco da USB"}},
    {TextId::PageInstallerTitle, {"Install packages", "Instalar paquetes", "Instalar pacotes", "Installer des paquets", "Pakete installieren", "Installa pacchetti"}},
    {TextId::PageSettingsTitle, {"Settings", "Ajustes", "Configurações", "Paramètres", "Einstellungen", "Impostazioni"}},
    {TextId::UsbFreeHeader, {"USB: {0} free", "USB: {0} libres", "USB: {0} livres", "USB : {0} libres", "USB: {0} frei", "USB: {0} liberi"}},
    {TextId::NoUsbHeader, {"No USB", "Sin USB", "Sem USB", "Pas d’USB", "Kein USB", "Nessuna USB"}},

    // Backup page
    {TextId::BackupNoTitles, {"No installed titles were found.", "No se encontraron juegos instalados.", "Nenhum jogo instalado foi encontrado.", "Aucun jeu installé trouvé.", "Keine installierten Spiele gefunden.", "Nessun gioco installato trovato."}},
    {TextId::ScanningGames, {"Looking for installed games…", "Buscando juegos instalados…", "Procurando jogos instalados…", "Recherche des jeux installés…", "Installierte Spiele werden gesucht…", "Ricerca dei giochi installati…"}},
    {TextId::BackupInstalledTitles,{"Installed games", "Juegos instalados", "Jogos instalados", "Jeux installés", "Installierte Spiele", "Giochi installati"}},
    {TextId::CatalogScanComplete, {"Installed-title scan complete", "Búsqueda de juegos completada", "Busca de jogos concluída", "Recherche des jeux terminée", "Suche nach Spielen abgeschlossen", "Ricerca giochi completata"}},
    {TextId::CatalogAccessFail, {"Unable to read the installed-game folders", "No se pudo leer las carpetas de juegos", "Não foi possível ler as pastas de jogos", "Impossible de lire les dossiers des jeux", "Spieleordner können nicht gelesen werden", "Impossibile leggere le cartelle dei giochi"}},
    {TextId::JailbreakFailed, {"Console access unavailable: {0}", "Acceso a la consola no disponible: {0}", "Acesso ao console indisponível: {0}", "Accès à la console indisponible : {0}", "Konsolenzugriff nicht verfügbar: {0}", "Accesso alla console non disponibile: {0}"}},
    {TextId::VersionUnavailable, {"Version n/a", "Versión n/d", "Versão n/d", "Version n/d", "Version n/v", "Versione n/d"}},
    {TextId::TypeUnknown, {"TYPE ?", "TIPO ?", "TIPO ?", "TYPE ?", "TYP ?", "TIPO ?"}},
    {TextId::FpkgType, {"FPKG", "FPKG", "FPKG", "FPKG", "FPKG", "FPKG"}},
    {TextId::RetailPkg, {"RETAIL", "RETAIL", "RETAIL", "RETAIL", "RETAIL", "RETAIL"}},
    {TextId::Patch, {"UPDATE", "ACTUALIZACIÓN", "ATUALIZAÇÃO", "MISE À JOUR", "UPDATE", "AGGIORNAMENTO"}},
    {TextId::DlcCount, {"{0} DLC", "{0} DLC", "{0} DLC", "{0} DLC", "{0} DLC", "{0} DLC"}},
    {TextId::SelectedWord, {"selected", "seleccionados", "selecionados", "sélectionnés", "ausgewählt", "selezionati"}},
    {TextId::TotalSizeFmt, {"Total {0}", "Total {0}", "Total {0}", "Total {0}", "Gesamt {0}", "Totale {0}"}},
    {TextId::NothingSelected, {"Mark games with Square", "Marca juegos con Cuadrado", "Marque jogos com Quadrado", "Marquez des jeux avec Carré", "Spiele mit Quadrat markieren", "Contrassegna i giochi con Quadrato"}},
    {TextId::DestinationFmt, {"Destination: USB {0} · {1} free", "Destino: USB {0} · {1} libres", "Destino: USB {0} · {1} livres", "Destination : USB {0} · {1} libres", "Ziel: USB {0} · {1} frei", "Destinazione: USB {0} · {1} liberi"}},
    {TextId::NoDestination, {"No writable USB storage connected", "No hay un USB con escritura conectado", "Nenhum USB gravável conectado", "Aucun stockage USB inscriptible connecté", "Kein beschreibbarer USB-Speicher verbunden", "Nessuna memoria USB scrivibile collegata"}},
    {TextId::OriginalUntouched, {"The original game is not modified", "El juego original no se modifica", "O jogo original não é modificado", "Le jeu original n’est pas modifié", "Das Originalspiel bleibt unverändert", "Il gioco originale non viene modificato"}},
    {TextId::BackupVsDump, {"A backup copies the installed PKG files. A dump is different.", "Un backup copia los PKG instalados. Un volcado es distinto.", "Um backup copia os PKGs instalados. Um dump é diferente.", "Une sauvegarde copie les PKG installés. Un dump est différent.", "Eine Sicherung kopiert die PKG-Dateien. Ein Dump ist etwas anderes.", "Un backup copia i PKG installati. Un dump è diverso."}},
    {TextId::DumpNote, {"A dump extracts the game's files. It is not an installable PKG.", "Un volcado extrae los archivos del juego. No es un PKG instalable.", "Um dump extrai os arquivos do jogo. Não é um PKG instalável.", "Un dump extrait les fichiers du jeu. Ce n’est pas un PKG installable.", "Ein Dump extrahiert die Spieldateien. Er ist kein installierbares PKG.", "Un dump estrae i file del gioco. Non è un PKG installabile."}},

    // Restore page
    {TextId::RestoreNoBackups, {"No backups were found on USB storage.", "No se encontraron copias en el USB.", "Nenhum backup encontrado no USB.", "Aucune sauvegarde trouvée sur l’USB.", "Keine Sicherungen auf dem USB-Speicher gefunden.", "Nessun backup trovato sull’USB."}},
    {TextId::RestoreFoundFmt, {"{0} games found", "{0} juegos encontrados", "{0} jogos encontrados", "{0} jeux trouvés", "{0} Spiele gefunden", "{0} giochi trovati"}},
    {TextId::RestorePlanTitle, {"Install order", "Orden de instalación", "Ordem de instalação", "Ordre d’installation", "Installationsreihenfolge", "Ordine di installazione"}},
    {TextId::RestoreNoBase, {"No base game in this backup", "Esta copia no tiene juego base", "Este backup não tem jogo base", "Pas de jeu de base dans cette sauvegarde", "Kein Basisspiel in dieser Sicherung", "Nessun gioco base in questo backup"}},
    {TextId::NoteOlderPatch, {"Not installed (older update): {0}", "No se instala (actualización anterior): {0}", "Não instalado (atualização antiga): {0}", "Non installé (ancienne mise à jour) : {0}", "Nicht installiert (älteres Update): {0}", "Non installato (aggiornamento precedente): {0}"}},
    {TextId::NoteNotPartOfGame, {"Not installed (not a game package): {0}", "No se instala (no es paquete de juego): {0}", "Não instalado (não é pacote de jogo): {0}", "Non installé (pas un paquet de jeu) : {0}", "Nicht installiert (kein Spielpaket): {0}", "Non installato (non è un pacchetto di gioco): {0}"}},
    {TextId::NoteUnreadable, {"Unreadable package: {0}", "Paquete ilegible: {0}", "Pacote ilegível: {0}", "Paquet illisible : {0}", "Paket nicht lesbar: {0}", "Pacchetto illeggibile: {0}"}},
    {TextId::NoteDuplicateBase, {"Not installed (older base): {0}", "No se instala (base anterior): {0}", "Não instalado (base antiga): {0}", "Non installé (ancienne base) : {0}", "Nicht installiert (ältere Basis): {0}", "Non installato (base precedente): {0}"}},
    {TextId::RestoreConnectUsb, {"Connect the USB storage that holds your backups.", "Conecta el USB que contiene tus copias.", "Conecte o USB que contém seus backups.", "Branchez l’USB qui contient vos sauvegardes.", "Schließe den USB-Speicher mit deinen Sicherungen an.", "Collega l’USB che contiene i tuoi backup."}},

    // Installer page
    {TextId::InstallerDevices, {"USB storage", "Almacenamiento USB", "Armazenamento USB", "Stockage USB", "USB-Speicher", "Memoria USB"}},
    {TextId::InstallerNoUsb, {"Connect USB storage to browse packages.", "Conecta un USB para explorar paquetes.", "Conecte um USB para navegar nos pacotes.", "Branchez un stockage USB pour parcourir les paquets.", "Schließe USB-Speicher an, um Pakete zu durchsuchen.", "Collega una memoria USB per sfogliare i pacchetti."}},
    {TextId::InstallerEmpty, {"No PKG files or folders here.", "No hay archivos PKG ni carpetas aquí.", "Nenhum PKG ou pasta aqui.", "Aucun PKG ni dossier ici.", "Hier gibt es keine PKGs oder Ordner.", "Nessun PKG o cartella qui."}},
    {TextId::ParentFolder, {".. (up one folder)", ".. (subir una carpeta)", ".. (pasta acima)", ".. (dossier parent)", ".. (Ordner nach oben)", ".. (cartella superiore)"}},
    {TextId::MetaTitle, {"Title", "Título", "Título", "Titre", "Titel", "Titolo"}},
    {TextId::MetaTitleId, {"Title ID", "Title ID", "Title ID", "Title ID", "Title ID", "Title ID"}},
    {TextId::MetaType, {"Type", "Tipo", "Tipo", "Type", "Typ", "Tipo"}},
    {TextId::MetaVersion, {"Version", "Versión", "Versão", "Version", "Version", "Versione"}},
    {TextId::MetaSize, {"Size", "Tamaño", "Tamanho", "Taille", "Größe", "Dimensione"}},
    {TextId::MetaContentId, {"Content ID", "Content ID", "Content ID", "Content ID", "Content ID", "Content ID"}},
    {TextId::MetaPackage, {"Package", "Paquete", "Pacote", "Paquet", "Paket", "Pacchetto"}},
    {TextId::MetaUnreadable, {"This file is not a readable PS4 package.", "Este archivo no es un paquete PS4 legible.", "Este arquivo não é um pacote PS4 legível.", "Ce fichier n’est pas un paquet PS4 lisible.", "Diese Datei ist kein lesbares PS4-Paket.", "Questo file non è un pacchetto PS4 leggibile."}},
    {TextId::SelectedPkgFmt, {"{0} packages selected · {1}", "{0} paquetes seleccionados · {1}", "{0} pacotes selecionados · {1}", "{0} paquets sélectionnés · {1}", "{0} Pakete ausgewählt · {1}", "{0} pacchetti selezionati · {1}"}},

    // Menus
    {TextId::MenuTitle, {"Options", "Opciones", "Opções", "Options", "Optionen", "Opzioni"}},
    {TextId::MenuBackupSelected, {"Back up marked games", "Copiar juegos marcados", "Copiar jogos marcados", "Sauvegarder les jeux marqués", "Markierte Spiele sichern", "Backup dei giochi contrassegnati"}},
    {TextId::MenuBackupFocused, {"Back up this game", "Copiar este juego", "Copiar este jogo", "Sauvegarder ce jeu", "Dieses Spiel sichern", "Backup di questo gioco"}},
    {TextId::MenuDump, {"Dump this game…", "Volcar este juego…", "Fazer dump deste jogo…", "Dumper ce jeu…", "Dieses Spiel dumpen…", "Esegui il dump di questo gioco…"}},
    {TextId::MenuSelectAll, {"Mark all", "Marcar todo", "Marcar tudo", "Tout marquer", "Alle markieren", "Contrassegna tutto"}},
    {TextId::MenuClearSelection, {"Clear marks", "Quitar marcas", "Limpar marcações", "Effacer les marques", "Markierungen entfernen", "Rimuovi contrassegni"}},
    {TextId::MenuRescan, {"Scan again", "Volver a buscar", "Buscar de novo", "Rechercher à nouveau", "Erneut suchen", "Cerca di nuovo"}},
    {TextId::MenuHelp, {"Controller guide", "Guía del mando", "Guia do controle", "Guide de la manette", "Controllerhilfe", "Guida controller"}},
    {TextId::MenuExit, {"Exit app", "Salir de la app", "Sair do app", "Quitter l’app", "App beenden", "Esci dall’app"}},
    {TextId::MenuCancel, {"Cancel operation", "Cancelar operación", "Cancelar operação", "Annuler l’opération", "Vorgang abbrechen", "Annulla operazione"}},
    {TextId::MenuInstallSelected, {"Install marked packages", "Instalar paquetes marcados", "Instalar pacotes marcados", "Installer les paquets marqués", "Markierte Pakete installieren", "Installa i pacchetti contrassegnati"}},
    {TextId::MenuInstallFocused, {"Install this package", "Instalar este paquete", "Instalar este pacote", "Installer ce paquet", "Dieses Paket installieren", "Installa questo pacchetto"}},
    {TextId::MenuRestoreGame, {"Restore whole game", "Restaurar juego completo", "Restaurar jogo completo", "Restaurer le jeu complet", "Ganzes Spiel wiederherstellen", "Ripristina gioco completo"}},
    {TextId::DumpAll, {"Dump all (add-ons, base, update)", "Volcar todo (DLC, base, actualización)", "Dump de tudo (DLC, base, atualização)", "Tout dumper (DLC, base, mise à jour)", "Alles dumpen (DLC, Basis, Update)", "Dump completo (DLC, base, aggiornamento)"}},
    {TextId::DumpBase, {"Dump base game", "Volcar juego base", "Dump do jogo base", "Dumper le jeu de base", "Basisspiel dumpen", "Dump del gioco base"}},
    {TextId::DumpPatch, {"Dump update", "Volcar actualización", "Dump da atualização", "Dumper la mise à jour", "Update dumpen", "Dump dell’aggiornamento"}},
    {TextId::DumpAddOns, {"Dump add-ons", "Volcar DLC", "Dump dos DLC", "Dumper les DLC", "DLC dumpen", "Dump dei DLC"}},
    {TextId::DumpRemaster, {"Dump as remaster", "Volcar como remaster", "Dump como remaster", "Dumper en tant que remaster", "Als Remaster dumpen", "Dump come remaster"}},

    // Dialogs
    {TextId::DlgContinue, {"Continue", "Continuar", "Continuar", "Continuer", "Weiter", "Continua"}},
    {TextId::DlgCancel, {"Cancel", "Cancelar", "Cancelar", "Annuler", "Abbrechen", "Annulla"}},
    {TextId::DlgOk, {"OK", "Aceptar", "OK", "OK", "OK", "OK"}},
    {TextId::DlgBackupTitle, {"Back up {0} games?", "¿Copiar {0} juegos?", "Copiar {0} jogos?", "Sauvegarder {0} jeux ?", "{0} Spiele sichern?", "Backup di {0} giochi?"}},
    {TextId::DlgBackupBody, {"{0} will be copied to USB {1}. Files that already exist are skipped, never overwritten.", "Se copiarán {0} al USB {1}. Los archivos existentes se omiten y nunca se sobrescriben.", "{0} serão copiados para o USB {1}. Arquivos existentes são ignorados, nunca sobrescritos.", "{0} seront copiés sur l’USB {1}. Les fichiers existants sont ignorés, jamais écrasés.", "{0} werden auf USB {1} kopiert. Vorhandene Dateien werden übersprungen, nie überschrieben.", "{0} verranno copiati sull’USB {1}. I file esistenti vengono saltati, mai sovrascritti."}},
    {TextId::DlgNoSpace, {"Not enough space: {0} needed, {1} free.", "Espacio insuficiente: se necesitan {0} y hay {1} libres.", "Espaço insuficiente: {0} necessários, {1} livres.", "Espace insuffisant : {0} requis, {1} libres.", "Nicht genug Platz: {0} benötigt, {1} frei.", "Spazio insufficiente: servono {0}, liberi {1}."}},
    {TextId::DlgDumpTitle, {"Dump {0}?", "¿Volcar {0}?", "Fazer dump de {0}?", "Dumper {0} ?", "{0} dumpen?", "Dump di {0}?"}},
    {TextId::DlgDumpBody, {"Itemzflow's dumper extracts the game's files to {0}. The result is not an installable PKG and may take a long time.", "El volcador de Itemzflow extrae los archivos del juego a {0}. El resultado no es un PKG instalable y puede tardar mucho.", "O dumper do Itemzflow extrai os arquivos do jogo para {0}. O resultado não é um PKG instalável e pode demorar.", "Le dumper d’Itemzflow extrait les fichiers du jeu vers {0}. Le résultat n’est pas un PKG installable et peut prendre du temps.", "Der Itemzflow-Dumper extrahiert die Spieldateien nach {0}. Das Ergebnis ist kein installierbares PKG und kann lange dauern.", "Il dumper di Itemzflow estrae i file del gioco in {0}. Il risultato non è un PKG installabile e può richiedere molto tempo."}},
    {TextId::DlgLaunchTitle, {"Start the game first", "Primero inicia el juego", "Inicie o jogo primeiro", "Lancez d’abord le jeu", "Starte zuerst das Spiel", "Avvia prima il gioco"}},
    {TextId::DlgLaunchBody, {"The dumper reads the running game. Continue to start {0}, then press the PS button and reopen this app without closing the game, and choose Dump again.", "El volcador lee el juego en ejecución. Continúa para iniciar {0}; luego pulsa el botón PS, vuelve a abrir esta app sin cerrar el juego y elige Volcar otra vez.", "O dumper lê o jogo em execução. Continue para iniciar {0}; depois pressione o botão PS, reabra este app sem fechar o jogo e escolha Dump novamente.", "Le dumper lit le jeu en cours. Continuez pour lancer {0}, puis appuyez sur PS, rouvrez cette app sans fermer le jeu et choisissez Dumper à nouveau.", "Der Dumper liest das laufende Spiel. Fortfahren startet {0}; drücke dann die PS-Taste, öffne diese App erneut, ohne das Spiel zu schließen, und wähle erneut Dumpen.", "Il dumper legge il gioco in esecuzione. Continua per avviare {0}, poi premi il tasto PS, riapri questa app senza chiudere il gioco e scegli di nuovo Dump."}},
    {TextId::DlgLaunchFailed, {"The game could not be started (error {0}).", "No se pudo iniciar el juego (error {0}).", "Não foi possível iniciar o jogo (erro {0}).", "Le jeu n’a pas pu être lancé (erreur {0}).", "Das Spiel konnte nicht gestartet werden (Fehler {0}).", "Impossibile avviare il gioco (errore {0})."}},
    {TextId::DlgInstallTitle, {"Install {0} packages?", "¿Instalar {0} paquetes?", "Instalar {0} pacotes?", "Installer {0} paquets ?", "{0} Pakete installieren?", "Installare {0} pacchetti?"}},
    {TextId::DlgInstallBody, {"They are sent to the PS4 installer one at a time ({0}). Installed games are never uninstalled.", "Se envían al instalador de la PS4 de uno en uno ({0}). Nunca se desinstalan juegos.", "São enviados ao instalador do PS4 um por vez ({0}). Jogos instalados nunca são desinstalados.", "Ils sont envoyés un par un à l’installateur PS4 ({0}). Aucun jeu installé n’est désinstallé.", "Sie gehen einzeln an den PS4-Installer ({0}). Installierte Spiele werden nie deinstalliert.", "Vengono inviati uno alla volta all’installer PS4 ({0}). I giochi installati non vengono mai disinstallati."}},
    {TextId::DlgRestoreTitle, {"Restore {0}?", "¿Restaurar {0}?", "Restaurar {0}?", "Restaurer {0} ?", "{0} wiederherstellen?", "Ripristinare {0}?"}},
    {TextId::DlgRestoreBody, {"{0} packages ({1}) will be installed in order: base game, update, add-ons.", "Se instalarán {0} paquetes ({1}) en orden: juego base, actualización y DLC.", "{0} pacotes ({1}) serão instalados em ordem: jogo base, atualização e DLC.", "{0} paquets ({1}) seront installés dans l’ordre : jeu de base, mise à jour, DLC.", "{0} Pakete ({1}) werden der Reihe nach installiert: Basis, Update, DLC.", "Verranno installati {0} pacchetti ({1}) in ordine: gioco base, aggiornamento, DLC."}},
    {TextId::DlgCancelTitle, {"Cancel the operation?", "¿Cancelar la operación?", "Cancelar a operação?", "Annuler l’opération ?", "Vorgang abbrechen?", "Annullare l’operazione?"}},
    {TextId::DlgCancelCopy, {"The file being copied is discarded. Finished files stay on the USB.", "Se descarta el archivo que se está copiando. Los archivos terminados se quedan en el USB.", "O arquivo em cópia é descartado. Arquivos concluídos permanecem no USB.", "Le fichier en cours est abandonné. Les fichiers terminés restent sur l’USB.", "Die laufende Datei wird verworfen. Fertige Dateien bleiben auf dem USB.", "Il file in copia viene scartato. I file completati restano sull’USB."}},
    {TextId::DlgCancelInstall, {"The current package keeps installing. The remaining packages are not started.", "El paquete actual sigue instalándose. Los demás no se inician.", "O pacote atual continua instalando. Os restantes não são iniciados.", "Le paquet en cours continue de s’installer. Les suivants ne démarrent pas.", "Das aktuelle Paket wird weiter installiert. Die übrigen werden nicht gestartet.", "Il pacchetto corrente continua l’installazione. Gli altri non vengono avviati."}},
    {TextId::DlgBusy, {"Another operation is running. Wait for it to finish.", "Hay otra operación en curso. Espera a que termine.", "Outra operação está em andamento. Aguarde terminar.", "Une autre opération est en cours. Attendez la fin.", "Ein anderer Vorgang läuft. Warte, bis er fertig ist.", "Un’altra operazione è in corso. Attendi che finisca."}},
    {TextId::DlgNoDestination, {"Connect a writable USB drive (exFAT recommended) and try again.", "Conecta un USB con escritura (se recomienda exFAT) y vuelve a intentarlo.", "Conecte um USB gravável (exFAT recomendado) e tente novamente.", "Branchez une clé USB inscriptible (exFAT conseillé) et réessayez.", "Schließe ein beschreibbares USB-Laufwerk an (exFAT empfohlen) und versuche es erneut.", "Collega un’USB scrivibile (consigliato exFAT) e riprova."}},
    {TextId::DlgNothingSelected, {"Nothing is marked. Use Square to mark items.", "No hay nada marcado. Usa Cuadrado para marcar.", "Nada marcado. Use Quadrado para marcar.", "Rien n’est marqué. Utilisez Carré pour marquer.", "Nichts markiert. Markiere mit Quadrat.", "Nulla è contrassegnato. Usa Quadrato per contrassegnare."}},
    {TextId::DlgDumpExists, {"A dump folder for this game already exists on the USB. It is never overwritten; move or delete it first.", "Ya existe una carpeta de volcado para este juego en el USB. Nunca se sobrescribe; muévela o bórrala antes.", "Já existe uma pasta de dump deste jogo no USB. Ela nunca é sobrescrita; mova ou apague antes.", "Un dossier de dump existe déjà pour ce jeu sur l’USB. Il n’est jamais écrasé ; déplacez-le ou supprimez-le d’abord.", "Für dieses Spiel gibt es schon einen Dump-Ordner auf dem USB. Er wird nie überschrieben; verschiebe oder lösche ihn zuerst.", "Sull’USB esiste già una cartella di dump per questo gioco. Non viene mai sovrascritta; spostala o eliminala prima."}},
    {TextId::DlgPs4Only, {"This action is only available on the PS4.", "Esta acción solo está disponible en la PS4.", "Esta ação só está disponível no PS4.", "Cette action n’est disponible que sur PS4.", "Diese Aktion gibt es nur auf der PS4.", "Questa azione è disponibile solo su PS4."}},

    // Operations
    {TextId::OpBackup, {"Backing up", "Copiando", "Copiando", "Sauvegarde", "Sicherung", "Backup in corso"}},
    {TextId::OpDump, {"Dumping", "Volcando", "Fazendo dump", "Dump en cours", "Dump läuft", "Dump in corso"}},
    {TextId::OpInstall, {"Installing packages", "Instalando paquetes", "Instalando pacotes", "Installation des paquets", "Pakete werden installiert", "Installazione pacchetti"}},
    {TextId::OpRestore, {"Restoring", "Restaurando", "Restaurando", "Restauration", "Wiederherstellung", "Ripristino"}},
    {TextId::StQueued, {"Queued", "En cola", "Na fila", "En attente", "Wartet", "In coda"}},
    {TextId::StRunning, {"In progress", "En curso", "Em andamento", "En cours", "Läuft", "In corso"}},
    {TextId::StDone, {"Done", "Hecho", "Concluído", "Terminé", "Fertig", "Fatto"}},
    {TextId::StSkipped, {"Skipped", "Omitido", "Ignorado", "Ignoré", "Übersprungen", "Saltato"}},
    {TextId::StFailed, {"Failed", "Falló", "Falhou", "Échec", "Fehlgeschlagen", "Non riuscito"}},
    {TextId::OpGame, {"Game", "Juego", "Jogo", "Jeu", "Spiel", "Gioco"}},
    {TextId::OpPackage, {"Package", "Paquete", "Pacote", "Paquet", "Paket", "Pacchetto"}},
    {TextId::OpTransferred, {"{0} of {1}", "{0} de {1}", "{0} de {1}", "{0} sur {1}", "{0} von {1}", "{0} di {1}"}},
    {TextId::OpSpeed, {"{0}/s", "{0}/s", "{0}/s", "{0}/s", "{0}/s", "{0}/s"}},
    {TextId::OpTimeLeft, {"{0} left", "Quedan {0}", "Faltam {0}", "{0} restantes", "Noch {0}", "Mancano {0}"}},
    {TextId::OpItemOf, {"Item {0} of {1}", "Elemento {0} de {1}", "Item {0} de {1}", "Élément {0} sur {1}", "Element {0} von {1}", "Elemento {0} di {1}"}},
    {TextId::OpFinished, {"Finished", "Terminado", "Concluído", "Terminé", "Abgeschlossen", "Completato"}},
    {TextId::OpFinishedErrors, {"Finished with errors", "Terminado con errores", "Concluído com erros", "Terminé avec des erreurs", "Mit Fehlern abgeschlossen", "Completato con errori"}},
    {TextId::OpCancelled, {"Cancelled", "Cancelado", "Cancelado", "Annulé", "Abgebrochen", "Annullato"}},
    {TextId::OpSummary, {"{0} done · {1} skipped · {2} failed", "{0} hechos · {1} omitidos · {2} fallidos", "{0} concluídos · {1} ignorados · {2} falhas", "{0} terminés · {1} ignorés · {2} échecs", "{0} fertig · {1} übersprungen · {2} fehlgeschlagen", "{0} fatti · {1} saltati · {2} non riusciti"}},
    {TextId::PressToClose, {"Press X to close", "Pulsa X para cerrar", "Pressione X para fechar", "Appuyez sur X pour fermer", "X zum Schließen", "Premi X per chiudere"}},
    {TextId::CancelPending, {"Stopping after the current step…", "Deteniendo tras el paso actual…", "Parando após a etapa atual…", "Arrêt après l’étape en cours…", "Stoppt nach dem aktuellen Schritt…", "Arresto dopo il passaggio corrente…"}},
    {TextId::MsgPreparing, {"Preparing…", "Preparando…", "Preparando…", "Préparation…", "Vorbereitung…", "Preparazione…"}},
    {TextId::MsgCopying, {"Copying", "Copiando", "Copiando", "Copie", "Kopieren", "Copia"}},
    {TextId::MsgCopied, {"Copied", "Copiado", "Copiado", "Copié", "Kopiert", "Copiato"}},
    {TextId::MsgExists, {"Already on the USB, not overwritten", "Ya está en el USB, no se sobrescribe", "Já está no USB, não sobrescrito", "Déjà sur l’USB, non écrasé", "Schon auf dem USB, nicht überschrieben", "Già sull’USB, non sovrascritto"}},
    {TextId::MsgSourceMissing, {"Installed package not found", "No se encontró el paquete instalado", "Pacote instalado não encontrado", "Paquet installé introuvable", "Installiertes Paket nicht gefunden", "Pacchetto installato non trovato"}},
    {TextId::MsgReadFailed, {"Read error on the console storage", "Error de lectura en la consola", "Erro de leitura no console", "Erreur de lecture sur la console", "Lesefehler auf der Konsole", "Errore di lettura sulla console"}},
    {TextId::MsgWriteFailed, {"Write error on the USB", "Error de escritura en el USB", "Erro de gravação no USB", "Erreur d’écriture sur l’USB", "Schreibfehler auf dem USB", "Errore di scrittura sull’USB"}},
    {TextId::MsgUsbRemoved, {"The USB storage was disconnected", "Se desconectó el USB", "O USB foi desconectado", "Le stockage USB a été déconnecté", "Der USB-Speicher wurde getrennt", "La memoria USB è stata scollegata"}},
    {TextId::MsgDiskFull, {"The USB storage is full", "El USB está lleno", "O USB está cheio", "Le stockage USB est plein", "Der USB-Speicher ist voll", "La memoria USB è piena"}},
    {TextId::MsgFileTooLarge, {"File over 4 GB: format the USB as exFAT", "Archivo de más de 4 GB: formatea el USB en exFAT", "Arquivo acima de 4 GB: formate o USB em exFAT", "Fichier de plus de 4 Go : formatez l’USB en exFAT", "Datei über 4 GB: USB als exFAT formatieren", "File oltre 4 GB: formatta l’USB in exFAT"}},
    {TextId::MsgIncomplete, {"Copy incomplete (size mismatch)", "Copia incompleta (tamaño distinto)", "Cópia incompleta (tamanho diferente)", "Copie incomplète (taille différente)", "Kopie unvollständig (Größe weicht ab)", "Copia incompleta (dimensione diversa)"}},
    {TextId::MsgFinalizeFailed, {"Could not finalize the copied file", "No se pudo finalizar el archivo copiado", "Não foi possível finalizar o arquivo", "Impossible de finaliser le fichier copié", "Kopierte Datei konnte nicht abgeschlossen werden", "Impossibile finalizzare il file copiato"}},
    {TextId::MsgAddOnsFailed, {"{0} add-ons failed", "{0} DLC fallaron", "{0} DLC falharam", "{0} DLC en échec", "{0} DLC fehlgeschlagen", "{0} DLC non riusciti"}},
    {TextId::MsgRegistering, {"Sending to the PS4 installer", "Enviando al instalador de la PS4", "Enviando ao instalador do PS4", "Envoi à l’installateur PS4", "Wird an den PS4-Installer gesendet", "Invio all’installer PS4"}},
    {TextId::MsgInstalling, {"Installing", "Instalando", "Instalando", "Installation", "Installation", "Installazione"}},
    {TextId::MsgInstalled, {"Installed", "Instalado", "Instalado", "Installé", "Installiert", "Installato"}},
    {TextId::MsgAlreadyInstalled, {"Already installed, not reinstalled", "Ya instalado, no se reinstala", "Já instalado, não reinstalado", "Déjà installé, non réinstallé", "Bereits installiert, nicht neu installiert", "Già installato, non reinstallato"}},
    {TextId::MsgBaseMissing, {"The base game is not installed", "El juego base no está instalado", "O jogo base não está instalado", "Le jeu de base n’est pas installé", "Das Basisspiel ist nicht installiert", "Il gioco base non è installato"}},
    {TextId::MsgInstallBusy, {"Already installing: check Notifications", "Ya se está instalando: revisa Notificaciones", "Já está instalando: veja Notificações", "Installation déjà en cours : voir Notifications", "Wird bereits installiert: siehe Benachrichtigungen", "Già in installazione: controlla Notifiche"}},
    {TextId::MsgInstallError, {"Installer error {0}", "Error del instalador {0}", "Erro do instalador {0}", "Erreur de l’installateur {0}", "Installer-Fehler {0}", "Errore dell’installer {0}"}},
    {TextId::MsgInstallerUnavailable, {"Installer service unavailable ({0})", "Servicio de instalación no disponible ({0})", "Serviço de instalação indisponível ({0})", "Service d’installation indisponible ({0})", "Installationsdienst nicht verfügbar ({0})", "Servizio di installazione non disponibile ({0})"}},
    {TextId::MsgInstallStalled, {"The installer stopped reporting progress", "El instalador dejó de informar progreso", "O instalador parou de informar o progresso", "L’installateur ne signale plus de progression", "Der Installer meldet keinen Fortschritt mehr", "L’installer ha smesso di segnalare i progressi"}},
    {TextId::MsgBadPkg, {"Not a valid PKG: {0}", "PKG no válido: {0}", "PKG inválido: {0}", "PKG non valide : {0}", "Kein gültiges PKG: {0}", "PKG non valido: {0}"}},
    {TextId::MsgDumpRunning, {"Running Itemzflow's dumper", "Ejecutando el volcador de Itemzflow", "Executando o dumper do Itemzflow", "Dumper d’Itemzflow en cours", "Itemzflow-Dumper läuft", "Dumper di Itemzflow in esecuzione"}},
    {TextId::MsgDumpDone, {"Dump complete", "Volcado completo", "Dump concluído", "Dump terminé", "Dump abgeschlossen", "Dump completato"}},
    {TextId::MsgDumpFailed, {"The dumper reported a failure (see the log)", "El volcador informó un fallo (ver el registro)", "O dumper relatou uma falha (veja o log)", "Le dumper a signalé un échec (voir le journal)", "Der Dumper meldet einen Fehler (siehe Protokoll)", "Il dumper ha segnalato un errore (vedi il log)"}},
    {TextId::MsgDumpExists, {"Dump folder already exists, not overwritten", "La carpeta de volcado ya existe, no se sobrescribe", "A pasta de dump já existe, não sobrescrita", "Le dossier de dump existe déjà, non écrasé", "Dump-Ordner existiert bereits, nicht überschrieben", "La cartella di dump esiste già, non sovrascritta"}},
    {TextId::MsgGameNotRunning, {"The game is not running", "El juego no está en ejecución", "O jogo não está em execução", "Le jeu n’est pas lancé", "Das Spiel läuft nicht", "Il gioco non è in esecuzione"}},
    {TextId::MsgPs4Only, {"Only available on the PS4", "Solo disponible en la PS4", "Disponível apenas no PS4", "Disponible uniquement sur PS4", "Nur auf der PS4 verfügbar", "Disponibile solo su PS4"}},
    {TextId::MsgCancelled, {"Cancelled", "Cancelado", "Cancelado", "Annulé", "Abgebrochen", "Annullato"}},
    {TextId::MsgNotStarted, {"Not started", "No iniciado", "Não iniciado", "Non démarré", "Nicht gestartet", "Non avviato"}},

    // Settings
    {TextId::SettingsDescription, {"Settings are saved on the console.", "Los ajustes se guardan en la consola.", "As configurações são salvas no console.", "Les paramètres sont enregistrés sur la console.", "Einstellungen werden auf der Konsole gespeichert.", "Le impostazioni vengono salvate sulla console."}},
    {TextId::SettingSafeArea, {"Show television safe-area guide", "Mostrar zona segura para TV", "Mostrar área segura da TV", "Afficher la zone de sécurité TV", "TV-Sicherheitsbereich anzeigen", "Mostra area sicura TV"}},
    {TextId::SettingHints, {"Show controller button hints", "Mostrar ayudas del mando", "Mostrar dicas do controle", "Afficher les aides de manette", "Controller-Hinweise anzeigen", "Mostra suggerimenti controller"}},
    {TextId::SettingConfirm, {"Confirm button", "Botón de confirmar", "Botão de confirmar", "Bouton de confirmation", "Bestätigungstaste", "Tasto di conferma"}},
    {TextId::SettingLanguage, {"Language", "Idioma", "Idioma", "Langue", "Sprache", "Lingua"}},
    {TextId::SettingDestination, {"Backup destination", "Destino de las copias", "Destino dos backups", "Destination des sauvegardes", "Sicherungsziel", "Destinazione dei backup"}},
    {TextId::ConfirmSystem, {"System setting", "Ajuste del sistema", "Configuração do sistema", "Réglage système", "Systemeinstellung", "Impostazione di sistema"}},
    {TextId::ConfirmCross, {"Cross", "Cruz", "Xis", "Croix", "Kreuz", "Croce"}},
    {TextId::ConfirmCircle, {"Circle", "Círculo", "Círculo", "Cercle", "Kreis", "Cerchio"}},
    {TextId::DestinationAuto, {"First writable USB", "Primer USB con escritura", "Primeiro USB gravável", "Premier USB inscriptible", "Erster beschreibbarer USB", "Prima USB scrivibile"}},
    {TextId::DestinationUsbFmt, {"USB {0}", "USB {0}", "USB {0}", "USB {0}", "USB {0}", "USB {0}"}},
    {TextId::On, {"On", "Sí", "Sim", "Oui", "Ein", "Sì"}},
    {TextId::Off, {"Off", "No", "Não", "Non", "Aus", "No"}},
    {TextId::StorageTitle, {"Connected storage", "Almacenamiento conectado", "Armazenamento conectado", "Stockage connecté", "Verbundener Speicher", "Memoria collegata"}},
    {TextId::StorageDeviceFmt, {"USB {0}: {1} free of {2}", "USB {0}: {1} libres de {2}", "USB {0}: {1} livres de {2}", "USB {0} : {1} libres sur {2}", "USB {0}: {1} frei von {2}", "USB {0}: {1} liberi su {2}"}},
    {TextId::StorageReadOnly, {"USB {0}: not writable", "USB {0}: sin permiso de escritura", "USB {0}: não gravável", "USB {0} : non inscriptible", "USB {0}: nicht beschreibbar", "USB {0}: non scrivibile"}},
    {TextId::OfflineNotice, {"The app never connects to the internet.", "La aplicación nunca se conecta a internet.", "O aplicativo nunca se conecta à internet.", "L’application ne se connecte jamais à internet.", "Die App verbindet sich nie mit dem Internet.", "L’app non si connette mai a Internet."}},

    // Help
    {TextId::HelpTitle, {"Controller guide", "Guía del mando", "Guia do controle", "Guide de la manette", "Controllerhilfe", "Guida controller"}},
    {TextId::HelpMove, {"D-pad / left stick: move", "Cruceta / stick: mover", "Direcional / analógico: mover", "Croix / stick gauche : déplacer", "Steuerkreuz / Stick: bewegen", "Croce / stick sinistro: muovi"}},
    {TextId::HelpConfirm, {"Confirm button: select or start", "Botón de confirmar: elegir o iniciar", "Botão de confirmar: escolher ou iniciar", "Bouton de confirmation : choisir ou lancer", "Bestätigungstaste: wählen oder starten", "Tasto di conferma: scegli o avvia"}},
    {TextId::HelpBack, {"Back button: go back or close", "Botón de volver: atrás o cerrar", "Botão de voltar: voltar ou fechar", "Bouton retour : revenir ou fermer", "Zurück-Taste: zurück oder schließen", "Tasto indietro: torna o chiudi"}},
    {TextId::HelpToggle, {"Square: mark or unmark the item", "Cuadrado: marcar o desmarcar", "Quadrado: marcar ou desmarcar", "Carré : marquer ou démarquer", "Quadrat: markieren oder aufheben", "Quadrato: contrassegna o rimuovi"}},
    {TextId::HelpInfo, {"Triangle: options for the focused item", "Triángulo: opciones del elemento", "Triângulo: opções do item", "Triangle : options de l’élément", "Dreieck: Optionen für das Element", "Triangolo: opzioni dell’elemento"}},
    {TextId::HelpSections, {"L1 / R1: switch section", "L1 / R1: cambiar de sección", "L1 / R1: mudar de seção", "L1 / R1 : changer de section", "L1 / R1: Bereich wechseln", "L1 / R1: cambia sezione"}},
};

constexpr const char* LanguageNames[] = {"English", "Español", "Português", "Français", "Deutsch", "Italiano"};

static_assert(sizeof(Entries) / sizeof(Entries[0]) == TextCount, "Every TextId needs exactly one entry.");

constexpr bool entriesInOrder() {
    for (std::size_t i = 0; i < TextCount; ++i) {
        if (static_cast<std::size_t>(Entries[i].id) != i) return false;
        for (const char* value : Entries[i].text)
            if (!value || !*value) return false;
    }
    return true;
}
static_assert(entriesInOrder(), "Entries must follow TextId order and include every language.");
}

const char* tr(Language language, TextId id) {
    const auto lang = static_cast<std::size_t>(language);
    const auto text = static_cast<std::size_t>(id);
    if (text >= TextCount) return "";
    return Entries[text].text[lang < LanguageCount ? lang : 0];
}

const char* languageName(Language language) {
    const auto index = static_cast<std::size_t>(language);
    return index < LanguageCount ? LanguageNames[index] : LanguageNames[0];
}

std::string format(const char* pattern, std::initializer_list<std::string> values) {
    std::string result;
    for (const char* p = pattern; *p; ++p) {
        if (p[0] == '{' && p[1] >= '0' && p[1] <= '9' && p[2] == '}') {
            const std::size_t index = static_cast<std::size_t>(p[1] - '0');
            if (index < values.size()) result += *(values.begin() + index);
            p += 2;
        } else {
            result.push_back(*p);
        }
    }
    return result;
}
