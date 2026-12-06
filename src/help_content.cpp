#include "help_content.h"

namespace {
using Blocks = std::vector<InfoBlock>;

// ------------------------------------------------------------------ English

const Blocks BackupEn = {
    {true, "What it does"},
    {false, "Copies the package files of an installed game to USB exactly as they are on the console: the base game (app.pkg), its update (patch.pkg) and every installed add-on (ac.pkg). Nothing is converted or re-signed, and the installed game is only read, never modified or deleted."},
    {true, "Where the files come from"},
    {false, "Games are found in /user/app, /mnt/ext0/user/app and /mnt/ext1/user/app (internal and extended storage). Updates come from /user/patch, /mnt/ext0/user/patch or /mnt/ext1/user/patch. Add-ons are listed from the system database /system_data/priv/mms/addcont.db (opened read-only) and, if that fails, by scanning the addcont folders. Names, versions and icons come from the console's own param.sfo and icon0.png files."},
    {true, "FPKG or retail"},
    {false, "The FPKG / RETAIL tag is read from the package header: the same flag test Itemzflow uses (is_fpkg). TYPE ? means the header could not be read completely. Retail packages can be copied too, but they are encrypted for the original license and are usually not useful as a backup."},
    {true, "What is written to the USB"},
    {false, "Each game gets a folder named after its Title ID: <TitleID>/<TitleID>_base.pkg, <TitleID>/<TitleID>_patch.pkg and one <add-on name>.pkg per add-on. This is the layout Itemzflow uses, so backups made here can be restored by Itemzflow and the other way round. Characters not allowed in file names are replaced by _."},
    {true, "How the copy protects your data"},
    {false, "Before starting, the free space on the USB is checked against the total size of everything still to copy, plus a 16 MB margin; if it does not fit, nothing starts. A file that already exists on the USB is skipped and never overwritten. Each file is written as name.pkg.part, flushed to the device (fsync), its size compared with the original, and only then renamed to its final name. If anything fails, the .part file is deleted. A leftover .part from an interrupted session is replaced, because it is never a finished backup."},
    {true, "USB file system"},
    {false, "Use exFAT. FAT32 cannot hold files of 4 GB or more, and most base games are larger; the copy then fails with 'File over 4 GB: format the USB as exFAT' and the partial file is removed."},
    {true, "Progress and cancelling"},
    {false, "Bytes copied, speed and time left are measured from the data actually written; speed and time left only appear after two seconds of real measurements. Several games are copied one after another as a queue. Cancelling (Triangle > Cancel operation) stops after the current 4 MB block: the file being copied is deleted, finished files stay, and the remaining games are marked Not started."},
    {true, "Errors you may see"},
    {false, "Already on the USB, not overwritten: the target file exists. The USB storage was disconnected: a write failed and the drive is no longer mounted; the queue stops. The USB storage is full: the drive ran out of space during the copy. Read error on the console storage: the installed file could not be read. Copy incomplete: the final size did not match. An add-on failure marks the whole game as failed, unlike Itemzflow, which reports success."},
    {true, "Dumping (Triangle > Dump this game…)"},
    {false, "A dump is different from a backup: Itemzflow's libdumper decrypts and extracts the game's files and writes a GP4 project for repackaging. The result goes to <USB>/dumps/ and is NOT an installable PKG. Modes: All (add-ons, then base with a remaster fallback, then the update), Base, Update, Add-ons and Remaster."},
    {false, "The dumper reads the running game, so the game must be started first: the app offers to launch it; then press the PS button and reopen this app without closing the game, and choose Dump again. An existing dump folder is never deleted; move it first. A dump cannot be cancelled and can take a long time."},
    {true, "Diagnostics"},
    {false, "Every step is written to /data/PS4-FPKG-Backup-n-Restore/app.log and mirrored to PS4-FPKG-Backup-n-Restore/app.log on the USB: each file copied, its size, duration and speed, and the exact error of any failure."},
};

const Blocks RestoreEn = {
    {true, "What it does"},
    {false, "Finds game backups on every connected USB drive and reinstalls a whole game with one action: base game first, then the newest update, then the add-ons. Installation is done by the PS4's own installer service (BGFT), the same one used by Itemzflow and the system."},
    {true, "How backups are found"},
    {false, "Every mounted /mnt/usb0 to /mnt/usb7 is scanned up to two folder levels deep for .pkg files; the dumps folder and hidden folders are skipped. It works with folders made by this app, by Itemzflow, or with loose packages."},
    {true, "How packages are identified"},
    {false, "Never by file name. For each file the PKG header is read (magic, content ID, flags) together with the param.sfo stored inside the package. CATEGORY gd is a base game, gp an update and ac an add-on; the Title ID comes from the content ID. Files that are not readable PS4 packages are listed as unreadable and ignored."},
    {true, "Install order"},
    {false, "Packages are grouped by Title ID. The plan is: 1) the base game (if several, the newest version), 2) the newest cumulative update (delta updates are only chosen if no cumulative one exists), 3) every add-on. Packages left out (older updates, duplicate bases, non-game packages) are listed under the plan with the reason."},
    {true, "What happens during the restore"},
    {false, "Each package is sent to the installer in order and followed until the installer reports the whole package transferred with no error; for a base game the app also checks that the system registered the title. Only then is it marked Installed. If the base game is already installed it is reported as Already installed and left alone: this app never uninstalls anything. An update or add-on whose base game is missing fails with 'The base game is not installed'."},
    {true, "Cancelling"},
    {false, "The package being installed cannot be stopped safely, so cancelling only prevents the next packages from starting. The running one finishes on its own and also appears in the system Notifications."},
    {true, "Errors you may see"},
    {false, "Installer error 0x…: the PS4 installer refused the package; the code is in the log. Already installing: the same content is already queued in the system downloads. The installer stopped reporting progress: no change for 10 minutes. Installer service unavailable: BGFT or AppInstUtil could not start."},
    {true, "Diagnostics"},
    {false, "The log records every package found with its header fields, the plan for each game, every installer call with its return code and task number, and progress every five seconds."},
};

const Blocks InstallerEn = {
    {true, "What it does"},
    {false, "Lets you browse the USB drives, look at any PKG file and install one or several of them through the PS4's own installer service (BGFT)."},
    {true, "Browsing"},
    {false, "The first level lists the connected drives (/mnt/usb0 to /mnt/usb7) with free and total space. Inside a drive you see folders and .pkg files; Cross opens a folder, .. goes up, and Circle goes back. Hidden folders are not shown."},
    {true, "Package details"},
    {false, "The panel on the right shows what the package header and its embedded param.sfo say: title, Title ID, type (BASE, PATCH, DLC or OTHER, with the raw CATEGORY), FPKG flag, version, size and content ID. If the file is not a readable PS4 package the panel says so and shows the reason. The details are read once per file and kept in memory."},
    {true, "Installing"},
    {false, "Square marks packages, also across folders. Cross on a package installs the marked ones, or only the focused package if nothing is marked. Packages are installed one at a time in the order shown, each tracked until the installer finishes. Every item shows Queued, In progress, Done, Skipped or Failed. Installed games are never uninstalled; a game that already exists is reported as Already installed."},
    {true, "Things to know"},
    {false, "Updates and add-ons need their base game installed first. Installing from a FAT32 drive works for files under 4 GB only. The task also appears in the system Notifications while it runs. Cancelling stops before the next package; the current one keeps installing."},
    {true, "Diagnostics"},
    {false, "Each installer call (Title ID lookup, task registration, start, progress, final state) and its return code is written to the log."},
};

const Blocks SettingsEn = {
    {true, "Options"},
    {false, "Television safe-area guide: draws two frames that show the area a TV may crop. Controller button hints: shows or hides the button legend at the bottom. Confirm button: System setting follows the console's own Cross/Circle assignment; Cross or Circle force one. Language: English, Spanish, Portuguese, French, German or Italian. Backup destination: First writable USB, or a specific USB slot."},
    {true, "Where settings are stored"},
    {false, "In /data/PS4-FPKG-Backup-n-Restore/settings.ini. They are written to a temporary file and renamed, so a crash cannot leave a half-written file."},
    {true, "Connected storage"},
    {false, "Lists each mounted USB with free and total space read from the kernel (fstatfs), and whether a small test file could be written and deleted. A drive is detected through the system's USB event flag or, if that is not readable, by checking that /mnt/usbN is a separate mount. Plugging or unplugging is noticed within about a second by a background thread."},
    {true, "Console access"},
    {false, "Reading installed games and USB drives needs elevated rights, obtained through Itemzflow's jailbreak module (jb.prx) with GoldHEN. The app keeps those rights only while it scans, reads files or runs an operation, and returns to its normal sandbox right after. Closing a process that still has them can freeze the console, so close the app with Triangle > Exit app, especially after a copy or an install."},
    {true, "Offline"},
    {false, "The app has no network code at all: no accounts, telemetry, covers or update checks."},
    {true, "Log files"},
    {false, "/data/PS4-FPKG-Backup-n-Restore/app.log on the console, copied to PS4-FPKG-Backup-n-Restore/app.log on the destination USB. Each line has the time since start in milliseconds and the thread that wrote it. Past 2 MB the previous log is kept as app.old.log. Send this file when reporting a problem."},
};

// ------------------------------------------------------------------ Spanish

const Blocks BackupEs = {
    {true, "Qué hace"},
    {false, "Copia a un USB los archivos de paquete de un juego instalado tal como están en la consola: el juego base (app.pkg), su actualización (patch.pkg) y cada DLC instalado (ac.pkg). No se convierte ni se firma nada, y el juego instalado solo se lee: nunca se modifica ni se borra."},
    {true, "De dónde salen los archivos"},
    {false, "Los juegos se buscan en /user/app, /mnt/ext0/user/app y /mnt/ext1/user/app (almacenamiento interno y extendido). Las actualizaciones, en /user/patch, /mnt/ext0/user/patch o /mnt/ext1/user/patch. Los DLC salen de la base de datos del sistema /system_data/priv/mms/addcont.db (abierta solo en lectura) y, si falla, de escanear las carpetas addcont. Nombres, versiones e iconos vienen de los param.sfo e icon0.png de la propia consola."},
    {true, "FPKG o retail"},
    {false, "La etiqueta FPKG / RETAIL se lee de la cabecera del paquete, con la misma comprobación que usa Itemzflow (is_fpkg). TIPO ? significa que no se pudo leer la cabecera completa. Los paquetes retail también se pueden copiar, pero están cifrados para la licencia original y normalmente no sirven como copia."},
    {true, "Qué se escribe en el USB"},
    {false, "Cada juego tiene una carpeta con su Title ID: <TitleID>/<TitleID>_base.pkg, <TitleID>/<TitleID>_patch.pkg y un <nombre del DLC>.pkg por cada DLC. Es la estructura de Itemzflow, así que lo copiado aquí se puede restaurar con Itemzflow y al revés. Los caracteres no permitidos en nombres de archivo se cambian por _."},
    {true, "Cómo protege tus datos"},
    {false, "Antes de empezar se compara el espacio libre del USB con el tamaño total de lo que falta por copiar, más un margen de 16 MB; si no cabe, no empieza nada. Si un archivo ya existe en el USB se omite y nunca se sobrescribe. Cada archivo se escribe como nombre.pkg.part, se vuelca al dispositivo (fsync), se compara su tamaño con el original y solo entonces se renombra. Si algo falla, el .part se borra. Un .part que quedó de una sesión interrumpida se reemplaza, porque nunca es una copia terminada."},
    {true, "Formato del USB"},
    {false, "Usa exFAT. FAT32 no admite archivos de 4 GB o más, y la mayoría de juegos base los superan: la copia falla con 'Archivo de más de 4 GB: formatea el USB en exFAT' y el archivo parcial se elimina."},
    {true, "Progreso y cancelación"},
    {false, "Los bytes copiados, la velocidad y el tiempo restante se miden con los datos realmente escritos; velocidad y tiempo restante solo aparecen tras dos segundos de medición real. Varios juegos se copian uno tras otro en cola. Cancelar (Triángulo > Cancelar operación) se detiene tras el bloque de 4 MB actual: se borra el archivo en curso, los terminados se quedan y los juegos restantes quedan como No iniciado."},
    {true, "Errores que puedes ver"},
    {false, "Ya está en el USB, no se sobrescribe: el archivo destino existe. Se desconectó el USB: falló una escritura y la unidad ya no está montada; la cola se detiene. El USB está lleno: se quedó sin espacio durante la copia. Error de lectura en la consola: no se pudo leer el archivo instalado. Copia incompleta: el tamaño final no coincide. Si falla un DLC, todo el juego cuenta como fallido, a diferencia de Itemzflow, que informa éxito."},
    {true, "Volcado (Triángulo > Volcar este juego…)"},
    {false, "Un volcado no es una copia: el libdumper de Itemzflow descifra y extrae los archivos del juego y genera un proyecto GP4 para volver a empaquetarlo. El resultado va a <USB>/dumps/ y NO es un PKG instalable. Modos: Todo (DLC, luego base con alternativa como remaster, luego la actualización), Base, Actualización, DLC y Remaster."},
    {false, "El volcador lee el juego en ejecución, así que primero hay que iniciarlo: la app ofrece lanzarlo; después pulsa el botón PS, vuelve a abrir esta app sin cerrar el juego y elige Volcar otra vez. Una carpeta de volcado existente nunca se borra; muévela antes. Un volcado no se puede cancelar y puede tardar mucho."},
    {true, "Diagnóstico"},
    {false, "Cada paso se escribe en /data/PS4-FPKG-Backup-n-Restore/app.log y se copia a PS4-FPKG-Backup-n-Restore/app.log en el USB: cada archivo copiado, su tamaño, duración y velocidad, y el error exacto de cualquier fallo."},
};

const Blocks RestoreEs = {
    {true, "Qué hace"},
    {false, "Busca copias de juegos en todos los USB conectados y reinstala un juego completo con una sola acción: primero el juego base, después la actualización más reciente y luego los DLC. La instalación la hace el propio instalador de la PS4 (BGFT), el mismo que usan Itemzflow y el sistema."},
    {true, "Cómo encuentra las copias"},
    {false, "Recorre cada /mnt/usb0 a /mnt/usb7 montado, hasta dos niveles de carpetas, buscando archivos .pkg; omite la carpeta dumps y las carpetas ocultas. Funciona con carpetas creadas por esta app, por Itemzflow o con paquetes sueltos."},
    {true, "Cómo identifica los paquetes"},
    {false, "Nunca por el nombre del archivo. De cada archivo lee la cabecera PKG (firma, content ID, flags) y el param.sfo que lleva dentro. CATEGORY gd es juego base, gp actualización y ac DLC; el Title ID sale del content ID. Los archivos que no son paquetes PS4 legibles se marcan como ilegibles y se ignoran."},
    {true, "Orden de instalación"},
    {false, "Los paquetes se agrupan por Title ID. El plan es: 1) el juego base (si hay varios, la versión más nueva), 2) la actualización acumulativa más reciente (las delta solo se eligen si no hay acumulativa), 3) todos los DLC. Los paquetes que quedan fuera (actualizaciones antiguas, bases duplicadas, paquetes que no son de juego) se listan bajo el plan con el motivo."},
    {true, "Qué pasa durante la restauración"},
    {false, "Cada paquete se envía al instalador en orden y se sigue hasta que el instalador informa el paquete completo transferido sin error; en el juego base la app comprueba además que el sistema registró el título. Solo entonces se marca Instalado. Si el juego base ya está instalado se informa Ya instalado y no se toca: esta app nunca desinstala nada. Una actualización o DLC sin su juego base falla con 'El juego base no está instalado'."},
    {true, "Cancelar"},
    {false, "El paquete que se está instalando no se puede detener de forma segura, así que cancelar solo evita que empiecen los siguientes. El que está en curso termina solo y también aparece en Notificaciones del sistema."},
    {true, "Errores que puedes ver"},
    {false, "Error del instalador 0x…: el instalador de la PS4 rechazó el paquete; el código queda en el registro. Ya se está instalando: el mismo contenido ya está en las descargas del sistema. El instalador dejó de informar progreso: sin cambios durante 10 minutos. Servicio de instalación no disponible: BGFT o AppInstUtil no pudieron iniciarse."},
    {true, "Diagnóstico"},
    {false, "El registro guarda cada paquete encontrado con los campos de su cabecera, el plan de cada juego, cada llamada al instalador con su código de retorno y número de tarea, y el progreso cada cinco segundos."},
};

const Blocks InstallerEs = {
    {true, "Qué hace"},
    {false, "Te deja explorar los USB, ver cualquier archivo PKG e instalar uno o varios con el propio instalador de la PS4 (BGFT)."},
    {true, "Explorar"},
    {false, "El primer nivel muestra las unidades conectadas (/mnt/usb0 a /mnt/usb7) con su espacio libre y total. Dentro de una unidad ves carpetas y archivos .pkg; Cruz abre una carpeta, .. sube un nivel y Círculo vuelve. Las carpetas ocultas no se muestran."},
    {true, "Detalles del paquete"},
    {false, "El panel derecho muestra lo que dicen la cabecera del paquete y su param.sfo interno: título, Title ID, tipo (BASE, PATCH, DLC u OTHER, con la CATEGORY original), si es FPKG, versión, tamaño y content ID. Si el archivo no es un paquete PS4 legible, el panel lo indica y muestra el motivo. Los detalles se leen una vez por archivo y se guardan en memoria."},
    {true, "Instalar"},
    {false, "Cuadrado marca paquetes, también entre carpetas distintas. Cruz sobre un paquete instala los marcados, o solo el seleccionado si no hay ninguno marcado. Se instalan de uno en uno en el orden mostrado, y cada uno se sigue hasta que el instalador termina. Cada elemento muestra En cola, En curso, Hecho, Omitido o Falló. Nunca se desinstalan juegos; un juego que ya existe se informa como Ya instalado."},
    {true, "A tener en cuenta"},
    {false, "Las actualizaciones y los DLC necesitan su juego base instalado antes. Desde un USB FAT32 solo funcionan archivos de menos de 4 GB. La tarea también aparece en Notificaciones mientras se ejecuta. Cancelar se detiene antes del siguiente paquete; el actual sigue instalándose."},
    {true, "Diagnóstico"},
    {false, "Cada llamada al instalador (búsqueda del Title ID, registro de la tarea, inicio, progreso y estado final) y su código de retorno se escribe en el registro."},
};

const Blocks SettingsEs = {
    {true, "Opciones"},
    {false, "Zona segura para TV: dibuja dos marcos que muestran el área que un televisor puede recortar. Ayudas del mando: muestra u oculta la leyenda de botones de abajo. Botón de confirmar: Ajuste del sistema sigue la asignación Cruz/Círculo de la consola; Cruz o Círculo fuerzan uno. Idioma: inglés, español, portugués, francés, alemán o italiano. Destino de las copias: el primer USB con escritura, o una ranura USB concreta."},
    {true, "Dónde se guardan"},
    {false, "En /data/PS4-FPKG-Backup-n-Restore/settings.ini. Se escriben en un archivo temporal y luego se renombra, así un cuelgue no puede dejar el archivo a medias."},
    {true, "Almacenamiento conectado"},
    {false, "Lista cada USB montado con el espacio libre y total que informa el kernel (fstatfs), y si se pudo escribir y borrar un archivo de prueba. Una unidad se detecta con el indicador USB del sistema o, si no se puede leer, comprobando que /mnt/usbN es un montaje aparte. Un hilo en segundo plano nota la conexión o desconexión en un segundo aproximadamente."},
    {true, "Acceso a la consola"},
    {false, "Leer los juegos instalados y los USB requiere permisos elevados, que se obtienen con el módulo de jailbreak de Itemzflow (jb.prx) y GoldHEN. La app solo los mantiene mientras escanea, lee archivos o ejecuta una operación, y vuelve a su sandbox normal justo después. Cerrar un proceso que todavía los tiene puede congelar la consola, así que cierra la app con Triángulo > Salir de la app, sobre todo tras una copia o una instalación."},
    {true, "Sin conexión"},
    {false, "La app no tiene ningún código de red: ni cuentas, ni telemetría, ni carátulas, ni búsqueda de actualizaciones."},
    {true, "Archivos de registro"},
    {false, "/data/PS4-FPKG-Backup-n-Restore/app.log en la consola, copiado a PS4-FPKG-Backup-n-Restore/app.log en el USB de destino. Cada línea lleva el tiempo desde el inicio en milisegundos y el hilo que la escribió. Al pasar de 2 MB, el registro anterior se guarda como app.old.log. Envía este archivo cuando reportes un problema."},
};
}

const std::vector<InfoBlock>& infoContent(int section, Language language) {
    static const Blocks* english[] = {&BackupEn, &RestoreEn, &InstallerEn, &SettingsEn};
    static const Blocks* spanish[] = {&BackupEs, &RestoreEs, &InstallerEs, &SettingsEs};
    const int index = section < 0 || section > 3 ? 0 : section;
    return *(language == Language::Spanish ? spanish : english)[index];
}
