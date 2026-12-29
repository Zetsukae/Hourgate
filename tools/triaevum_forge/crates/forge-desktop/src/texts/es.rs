// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! Spanish (es): every message of `en.rs`, in the same order. Button and
//! page names quoted in sentences are this table's labels.

use super::Msg;

pub fn text(msg: &Msg) -> Option<String> {
    use Msg::*;
    #[allow(unreachable_patterns)]
    let fixed = match *msg {
        WindowTitle => return Some(format!("{}", super::LAUNCHER_NAME)),
        DialogTitle => "Hourgate",
        NavHome => "Inicio",
        NavEnhancements => "Gráficos y mods",
        NavData => "Partidas y copias",
        NavDiagnostics => "Ayuda",
        NavAbout => "Acerca de",
        Checking => "Comprobando los archivos del juego...",
        PickRom => "Instala tu juego",
        RomLabel => "Tu archivo del juego",
        Browse => "Examinar...",
        UseExtracted => "Usar en su lugar una carpeta con archivos extraídos...",
        WhatForgeNeeds => "¿Qué archivo necesito?",
        Subtitle => "Una copia del juego de Nintendo 3DS hecha a partir de tu propio cartucho, en un archivo .3ds o .cci. Debe estar descifrada: Hourgate no puede descifrarla por ti. El juego nunca se incluye ni se descarga. Si ya extrajiste el juego, también puedes elegir la carpeta con code.bin, exheader.bin y romfs.bin.",
        PreparingHeading => "Instalando el juego",
        PreparingElapsed { minutes, seconds } => return Some(format!("Tiempo transcurrido: {minutes}:{seconds:02}")),
        ProgressCount { done, total } => return Some(format!("{done} de {total}")),
        PreparingElsewhere => "El juego se está instalando en otra ventana",
        PreparingElsewhereBody => "Espera a que termine y pulsa «Volver a comprobar».",
        PrepareAgain => "Volver a instalar desde tu archivo del juego",
        UpdateHeading { installed, present } => return Some(format!("Hay una nueva versión de Hourwood ({installed} a {present})")),
        UpdateHeadingVersion { present } => return Some(format!("Hay una nueva versión de Hourwood ({present})")),
        UpdateHeadingPlain => "Hay una nueva versión de Hourwood",
        UpdateBody => "Pulsa «Actualizar» para usarla. No necesitas tu archivo del juego, y tus partidas y ajustes se conservan.",
        RepairBody => "«Reparar» repone lo que falta. Tus partidas y ajustes se conservan.",
        NeedsGameInputHeading => "Se necesita de nuevo tu archivo del juego",
        NeedsGameInputBody => "Faltan archivos del juego. Elige abajo tu archivo del juego y pulsa «Reparar».",
        Updating => "Instalando la actualización...",
        Repairing => "Reparando la instalación...",
        Updated { version, kept } => {
            let version = if version.is_empty() { String::new() } else { format!(" a la versión {version}") };
            let kept = if kept {
                "Se han conservado tus partidas guardadas y tus ajustes."
            } else {
                "Se han conservado tus partidas guardadas."
            };
            return Some(format!("Actualizado{version}. {kept}"));
        }
        Repaired { kept } => {
            let kept = if kept {
                "Se han conservado tus partidas guardadas y tus ajustes."
            } else {
                "Se han conservado tus partidas guardadas."
            };
            return Some(format!("Reparado. {kept}"));
        }
        AlreadyCurrent => "Esta instalación ya usa este paquete.",
        UpdateChanged { list } => return Some(format!("Cambios de la actualización: {list}")),
        RepairChanged { list } => return Some(format!("Cambios de la reparación: {list}")),
        ChangeCreated { file } => return Some(format!("{file} se ha creado con sus valores predeterminados")),
        ChangeStandardLayout => "se ha restablecido el diseño del HUD al perfil estándar",
        ChangeLanguage => "se ha seleccionado el idioma del juego que elegiste",
        ChangeRemoved { file } => return Some(format!("{file} se ha eliminado")),
        ChangeOther { file } => return Some(format!("{file} se ha modificado")),
        HudLayoutQuestion => "¿Restablecer el diseño del HUD al perfil estándar?",
        HudLayoutBody => {
            "Tu diseño del HUD es distinto del perfil estándar. «Conservar el mío» lo deja como está; «Usar el \
             estándar» cambia estos ajustes:"
        }
        HudLayoutField { name, yours, standard } => {
            return Some(format!("{name}: el tuyo {yours}, el estándar {standard}"))
        }
        ButtonKeepMine => "Conservar el mío",
        ButtonUseStandard => "Usar el estándar",
        DowngradeHeading => "¿Instalar un paquete más antiguo?",
        DowngradeBody { installed, present } => {
            return Some(format!(
                "Este paquete ({present}) es más antiguo que el instalado ({installed}). ¿Instalar la versión más \
                 antigua de todos modos?"
            ))
        }
        ButtonInstallOlder => "Instalar versión antigua",
        ButtonUpdateFromZip => "Actualizar desde un .zip descargado...",
        PickUpdateZipTitle => "Elige el ZIP de Hourwood descargado",
        CheckingUpdatePackage => "Comprobando el paquete de actualización...",
        ZipPreviewHeading { version } => return Some(format!("¿Actualizar a {version}?")),
        ZipPreviewBody { installed, version } => return Some(format!("Se sustituyen los archivos del programa Hourwood de esta instalación ({installed} pasa a ser {version}). Tus partidas guardadas, ajustes, estados guardados, mods y descargas se conservan. Hourgate se cierra durante la actualización y se vuelve a abrir al terminar.")),
        ZipSigned { key } => return Some(format!("Firmado por el editor de Hourwood (clave {key}).")),
        ZipUnsigned => "Atención: este paquete no está firmado por el editor de Hourwood. Solo se acepta porque la excepción para desarrolladores está activada.",
        ZipLocallyModified { list } => return Some(format!("Estos archivos del paquete se modificaron en este equipo y se sustituyen: {list}")),
        ButtonUpdateNow => "Actualizar",
        UpdateHandingOff => "Actualizando: Hourgate se cierra ahora y se vuelve a abrir cuando termine la actualización.",
        UpdateRolledBack { error } => return Some(format!("La actualización no terminó, así que se restauró la versión anterior. Tus partidas guardadas y tus ajustes se conservaron.\n\n{error}")),
        UpdateRefused { error } => return Some(format!("La actualización no empezó; no se cambió nada.\n\n{error}")),
        UpdateRecoveryNeeded { error } => return Some(format!("La actualización interrumpida no se pudo deshacer automáticamente. Elige «Reparar» para intentarlo de nuevo; «Jugar» sigue bloqueado hasta entonces.\n\n{error}")),
        UpdateRecovered => "La actualización interrumpida se deshizo; la versión anterior ha vuelto.",
        UpdateCompleted => "La actualización interrumpida se completó.",
        ShowDetails => "Mostrar detalles",
        HideDetails => "Ocultar detalles",
        Dismiss => "Descartar",
        HomeHdDownload { megabytes } => return Some(format!("También se descargan menús e iconos más nítidos ({megabytes} MB). Puedes desactivarlo en «Gráficos y mods».")),
        HomeHdReady => "Se incluyen menús e iconos más nítidos.",
        HomeHdOff => "Los menús e iconos más nítidos están desactivados. Puedes activarlos en «Gráficos y mods».",
        ButtonPrepare => "Instalar",
        ButtonPlay => "Jugar",
        ButtonCheckGame => "Comprobar el juego",
        ReadyTitle => "Listo para jugar",
        SetupIntro => "Solo se hace una vez.",
        SetupStepFile => "1. Elige tu archivo del juego",
        SetupFileHint => "Un archivo .3ds o .cci hecho a partir de tu propio cartucho.",
        SetupStepStart => "3. Pulsa «Instalar»",
        PreparingHint => "Solo se hace una vez y puede tardar varios minutos. Deja esta ventana abierta.",
        BackUpHint => "Guarda tus partidas y ajustes en un solo archivo .zip.",
        RestoreHint => "Recupera una copia que hiciste. Antes verás qué cambia.",
        ClearCacheHint => "Si la imagen parpadea o se ve mal.",
        RebuildHint => "Si el juego no arranca. Tarda varios minutos; las partidas se conservan.",
        RemoveGameHint => "Libera espacio en disco. Tus partidas se conservan.",
        UninstallHint => "Muestra qué borrar para quitar Hourwood.",
        CheckHint => "Busca archivos del juego que falten o estén dañados.",
        ReportSaveHint => "Un .zip para enviar con tu pregunta. Sin partidas ni archivos del juego.",
        ReportCopyHint => "Los mismos datos como texto, para pegarlos en un mensaje.",
        TechnicalDetails => "Detalles técnicos",
        MoreAbout => "Créditos y descarga manual",
        Advanced => "Para expertos",
        HdSummary => "Los corazones, botones, menús y mapas en alta resolución.",
        ModSummary => "Modelos más detallados para Link y sus objetos.",
        StatusPressButton { button } => return Some(format!("Pulsa «{button}» para continuar.")),
        ButtonUpdate => "Actualizar",
        ButtonRepair => "Reparar",
        ButtonCancel => "Cancelar",
        ButtonCheckInstallation => "Volver a comprobar",
        ButtonChooseRom => "Elegir archivo...",
        ButtonCopyDiagnostics => "Copiar informe",
        ButtonViewDiagnostics => "Abrir la ayuda",
        ButtonSupportedRevisions => "Versiones admitidas",
        ButtonDataPage => "Partidas y copias",
        ButtonRetry => "Reintentar",
        ButtonContinue => "Continuar",
        ButtonOk => "Aceptar",
        ButtonYes => "Sí",
        ButtonNo => "No",
        WindowMinimize => "Minimizar",
        WindowClose => "Cerrar",
        ButtonOpenFolder => "Abrir carpeta",
        StatusSelectRom => "Elige primero tu archivo del juego.",
        StatusChooseLanguage => "Elige el idioma y pulsa «Instalar».",
        StatusReady => "Listo para jugar.",
        StatusActionNeeded => "Algo necesita tu atención: mira Inicio.",
        StatusCancelled => "Instalación cancelada. Lo que ya había sigue funcionando.",
        StatusPreparingElsewhere => "El juego se está instalando en otra ventana.",
        LanguageSaved => "Idioma guardado. Se usará la próxima vez que inicies el juego.",
        NoLanguages => "Los idiomas de tu juego aparecen aquí cuando elijas el archivo.",
        GameLanguage => "Idioma del juego",
        Recognizing => "Leyendo tu archivo del juego...",
        RomNotRecognized => "Este archivo no sirve",
        ChooseLanguage => "2. Elige el idioma del juego",
        LanguageForInstall => "Puedes cambiarlo más tarde, aquí o en el juego.",
        LanguageInstalled => "El cambio se ve la próxima vez que inicies el juego.",
        RomRecognized { label } => return Some(format!("Juego encontrado: {label}")),
        LanguagesUnreadable { error } => {
            return Some(format!("Los idiomas del juego se leen durante la instalación. {error}"))
        }
        LanguageChosen { label } => return Some(format!("Idioma del juego para esta instalación: {label}.")),
        LanguageSettingsUnreadable { error } => {
            return Some(format!("No se pueden leer los ajustes de idioma del juego: {error}"))
        }
        Starting => "Iniciando la preparación del título...",
        DownloadingHdFirst => "Descargando las texturas HD antes de preparar el título...",
        DownloadingModFirst => "Descargando el mod activado antes de preparar el título...",
        DownloadAmount { done, total } => return Some(format!("Descargando las imágenes adicionales: {done} de {total} MB. Su servidor a veces va lento.")),
        ReadyDialog => return Some(format!("El título está listo. Ya puedes iniciar {}.", super::title_name())),
        CloseWhileBusy => "El juego aún se está instalando. ¿Cerrar de todos modos?",
        ConfirmCancel => "¿Detener la instalación? Lo que ya había sigue funcionando.",
        EnhancementsBody => "Marca lo que quieras y pulsa «Aplicar cambios». El juego también funciona sin nada de esto.",
        HdHeading => "Menús e iconos más nítidos (recomendado)",
        HdDescription { title, version, author, credits, license } => {
            return Some(format!(
                "{title} {version} de {author} (créditos: {credits}): texturas HD para el HUD, los menús y \
                 TopScreen, en el idioma del juego que elijas aquí o en el juego. Con licencia {license}: Hourgate \
                 no lo distribuye. Hourgate descarga el archivo original del autor desde GameBanana, lo verifica y lo \
                 guarda en tu carpeta de datos privada. Si la descarga no funciona, descarga el zip desde la página \
                 del mod y selecciónalo aquí. Gracias a RLG (M-1) por SingleScreen, el mod en el que se basa el \
                 TopScreen de Hourgate."
            ))
        }
        HdDownload => "Descargar ahora",
        SelectZip => "Seleccionar .zip...",
        SelectFolder => "Seleccionar carpeta extraída...",
        ModPage => "Página del mod",
        License => "Licencia",
        HdAutoDownload => "Usar los menús e iconos más nítidos",
        NotAvailable => "No disponible para esta versión del juego.",
        CheckingStored => "Comprobando los archivos guardados...",
        HdCheckFailed { error } => return Some(format!("No se pueden comprobar las texturas HD: {error}")),
        HdReady => "Descargado y listo para usar.",
        HdArchive => "Descargado y listo para usar.",
        HdMissingAuto { megabytes } => return Some(format!("Aún no se ha descargado ({megabytes} MB). Se descarga al pulsar «Instalar» o «Aplicar cambios».")),
        HdMissing => "Desactivado: el juego muestra sus menús e iconos originales.",
        ModHeading => "Mods opcionales",
        ModDescription { title, version, author, testing, tools, license } => {
            return Some(format!(
                "{title} {version} de {author}: modelos de mayor fidelidad para Link y sus objetos. Pruebas: \
                 {testing}. Herramientas: {tools}. Con licencia {license}: Hourgate no lo distribuye. Hourgate \
                 descarga el archivo original del autor desde GameBanana, lo verifica y lo aplica solo a tus datos \
                 locales del juego. Si la descarga no funciona, descarga el archivo desde la página del mod y \
                 selecciónalo aquí."
            ))
        }
        ModCheckbox { title } => return Some(format!("Usar {title}")),
        ModDownload => "Descargar ahora",
        SelectRar => "Seleccionar .rar...",
        ModSettingsUnreadable { error } => return Some(format!("No se pueden leer los ajustes del mod: {error}")),
        ModCheckFailed { error } => return Some(format!("No se pueden comprobar los archivos del mod: {error}")),
        ModMissingEnabled => "Aún no se ha descargado. Se descarga al pulsar «Instalar» o «Aplicar cambios».",
        ModOff => "Desactivado: el juego usa sus modelos originales.",
        ModOn => "Descargado y listo para usar.",
        ModOffKept => "Desactivado: el juego usa sus modelos originales. La descarga se conserva.",
        ApplyModChange => " Pulsa «Aplicar cambios» para aplicarlo.",
        HdDownloadFailed { error } => return Some(format!("Error al descargar las texturas HD: {error} El título se prepara con las texturas nativas. Descarga el zip desde la página del mod, selecciónalo con «Seleccionar .zip...» y aplica los cambios.")),
        ModDownloadFailed { error } => {
            return Some(format!(
                "Error al descargar el mod: {error} El título se prepara con los modelos nativos. Descarga el \
                 archivo desde la página del mod y selecciónalo con «Seleccionar .rar...»."
            ))
        }
        ManualHdFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nDescarga {archive} desde la página del mod ({page}) y selecciónalo con «Seleccionar \
                 .zip...»."
            ))
        }
        ManualModFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nDescarga {archive} desde la página del mod ({page}) y selecciónalo con «Seleccionar \
                 .rar...»."
            ))
        }
        VerifyingArchive => "Verificando el archivo seleccionado...",
        VerifyingTextures => "Verificando las texturas extraídas...",
        VerifyingFiles => "Verificando los archivos extraídos...",
        DownloadingHd => "Descargando las texturas HD...",
        DownloadingMod { title } => return Some(format!("Descargando {title}...")),
        HdReadyReinstall => "Texturas HD listas. Pulsa «Aplicar cambios» para usarlas.",
        ModReadyReinstall { title } => return Some(format!("{title} está listo. Pulsa «Aplicar cambios» para usarlo.")),
        HdArchiveApplied => "Archivo de texturas HD listo. Lo aplica esta instalación.",
        DownloadsFolderNote => {
            "Hourgate guarda en esta carpeta los archivos que descarga y una copia comprobada de cada archivo que \
             selecciones. Sin conexión, descarga el archivo desde la página del mod en cualquier dispositivo y \
             selecciónalo con los botones de arriba."
        }
        ModSettingSaveFailed { error } => return Some(format!("No se puede guardar el ajuste del mod: {error}")),
        RevisionsUnreadable { error } => {
            return Some(format!("No se pueden leer las revisiones del juego compatibles: {error}"))
        }
        PickRomTitle => "Elige tu archivo del juego (.3ds o .cci)",
        FilterRom => "ROM de Nintendo 3DS",
        Filter3ds => "Imagen 3DS",
        FilterCci => "Imagen CCI",
        PickExtractedTitle => "Selecciona los datos extraídos del título",
        PickArchive { name } => return Some(format!("Selecciona {name}")),
        PickArchiveFallbackHd => "Selecciona el zip del paquete de texturas",
        PickArchiveFallbackMod => "Selecciona el archivo",
        FilterTexturePack => "Archivo de paquete de texturas",
        PickFolder { title } => return Some(format!("Selecciona la carpeta extraída de {title}")),
        FilterModArchive => "Archivo del mod",
        DataBody => "Protege tus partidas o recupéralas.",
        DataFolder => "Carpeta de datos",
        ForgeLog => "Registro de Hourgate",
        DataYourFiles => "Dónde están tus archivos",
        DataEntryLabel { name } => {
            return Some(
                match name {
                    "save_data" => "Partidas guardadas",
                    "save_states" => "Estados guardados",
                    "save_states_default" => "Estados guardados que quedaron en la carpeta anterior",
                    "config" => "Ajustes",
                    "runtime_config" => "Archivo de ajustes del juego",
                    "topscreen_config" => "Diseño del HUD",
                    "controls_config" => "Controles",
                    "game_language" => "Idioma del juego",
                    "romfs_mods" => "Selección de mods",
                    "savestates_index" => "Lista de estados guardados",
                    "environments" => "Entornos",
                    "imgui_layout" => "Diseño de la ventana F1",
                    "imgui_layout_legacy" => "Diseño de la ventana F1 de una versión anterior",
                    "android_host_config" => "Ajustes de pantalla de Android",
                    "touch_preferences" => "Controles táctiles",
                    "texture_load" => "Tu paquete de texturas",
                    "texture_dump" => "Texturas volcadas",
                    "mods" => "Mods",
                    "downloads" => "Descargas",
                    "sources" => "Copia de tu archivo del juego",
                    "titles" => "El juego",
                    "cache" => "Caché de carga",
                    "shader_seeds" => "Caché gráfica de la instalación",
                    "interior_sun" => "Datos de iluminación de interiores",
                    "renderer_cache" => "Caché del renderizador",
                    "translator_cache" => "Caché del traductor",
                    "game_logs" => "Registros del juego",
                    "forge_logs" => "Registros de Hourgate",
                    "crash_dumps" => "Informes de fallos",
                    "android_diagnostics" => "Informes de inicio",
                    "texture_load_legacy" => "Paquete de texturas en la carpeta de Azahar",
                    "save_states_legacy" => "Estados guardados en la carpeta anterior",
                    "game_logs_legacy" => "Registros del juego en la carpeta anterior",
                    "crash_dumps_legacy" => "Informes de fallos en la carpeta anterior",
                    "active_title" => "Registro del juego instalado",
                    other => other,
                }
                .to_string(),
            )
        }
        DataCategoryHelp { category } => {
            return Some(
                match category {
                    "saves" => {
                        "Los archivos de guardado del propio juego, como en el cartucho. Siempre en tus copias de \
                         seguridad."
                    }
                    "save_states" => {
                        "Estados guardados (F5/F8 y el menú de estados guardados) con sus imágenes. Siempre en tus \
                         copias de seguridad."
                    }
                    "settings" => {
                        "Tus ajustes: gráficos, diseño del HUD, controles, idioma del juego y entornos, y el diseño \
                         de la ventana F1. Siempre en tus copias de seguridad."
                    }
                    "textures" => {
                        "Un paquete de texturas que añadiste tú y las texturas volcadas del juego. Tu paquete puede \
                         incluirse en una copia de seguridad; los volcados nunca se incluyen."
                    }
                    "enhancements" => {
                        "Mods y archivos descargados. Se pueden volver a descargar, así que una copia de seguridad \
                         solo los incluye si tú lo eliges."
                    }
                    "generated" => {
                        "Creado por Hourgate a partir de tu ROM. Nunca se incluye en una copia de seguridad: Hourgate lo \
                         vuelve a crear a partir de tu ROM, y no debe compartirse."
                    }
                    "logs" => {
                        "Registros e informes de fallos para solucionar problemas. Nunca se incluyen en una copia \
                         de seguridad; los usa «Diagnóstico»."
                    }
                    _ => "Archivos que usa Hourgate.",
                }
                .to_string(),
            )
        }
        DataNotCreated => "aún no creado",
        DataOriginDefault => "Ubicación predeterminada",
        DataOriginExplicit => "Elegida por ti",
        DataOriginLegacy => "Versión anterior",
        DataBackupInclude => "En todas las copias",
        DataBackupOptional => "En la copia si lo eliges",
        DataBackupExclude => "Sin copia de seguridad",
        ButtonWhatIsThis => "¿Qué es esto?",
        ButtonHideHelp => "Ocultar ayuda",
        DataActionsHeading => "Si algo va mal",
        ButtonBackUp => "Crear copia...",
        ButtonRestore => "Restaurar...",
        ButtonClearCache => "Vaciar caché gráfica",
        ButtonRebuild => "Reconstruir el juego",
        ButtonRemoveGame => "Quitar el juego...",
        ButtonUninstallHelp => "Cómo desinstalar",
        ButtonChooseBackupFile => "Elegir dónde guardar...",
        ButtonConfirmRestore => "Restaurar estos archivos",
        ButtonConfirmClear => "Borrar la caché",
        ButtonConfirmRebuild => "Reconstruir ahora",
        ButtonConfirmRemove => "Quitar el juego",
        ButtonRecover => "Terminar la recuperación",
        BackupPanelBody { files, size } => {
            return Some(format!(
                "Una copia de seguridad contiene tus partidas guardadas, estados guardados y ajustes: {files} \
                 archivos, {size}. Es un único archivo .zip que puedes guardar donde quieras."
            ))
        }
        BackupOptionalHeading => "Incluir también (no seleccionado de forma predeterminada):",
        BackupExcludedNote => "No se incluye: el juego en sí, las cachés y los registros. Hourgate los vuelve a crear cuando hace falta.",
        BackupDone { path, size } => return Some(format!("Copia de seguridad guardada ({size}): {path}")),
        FilterBackup => "Copia de seguridad de Hourgate",
        SaveBackupTitle => "Guardar la copia de seguridad",
        OpenBackupTitle => "Elige una copia de seguridad para restaurar",
        RestoreHeading { created, platform } => {
            return Some(format!("Copia de seguridad del {created}, hecha en {platform}"))
        }
        RestoreOtherPlatform { platform } => {
            return Some(format!(
                "Esta copia de seguridad se hizo en {platform}. Se restauran las partidas guardadas, los estados \
                 guardados, el diseño del HUD, el idioma del juego y los entornos; los ajustes de pantalla, de \
                 controles y de ventana se quedan como están aquí."
            ))
        }
        RestoreDifferentRevision => {
            "Esta copia de seguridad se hizo con una revisión del juego distinta de la instalada aquí."
        }
        RestoreUnavailable { path } => {
            return Some(format!(
                "Un ajuste de esta copia de seguridad indica una carpeta que no existe aquí; se queda como está: \
                 {path}"
            ))
        }
        RestoreKeptExisting { path } => {
            return Some(format!(
                "Un archivo de esta copia de seguridad no se restaura; se mantiene el que hay aquí: {path}"
            ))
        }
        RestoreGroupLine { label, replaced, added, removed } => {
            return Some(format!("{label}: {replaced} reemplazados, {added} añadidos, {removed} eliminados"))
        }
        RestoreKeptSettings { files } => return Some(format!("Estos ajustes se quedan como están aquí: {files}")),
        RestoreSkipped { labels } => return Some(format!("No se restaura aquí: {labels}")),
        RestoreSnapshotNote { path } => {
            return Some(format!(
                "Antes de cambiar nada, Hourgate copia cada archivo que reemplaza o elimina en una carpeta de \
                 restauración en {path}. Si la restauración se interrumpe, Hourgate vuelve a poner tus archivos \
                 anteriores antes de que puedas jugar."
            ))
        }
        RestoreDone { path } => return Some(format!("Restaurado. Los archivos reemplazados se conservan en {path}")),
        ClearCacheBody { size } => return Some(format!("Esto borra la caché gráfica ({size}). El juego la vuelve a crear; el próximo inicio puede tardar más.")),
        ClearCacheEmpty => "No hay caché gráfica que vaciar.",
        ClearCacheDone => "Se vació la caché gráfica.",
        RemoveGameBody { size } => return Some(format!("Esto borra el juego de este ordenador ({size}). Tus partidas y ajustes se quedan. Para volver a jugar necesitarás tu archivo del juego.")),
        RemoveGameKeep => "Tus mods y descargas también se quedan: no tendrás que volver a descargarlos.",
        RemoveGameDone => "Se quitó el juego. Elige tu archivo del juego en Inicio para volver a instalarlo.",
        RebuildBody { size } => return Some(format!("Esto vuelve a instalar el juego con los archivos que ya están en este ordenador ({size}). Tus partidas y ajustes se quedan. Puede tardar varios minutos.")),
        RebuildNoSource => "Faltan los archivos necesarios. Elige tu archivo del juego en Inicio para volver a instalarlo.",
        RebuildDone => "Se reconstruyó el juego.",
        UninstallWindows { path } => {
            return Some(format!(
                "Primero haz una copia de seguridad de tus archivos y después borra esta carpeta: {path}. No se \
                 instaló nada más en este equipo."
            ))
        }
        UninstallPortable { path } => {
            return Some(format!(
                "Primero haz una copia de seguridad de tus archivos y después borra esta carpeta: {path}"
            ))
        }
        UninstallAppImage { appimage, path } => {
            return Some(format!(
                "Primero haz una copia de seguridad de tus archivos. Después borra el AppImage ({appimage}) y, si \
                 ya no quieres tus partidas guardadas, esta carpeta: {path}"
            ))
        }
        UninstallFlatpak { id, path } => {
            return Some(format!(
                "Primero haz una copia de seguridad de tus archivos. Después ejecuta: flatpak uninstall {id}. Tus \
                 archivos se quedan en {path}; borra esa carpeta tú mismo si quieres."
            ))
        }
        UninstallMacApp { path } => {
            return Some(format!(
                "Primero haz una copia de tus archivos. Luego mueve Hourgate.app a la Papelera y, si ya no quieres \n                 tus partidas, borra esta carpeta: {path}"
            ))
        }
        UninstallAndroid { path } => {
            return Some(format!(
                "Primero exporta tus archivos. Al desinstalar la aplicación se elimina su almacenamiento propio, \
                 incluido {path}."
            ))
        }
        UninstallExternal => "Estas carpetas son tuyas, fuera de la instalación; Hourgate nunca las borra:",
        UninstallKeep => {
            "Si quizá vuelvas a instalar, conserva tus mods y descargas: así Hourgate no tiene que volver a \
             descargarlos."
        }
        PlatformName { code } => {
            return Some(
                match code {
                    "windows_portable" => "Windows",
                    "linux_portable" => "Linux",
                    "appimage" => "Linux (AppImage)",
                    "flatpak" => "Linux (Flatpak)",
                    "android" => "Android",
                    other => other,
                }
                .to_string(),
            )
        }
        DataGameRunning => {
            "Hourwood se está ejecutando. Cierra el juego para hacer copias de seguridad, restaurar o limpiar."
        }
        DataForgeRunning => "Otra ventana está trabajando en el juego. Espera a que termine.",
        DataRecoveryPending => {
            "Se interrumpió una restauración. Pulsa «Terminar la recuperación» para volver a poner tus archivos \
             anteriores; «Jugar» sigue bloqueado hasta entonces."
        }
        RecoveryDone => "Se ha deshecho la restauración interrumpida; tus archivos anteriores han vuelto.",
        DataLoading => "Buscando dónde están tus archivos...",
        DataBackingUp => "Haciendo copia de seguridad de tus archivos...",
        DataCheckingBackup => "Comprobando la copia de seguridad...",
        DataRestoring => "Restaurando tus archivos...",
        DataClearingCache => "Vaciando la caché gráfica...",
        DataRemovingGame => "Quitando el juego...",
        DataRebuilding => "Reconstruyendo el juego...",
        DataRecovering => "Deshaciendo la restauración interrumpida...",
        DiagnosticsBody => "¿Algo no funciona? Prueba en este orden.",
        StateLabel { state } => return Some(format!("El juego ahora: {state}")),
        Copied => "Copiado al portapapeles.",
        LastGameRun { started, seconds, meaning } => {
            return Some(format!("Última ejecución del juego: inicio {started}, duración {seconds} s, {meaning}."))
        }
        GameRunning => "El juego se está ejecutando.",
        NoGameRun => "El juego aún no se ha iniciado desde aquí.",
        CollectingDiagnostics => "Preparando el informe...",
        DiagnosticsFailed { error } => return Some(format!("No se pudo recopilar el diagnóstico: {error}")),
        GameLogFolder => "Registro del juego",
        BundleContents => {
            "«Guardar paquete de soporte...» escribe un zip con estos archivos, sin nombres de usuario ni carpetas \
             de instalación. Nunca contiene partidas guardadas, estados guardados, datos del juego ni archivos de \
             volcado de fallos."
        }
        BundleOmitted { name, reason } => return Some(format!("Omitido: {name} ({reason})")),
        ButtonSaveBundle => "Guardar un informe...",
        SaveBundleTitle => "Guardar el paquete de soporte",
        FilterZip => "Archivo zip",
        BundleSaved { path } => return Some(format!("Paquete de soporte guardado: {path}")),
        BundleFailed { error } => return Some(format!("No se pudo guardar el paquete de soporte: {error}")),
        SteamDeckHeading => "Steam Deck y mandos",
        SteamDeckBody => {
            "Hourgate funciona sin ratón: Tab y Mayús+Tab pasan de un control a otro, Intro activa el resaltado y Esc \
             cierra un diálogo. En Steam Deck, prepara el juego en el modo Escritorio y después añade el AppImage a \
             Steam como juego que no es de Steam (sin Proton). En su configuración del mando elige la plantilla de \
             Steam Input «Gamepad with Mouse Trackpad» (mando con trackpad como ratón): los joysticks y los botones \
             siguen siendo un mando para el juego, y el trackpad derecho mueve el puntero y hace clic, así que Hourgate \
             también se puede usar en el modo Juego."
        }
        Version { version } => return Some(format!("Versión {version}")),
        AboutBody => return Some(format!("{} ejecuta tu propia copia del juego en tu ordenador. Es software libre (Licencia Pública General de GNU, versión 3 o posterior) y no contiene archivos del juego.", super::title_name())),
        AboutCredits => "Hourwood es una versión modificada de TriAevum, de coccofresco y sus colaboradores; la mayor parte de lo que hace funcionar el juego es obra suya. La interfaz, la cámara, los controles, este lanzador y muchas correcciones son propios de Hourwood. Gracias a RLG (M-1), cuyo SingleScreen mostró el camino hacia una sola pantalla, y a chubbycubby por las imágenes HD de la interfaz y a Henriko Magnifico por los paquetes de texturas 4K, que puedes añadir.",
        SupportedRevisions => "Juegos compatibles",
        NoSupportedRevisions => "Este paquete no indica ninguna revisión del juego compatible.",
        ProjectPage => "Página del proyecto",
        UserGuide => "Guía del usuario",
        ForgeLanguage => "Idioma de este lanzador",
        ForgeLanguageNote => "El idioma del juego se elige en Inicio.",
        SelfUpdateHeading { version } => return Some(format!("Ya está aquí Hourgate {version}")),
        SelfUpdateBody { megabytes } => return Some(format!("Con un solo clic se actualizan Hourgate y los dos juegos ({megabytes} MB de descarga). Tus partidas y ajustes se conservan.")),
        SelfUpdateByHand => "Descárgala desde su página e instálala sobre esta. Tus partidas y ajustes se conservan.",
        ButtonSelfUpdate => "Actualizar Hourgate",
        ButtonSelfUpdatePage => "Abrir la página de descarga",
        SelfUpdateNews => "Novedades",
        SelfUpdateRunning => "Actualizando Hourgate",
        SelfUpdateDownload { done, total } => return Some(format!("Descargando: {done} de {total} MB")),
        SelfUpdateInstalling => "Instalando. Hourgate se cierra y se vuelve a abrir solo.",
        SelfUpdateDone { version } => return Some(format!("Hourgate ya es la versión {version}. Se han conservado tus partidas y ajustes.")),
        SelfUpdateFailed { error } => return Some(format!("No se pudo actualizar Hourgate. Tus partidas están a salvo y puedes intentarlo de nuevo.\n\n{error}")),
        SelfUpdateNoRoom { gigabytes } => return Some(format!("La actualización necesita {gigabytes} GB libres en el disco donde está Hourgate. Haz sitio y vuelve a intentarlo.")),
        SelfUpdateStop => "¿Detener la actualización? La próxima vez se descargará todo de nuevo.",
        SelfUpdateStopped => "Actualización detenida. No ha cambiado nada.",
        SelfUpdateCheckbox => "Buscar una versión nueva al abrir Hourgate",
        SelfUpdateCheckboxNote => "Solo pregunta a GitHub cuál es la última versión. No se descarga nada sin tu permiso.",
        StateOn => "Tu elección: activado",
        StateOff => "Tu elección: desactivado",
        StateApplied => "En uso en tu juego.",
        StateNotApplied => "No se usa en tu juego.",
        StateApplyPending => "Tu juego aún no tiene este cambio: pulsa «Aplicar cambios».",
        StateAppliedLater => "Se usará en cuanto el juego esté instalado.",
        HdPreferenceNotSaved { error } => return Some(format!("No se ha podido guardar la elección de la interfaz HD: {error}")),
        TexturesHeading => "Tu paquete de texturas",
        TexturesDescription => "Tu propio paquete de texturas de Azahar o Citra, en carpeta o .zip. Se copia: el original no cambia.",
        HenrikoHeading => "Texturas 4K de Henriko Magnifico",
        TexturesHenriko { game } => return Some(format!("Descarga el paquete de {game} desde la página de Henriko e importa aquí el .zip tal cual. La versión 1080p ocupa menos y va bien para una pantalla 1080p.")),
        ButtonHenriko => "Obtener el paquete 4K",
        TexturesImported { files } => return Some(format!("Importado: {files} archivos")),
        TexturesNone => "Importado: ningún paquete de texturas todavía",
        TexturesLoadCheckbox => "Usar mi paquete de texturas",
        TexturesApplied => "Aplicado: el juego lo carga al iniciarse",
        TexturesShadowedSettings => "No cargado: F1 > Materials > Texture packs indica otra carpeta (abajo).",
        TexturesShadowedEnvironment => "No cargado: la variable de entorno OOT3D_AZAHAR_LOAD_DIRECTORY indica otra carpeta (abajo).",
        TexturesShadowedAzahar => "No cargado: el juego sigue cargando el paquete de la carpeta de Azahar (abajo). Impórtalo para usar la carpeta de tu instalación.",
        TexturesOlderProfile => "Aún no cargado: pulsa «Aplicar cambios» para que el juego use esta carpeta.",
        TexturesLegacy => "Hay un paquete de texturas en la carpeta de Azahar. Impórtalo para conservarlo con esta instalación; el original se queda donde está.",
        ButtonUseThisFolder => "Usar la carpeta de la instalación",
        ButtonImportTextureFolder => "Importar carpeta...",
        ButtonImportTextureZip => "Importar .zip...",
        ButtonImportLegacy => "Importarlo",
        TexturesImporting => "Comprobando y copiando tu paquete de texturas...",
        TexturesChoosing => "Elige tu paquete de texturas en el diálogo...",
        TexturesImportDone { textures, files } => return Some(format!("Paquete de texturas importado: {textures} texturas en {files} archivos. «Cargar texturas personalizadas» está activado.")),
        TexturesImportOtherTitle { title } => return Some(format!("Se hizo para {title}; las texturas se reconocen por su contenido, así que también funciona aquí.")),
        TexturesOtherGame { made_for, game } => return Some(format!("Este paquete es para {made_for} y no sirve en {game}. No se ha cambiado nada. Elige {made_for} en Inicio e impórtalo allí.")),
        TexturesImportFailed { error } => return Some(format!("El paquete de texturas no se ha importado: {error}. Tu paquete anterior no ha cambiado.")),
        TexturesSettingsFailed { error } => return Some(format!("No se ha podido cambiar el ajuste de texturas: {error}")),
        TexturesFlatQuestion => "Este paquete no tiene una carpeta con el nombre de un juego. ¿Colocarlo igualmente en el juego instalado?",
        ButtonPlaceIt => "Colocarlo",
        PickTexturesFolder => "Selecciona la carpeta de tu paquete de texturas",
        PickTexturesZip => "Selecciona tu paquete de texturas (.zip)",
        CustomRomfsHeading => "Reemplazar archivos del juego (expertos)",
        CustomRomfsWarning => "Sin soporte: puede romper el juego; no lo cubre la asistencia.",
        CustomRomfsDescription => "Para tus propios experimentos: los archivos de esta carpeta sustituyen a los del juego con la misma ruta RomFS, por ejemplo actor/zelda_link_boy_new.zar. Solo se sustituyen archivos que el juego tiene; como máximo 4096 archivos de hasta 64 MB cada uno, 1 GB en total. Un triaevum-custom-romfs.json opcional puede dar nombre al conjunto. Hourwood nunca empaqueta ni comparte estos archivos.",
        CustomRomfsFiles { files } => return Some(format!("En la carpeta: {files} archivos")),
        CustomRomfsNamed { name, files } => return Some(format!("En la carpeta: {name}, {files} archivos")),
        CustomRomfsEmpty => "En la carpeta: nada todavía",
        CustomRomfsRejected { reason } => return Some(format!("No se puede usar: {reason}")),
        CustomRomfsFlagged { reason } => return Some(format!("Nota: {reason}")),
        CustomRomfsCheckbox => "Usar la carpeta RomFS personalizada",
        CustomRomfsConfirm => "¿Activar la carpeta RomFS personalizada? Sin soporte: puede romper el juego; no lo cubre la asistencia. Puedes desactivarla y volver a aplicar los cambios en cualquier momento.",
        ButtonTurnOn => "Activarla",
        CustomRomfsApplied { files } => return Some(format!("Aplicado: {files} archivos sustituyen a los del juego")),
        ApplyHeading => "Aplicar cambios",
        ApplyPending => "Has cambiado algo. Pulsa «Aplicar cambios» para usarlo en el juego.",
        ApplyCurrent => "Tu juego ya usa estas opciones.",
        ApplyNotInstalled => "Instala primero el juego en Inicio. Entonces se usarán tus opciones.",
        ButtonApplyChanges => "Aplicar cambios",
        HudLayoutPolicyAsk => "Has movido elementos de la pantalla del juego. Se te preguntará antes de cambiarlos.",
        ApplyingEnhancements => "Aplicando tus elecciones de mejoras...",
        ApplyChanged { list } => return Some(format!("Cambios de la aplicación: {list}")),
        EnhancementsLoading => "Leyendo el estado de las mejoras...",
        EnhancementsGameRunning => "El juego se está ejecutando: ciérralo para aplicar cambios o cambiar el ajuste de texturas.",
        EnhancementsStatusFailed { error } => return Some(format!("No se puede leer el estado de las mejoras: {error}")),
        SettingNotSaved { error } => return Some(format!("No se ha podido guardar el ajuste: {error}")),
        SavingSetting => "Guardando el ajuste...",
        DataInactive => "Sin uso",
        DataOldProfileNote => "Algunos archivos siguen en las carpetas de una versión anterior. Pulsa «Actualizar» o «Reparar» en Inicio, o «Aplicar cambios» en «Gráficos y mods», para usar las carpetas nuevas.",
        EnhancementsApplied { kept } => {
            let kept = if kept { "Se han conservado tus partidas guardadas y tus ajustes." } else { "Se han conservado tus partidas guardadas." };
            return Some(format!("Mejoras aplicadas. {kept}"));
        }
        ForgeLanguageNotSaved { error } => return Some(format!("No se ha podido guardar el idioma de Forge: {error}")),
        Size { value, power } => {
            let unit = match power {
                0 => "B",
                1 => "KB",
                2 => "MB",
                3 => "GB",
                _ => "TB",
            };
            return Some(format!("{} {unit}", value.replace('.', ",")));
        }
        GuiFailed { error } => {
            return Some(format!(
                "Error en la interfaz de Hourgate: {error}\n\nLa herramienta de línea de comandos \
                 triaevum-forge aún puede preparar títulos."
            ))
        }
        _ => return None,
    };
    Some(fixed.to_string())
}
