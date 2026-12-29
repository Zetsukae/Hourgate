// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! German (de): every message of `en.rs`, in the same order. Button and
//! page names quoted in sentences are this table's labels.

use super::Msg;

pub fn text(msg: &Msg) -> Option<String> {
    use Msg::*;
    #[allow(unreachable_patterns)]
    let fixed = match *msg {
        WindowTitle => return Some(format!("{}", super::LAUNCHER_NAME)),
        DialogTitle => "Hourgate",
        NavHome => "Start",
        NavEnhancements => "Grafik & Mods",
        NavData => "Spielstände",
        NavDiagnostics => "Hilfe",
        NavAbout => "Info",
        Checking => "Die Spieldateien werden geprüft...",
        PickRom => "Richte dein Spiel ein",
        RomLabel => "Deine Spieldatei",
        Browse => "Durchsuchen...",
        UseExtracted => "Stattdessen einen Ordner mit entpackten Dateien verwenden...",
        WhatForgeNeeds => "Welche Datei brauche ich?",
        Subtitle => "Eine Kopie des Nintendo-3DS-Spiels von deinem eigenen Modul, als .3ds- oder .cci-Datei. Sie muss entschlüsselt sein: Hourgate kann das nicht für dich tun. Das Spiel selbst wird nie mitgeliefert oder heruntergeladen. Hast du das Spiel schon entpackt, kannst du auch den Ordner mit code.bin, exheader.bin und romfs.bin wählen.",
        PreparingHeading => "Das Spiel wird eingerichtet",
        PreparingElapsed { minutes, seconds } => return Some(format!("Verstrichen: {minutes}:{seconds:02}")),
        ProgressCount { done, total } => return Some(format!("{done} von {total}")),
        PreparingElsewhere => "Das Spiel wird in einem anderen Fenster eingerichtet",
        PreparingElsewhereBody => "Warte, bis es fertig ist, dann „Erneut prüfen“.",
        PrepareAgain => "Erneut aus deiner Spieldatei einrichten",
        UpdateHeading { installed, present } => return Some(format!("Eine neue Version von Hourwood ist da ({installed} auf {present})")),
        UpdateHeadingVersion { present } => return Some(format!("Eine neue Version von Hourwood ist da ({present})")),
        UpdateHeadingPlain => "Eine neue Version von Hourwood ist da",
        UpdateBody => "Mit „Aktualisieren“ verwendest du sie. Deine Spieldatei brauchst du nicht; Spielstände und Einstellungen bleiben erhalten.",
        RepairBody => "„Reparieren“ stellt wieder her, was fehlt. Spielstände und Einstellungen bleiben erhalten.",
        NeedsGameInputHeading => "Deine Spieldatei wird noch einmal gebraucht",
        NeedsGameInputBody => "Einige Dateien des Spiels fehlen. Wähle unten deine Spieldatei, dann „Reparieren“.",
        Updating => "Die Aktualisierung wird installiert...",
        Repairing => "Die Installation wird repariert...",
        Updated { version, kept } => {
            let version = if version.is_empty() { String::new() } else { format!(" auf {version}") };
            let kept = if kept {
                "Deine Spielstände und Einstellungen wurden beibehalten."
            } else {
                "Deine Spielstände wurden beibehalten."
            };
            return Some(format!("Aktualisiert{version}. {kept}"));
        }
        Repaired { kept } => {
            let kept = if kept {
                "Deine Spielstände und Einstellungen wurden beibehalten."
            } else {
                "Deine Spielstände wurden beibehalten."
            };
            return Some(format!("Repariert. {kept}"));
        }
        AlreadyCurrent => "Diese Installation verwendet bereits dieses Paket.",
        UpdateChanged { list } => return Some(format!("Durch die Aktualisierung geändert: {list}")),
        RepairChanged { list } => return Some(format!("Durch die Reparatur geändert: {list}")),
        ChangeCreated { file } => return Some(format!("{file} wurde mit Standardwerten erstellt")),
        ChangeStandardLayout => "das HUD-Layout wurde auf das Standardprofil zurückgesetzt",
        ChangeLanguage => "die von dir gewählte Spielsprache wurde eingestellt",
        ChangeRemoved { file } => return Some(format!("{file} wurde entfernt")),
        ChangeOther { file } => return Some(format!("{file} wurde geändert")),
        HudLayoutQuestion => "HUD-Layout auf das Standardprofil zurücksetzen?",
        HudLayoutBody => {
            "Dein HUD-Layout weicht vom Standardprofil ab. „Meins behalten“ lässt es, wie es ist; „Standard \
             verwenden“ ändert diese Einstellungen:"
        }
        HudLayoutField { name, yours, standard } => return Some(format!("{name}: deins {yours}, Standard {standard}")),
        ButtonKeepMine => "Meins behalten",
        ButtonUseStandard => "Standard verwenden",
        DowngradeHeading => "Älteres Paket installieren?",
        DowngradeBody { installed, present } => {
            return Some(format!(
                "Dieses Paket ({present}) ist älter als das installierte ({installed}). Die ältere Version trotzdem \
                 installieren?"
            ))
        }
        ButtonInstallOlder => "Ältere Version installieren",
        ButtonUpdateFromZip => "Aus einer heruntergeladenen .zip aktualisieren...",
        PickUpdateZipTitle => "Heruntergeladene Hourwood-ZIP-Datei auswählen",
        CheckingUpdatePackage => "Aktualisierungspaket wird geprüft...",
        ZipPreviewHeading { version } => return Some(format!("Auf {version} aktualisieren?")),
        ZipPreviewBody { installed, version } => return Some(format!("Die Hourwood-Programmdateien dieser Installation werden ersetzt ({installed} wird zu {version}). Spielstände, Einstellungen, Speicherstände, Mods und Downloads bleiben erhalten. Hourgate schließt sich während der Aktualisierung und öffnet sich danach wieder.")),
        ZipSigned { key } => return Some(format!("Vom Hourwood-Herausgeber signiert (Schlüssel {key}).")),
        ZipUnsigned => "Achtung: Dieses Paket ist nicht vom Hourwood-Herausgeber signiert. Es wird nur angenommen, weil die Entwickler-Ausnahme aktiv ist.",
        ZipLocallyModified { list } => return Some(format!("Diese Paketdateien wurden auf diesem Computer geändert und werden ersetzt: {list}")),
        ButtonUpdateNow => "Aktualisieren",
        UpdateHandingOff => "Aktualisierung läuft: Hourgate schließt sich jetzt und öffnet sich wieder, wenn die Aktualisierung fertig ist.",
        UpdateRolledBack { error } => return Some(format!("Die Aktualisierung wurde nicht abgeschlossen, daher wurde die vorherige Version wiederhergestellt. Spielstände und Einstellungen sind erhalten geblieben.\n\n{error}")),
        UpdateRefused { error } => return Some(format!("Die Aktualisierung hat nicht begonnen; nichts wurde geändert.\n\n{error}")),
        UpdateRecoveryNeeded { error } => return Some(format!("Die unterbrochene Aktualisierung konnte nicht automatisch rückgängig gemacht werden. Wähle „Reparieren“, um es erneut zu versuchen; „Spielen“ bleibt bis dahin gesperrt.\n\n{error}")),
        UpdateRecovered => "Die unterbrochene Aktualisierung wurde rückgängig gemacht; die vorherige Version ist wieder da.",
        UpdateCompleted => "Die unterbrochene Aktualisierung wurde abgeschlossen.",
        ShowDetails => "Details anzeigen",
        HideDetails => "Details ausblenden",
        Dismiss => "Schließen",
        HomeHdDownload { megabytes } => return Some(format!("Schärfere Menüs und Symbole werden mit heruntergeladen ({megabytes} MB). Unter „Grafik & Mods“ kannst du das ausschalten.")),
        HomeHdReady => "Schärfere Menüs und Symbole sind dabei.",
        HomeHdOff => "Schärfere Menüs und Symbole sind aus. Unter „Grafik & Mods“ kannst du sie einschalten.",
        ButtonPrepare => "Einrichten",
        ButtonPlay => "Spielen",
        ButtonCheckGame => "Spiel prüfen",
        ReadyTitle => "Bereit zum Spielen",
        SetupIntro => "Das machst du nur einmal.",
        SetupStepFile => "1. Wähle deine Spieldatei",
        SetupFileHint => "Eine .3ds- oder .cci-Datei von deinem eigenen Modul.",
        SetupStepStart => "3. Drücke „Einrichten“",
        PreparingHint => "Das geschieht nur einmal und kann einige Minuten dauern. Lass dieses Fenster bitte offen.",
        BackUpHint => "Packt deine Spielstände und Einstellungen in eine .zip-Datei.",
        RestoreHint => "Spielt eine Sicherung wieder ein. Du siehst vorher, was sich ändert.",
        ClearCacheHint => "Wenn das Bild flackert oder falsch aussieht.",
        RebuildHint => "Wenn das Spiel nicht startet. Dauert einige Minuten; Spielstände bleiben.",
        RemoveGameHint => "Schafft Speicherplatz. Deine Spielstände bleiben.",
        UninstallHint => "Zeigt, was du löschen musst, um Hourwood zu entfernen.",
        CheckHint => "Sucht nach fehlenden oder beschädigten Spieldateien.",
        ReportSaveHint => "Eine .zip für deine Frage. Ohne Spielstände und ohne Spieldateien.",
        ReportCopyHint => "Dieselben Angaben als Text, zum Einfügen in eine Nachricht.",
        TechnicalDetails => "Technische Details",
        MoreAbout => "Mitwirkende und manueller Download",
        Advanced => "Für Experten",
        HdSummary => "Herzen, Tasten, Menüs und Karten in hoher Auflösung.",
        ModSummary => "Detailliertere Modelle für Link und seine Gegenstände.",
        StatusPressButton { button } => return Some(format!("Drücke „{button}“, um fortzufahren.")),
        ButtonUpdate => "Aktualisieren",
        ButtonRepair => "Reparieren",
        ButtonCancel => "Abbrechen",
        ButtonCheckInstallation => "Erneut prüfen",
        ButtonChooseRom => "Spieldatei wählen...",
        ButtonCopyDiagnostics => "Bericht kopieren",
        ButtonViewDiagnostics => "Hilfe öffnen",
        ButtonSupportedRevisions => "Unterstützte Versionen",
        ButtonDataPage => "Spielstände",
        ButtonRetry => "Erneut versuchen",
        ButtonContinue => "Weiter",
        ButtonOk => "OK",
        ButtonYes => "Ja",
        ButtonNo => "Nein",
        WindowMinimize => "Minimieren",
        WindowClose => "Schließen",
        ButtonOpenFolder => "Ordner öffnen",
        StatusSelectRom => "Wähle zuerst deine Spieldatei.",
        StatusChooseLanguage => "Wähle die Sprache, dann „Einrichten“.",
        StatusReady => "Bereit zum Spielen.",
        StatusActionNeeded => "Etwas braucht deine Aufmerksamkeit: siehe Start.",
        StatusCancelled => "Einrichtung abgebrochen. Was vorher da war, funktioniert weiter.",
        StatusPreparingElsewhere => "Das Spiel wird in einem anderen Fenster eingerichtet.",
        LanguageSaved => "Sprache gespeichert. Sie gilt beim nächsten Spielstart.",
        NoLanguages => "Die Sprachen deines Spiels erscheinen hier, sobald du die Datei gewählt hast.",
        GameLanguage => "Spielsprache",
        Recognizing => "Deine Spieldatei wird gelesen...",
        RomNotRecognized => "Diese Datei funktioniert nicht",
        ChooseLanguage => "2. Wähle die Spielsprache",
        LanguageForInstall => "Du kannst sie später hier oder im Spiel ändern.",
        LanguageInstalled => "Eine Änderung gilt beim nächsten Spielstart.",
        RomRecognized { label } => return Some(format!("Spiel gefunden: {label}")),
        LanguagesUnreadable { error } => {
            return Some(format!("Die Spielsprachen werden während der Installation gelesen. {error}"))
        }
        LanguageChosen { label } => return Some(format!("Spielsprache für diese Installation: {label}.")),
        LanguageSettingsUnreadable { error } => {
            return Some(format!("Die Einstellungen der Spielsprache können nicht gelesen werden: {error}"))
        }
        Starting => "Die Vorbereitung des Spiels wird gestartet...",
        DownloadingHdFirst => "Die HD-Texturen werden vor der Vorbereitung des Spiels heruntergeladen...",
        DownloadingModFirst => "Die aktivierte Mod wird vor der Vorbereitung des Spiels heruntergeladen...",
        DownloadAmount { done, total } => return Some(format!("Zusätzliche Bilder werden geladen: {done} von {total} MB. Der Server ist manchmal langsam.")),
        ReadyDialog => return Some(format!("Das Spiel ist bereit. Du kannst {} jetzt starten.", super::title_name())),
        CloseWhileBusy => "Das Spiel wird noch eingerichtet. Trotzdem schließen?",
        ConfirmCancel => "Einrichtung abbrechen? Was vorher da war, funktioniert weiter.",
        EnhancementsBody => "Hake an, was du möchtest, dann „Änderungen anwenden“. Das Spiel läuft auch ohne.",
        HdHeading => "Schärfere Menüs und Symbole (empfohlen)",
        HdDescription { title, version, author, credits, license } => {
            return Some(format!(
                "{title} {version} von {author} (Credits: {credits}): HD-Texturen für das HUD, die Menüs und \
                 TopScreen, in der Spielsprache, die du hier oder im Spiel wählst. Lizenz: {license}; Hourgate liefert \
                 sie nicht mit. Hourgate lädt das Originalarchiv des Autors von GameBanana herunter, prüft es und \
                 bewahrt es in deinem privaten Datenordner auf. Falls der Download nicht funktioniert, lade die \
                 ZIP-Datei von der Mod-Seite herunter und wähle sie hier aus. Danke an RLG (M-1) für SingleScreen, \
                 die Mod, auf der TopScreen von Hourgate basiert."
            ))
        }
        HdDownload => "Jetzt herunterladen",
        SelectZip => ".zip auswählen...",
        SelectFolder => "Extrahierten Ordner wählen...",
        ModPage => "Mod-Seite",
        License => "Lizenz",
        HdAutoDownload => "Schärfere Menüs und Symbole verwenden",
        NotAvailable => "Für diese Version des Spiels nicht verfügbar.",
        CheckingStored => "Die gespeicherten Dateien werden geprüft...",
        HdCheckFailed { error } => return Some(format!("Die HD-Texturen können nicht geprüft werden: {error}")),
        HdReady => "Heruntergeladen und bereit.",
        HdArchive => "Heruntergeladen und bereit.",
        HdMissingAuto { megabytes } => return Some(format!("Noch nicht heruntergeladen ({megabytes} MB). Das geschieht mit „Einrichten“ oder „Änderungen anwenden“.")),
        HdMissing => "Aus: Das Spiel zeigt seine ursprünglichen Menüs und Symbole.",
        ModHeading => "Optionale Mods",
        ModDescription { title, version, author, testing, tools, license } => {
            return Some(format!(
                "{title} {version} von {author}: detailliertere Modelle für Link und seine Gegenstände. Tests: \
                 {testing}. Werkzeuge: {tools}. Lizenz: {license}; Hourgate liefert sie nicht mit. Hourgate lädt das \
                 Originalarchiv des Autors von GameBanana herunter, prüft es und wendet es nur auf deine lokalen \
                 Spieldaten an. Falls der Download nicht funktioniert, lade das Archiv von der Mod-Seite herunter und \
                 wähle es hier aus."
            ))
        }
        ModCheckbox { title } => return Some(format!("{title} verwenden")),
        ModDownload => "Jetzt herunterladen",
        SelectRar => ".rar auswählen...",
        ModSettingsUnreadable { error } => {
            return Some(format!("Die Mod-Einstellungen können nicht gelesen werden: {error}"))
        }
        ModCheckFailed { error } => return Some(format!("Die Mod-Dateien können nicht geprüft werden: {error}")),
        ModMissingEnabled => "Noch nicht heruntergeladen. Das geschieht mit „Einrichten“ oder „Änderungen anwenden“.",
        ModOff => "Aus: Das Spiel verwendet seine ursprünglichen Modelle.",
        ModOn => "Heruntergeladen und bereit.",
        ModOffKept => "Aus: Das Spiel verwendet seine ursprünglichen Modelle. Der Download bleibt erhalten.",
        ApplyModChange => " Drücke „Änderungen anwenden“, um sie anzuwenden.",
        HdDownloadFailed { error } => return Some(format!("Download der HD-Texturen fehlgeschlagen: {error} Das Spiel wird mit den nativen Texturen vorbereitet. Lade die ZIP-Datei von der Mod-Seite herunter, wähle sie mit „.zip auswählen...“ aus und wende dann die Änderungen an.")),
        ModDownloadFailed { error } => {
            return Some(format!(
                "Download der Mod fehlgeschlagen: {error} Das Spiel wird mit den nativen Modellen vorbereitet. Lade \
                 das Archiv von der Mod-Seite herunter und wähle es mit „.rar auswählen...“ aus."
            ))
        }
        ManualHdFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nLade {archive} von der Mod-Seite ({page}) herunter und wähle es mit „.zip \
                 auswählen...“ aus."
            ))
        }
        ManualModFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nLade {archive} von der Mod-Seite ({page}) herunter und wähle es mit „.rar \
                 auswählen...“ aus."
            ))
        }
        VerifyingArchive => "Das ausgewählte Archiv wird geprüft...",
        VerifyingTextures => "Die extrahierten Texturen werden geprüft...",
        VerifyingFiles => "Die extrahierten Dateien werden geprüft...",
        DownloadingHd => "Die HD-Texturen werden heruntergeladen...",
        DownloadingMod { title } => return Some(format!("{title} wird heruntergeladen...")),
        HdReadyReinstall => "HD-Texturen bereit. Drücke „Änderungen anwenden“, um sie zu verwenden.",
        ModReadyReinstall { title } => return Some(format!("{title} ist bereit. Drücke „Änderungen anwenden“, um es zu verwenden.")),
        HdArchiveApplied => "HD-Texturarchiv bereit. Es wird von dieser Installation angewendet.",
        DownloadsFolderNote => {
            "Hourgate bewahrt in diesem Ordner die heruntergeladenen Archive auf und eine geprüfte Kopie jedes \
             Archivs, das du auswählst. Ohne Netzwerk lade das Archiv auf einem beliebigen Gerät von der Mod-Seite \
             herunter und wähle es mit den Schaltflächen oben aus."
        }
        ModSettingSaveFailed { error } => {
            return Some(format!("Die Mod-Einstellung kann nicht gespeichert werden: {error}"))
        }
        RevisionsUnreadable { error } => {
            return Some(format!("Die unterstützten Spielrevisionen können nicht gelesen werden: {error}"))
        }
        PickRomTitle => "Wähle deine Spieldatei (.3ds oder .cci)",
        FilterRom => "Nintendo 3DS-ROM",
        Filter3ds => "3DS-Abbild",
        FilterCci => "CCI-Abbild",
        PickExtractedTitle => "Extrahierte Spieldaten auswählen",
        PickArchive { name } => return Some(format!("{name} auswählen")),
        PickArchiveFallbackHd => "ZIP-Datei des Texturpakets auswählen",
        PickArchiveFallbackMod => "Archiv auswählen",
        FilterTexturePack => "Texturpaket-Archiv",
        PickFolder { title } => return Some(format!("Extrahierten Ordner von {title} auswählen")),
        FilterModArchive => "Mod-Archiv",
        DataBody => "Sichere deine Spielstände oder stelle sie wieder her.",
        DataFolder => "Datenordner",
        ForgeLog => "Hourgate-Protokoll",
        DataYourFiles => "Wo deine Dateien liegen",
        DataEntryLabel { name } => {
            return Some(
                match name {
                    "save_data" => "Spielstände",
                    "save_states" => "Speicherstände",
                    "save_states_default" => "Im früheren Ordner verbliebene Speicherstände",
                    "config" => "Einstellungen",
                    "runtime_config" => "Datei der Spieleinstellungen",
                    "topscreen_config" => "HUD-Layout",
                    "controls_config" => "Steuerung",
                    "game_language" => "Spielsprache",
                    "romfs_mods" => "Mod-Auswahl",
                    "savestates_index" => "Liste der Speicherstände",
                    "environments" => "Umgebungen",
                    "imgui_layout" => "Layout des F1-Fensters",
                    "imgui_layout_legacy" => "Layout des F1-Fensters einer älteren Version",
                    "android_host_config" => "Android-Anzeigeeinstellungen",
                    "touch_preferences" => "Touch-Steuerung",
                    "texture_load" => "Dein Texturpaket",
                    "texture_dump" => "Ausgelesene Texturen",
                    "mods" => "Mods",
                    "downloads" => "Downloads",
                    "sources" => "Kopie deiner Spieldatei",
                    "titles" => "Das Spiel",
                    "cache" => "Lade-Cache",
                    "shader_seeds" => "Grafik-Cache der Einrichtung",
                    "interior_sun" => "Daten der Innenraumbeleuchtung",
                    "renderer_cache" => "Renderer-Cache",
                    "translator_cache" => "Übersetzer-Cache",
                    "game_logs" => "Spielprotokolle",
                    "forge_logs" => "Hourgate-Protokolle",
                    "crash_dumps" => "Absturzberichte",
                    "android_diagnostics" => "Startberichte",
                    "texture_load_legacy" => "Texturpaket im Azahar-Ordner",
                    "save_states_legacy" => "Speicherstände im früheren Ordner",
                    "game_logs_legacy" => "Spielprotokolle im früheren Ordner",
                    "crash_dumps_legacy" => "Absturzberichte im früheren Ordner",
                    "active_title" => "Eintrag des installierten Spiels",
                    other => other,
                }
                .to_string(),
            )
        }
        DataCategoryHelp { category } => {
            return Some(
                match category {
                    "saves" => {
                        "Die eigenen Spielstanddateien des Spiels, wie auf der Spielkarte. Immer in deinen Sicherungen."
                    }
                    "save_states" => {
                        "Speicherstände (F5/F8 und das Speicherstand-Menü) mit ihren Bildern. Immer in deinen \
                         Sicherungen."
                    }
                    "settings" => {
                        "Deine Einstellungen: Grafik, HUD-Layout, Steuerung, Spielsprache und Umgebungen sowie das \
                         Layout des F1-Fensters. Immer in deinen Sicherungen."
                    }
                    "textures" => {
                        "Ein Texturpaket, das du selbst hinzugefügt hast, und aus dem Spiel ausgelesene Texturen. Dein \
                         Paket kann in eine Sicherung aufgenommen werden; ausgelesene Texturen werden nie gesichert."
                    }
                    "enhancements" => {
                        "Mods und heruntergeladene Archive. Sie können erneut heruntergeladen werden, daher enthält \
                         eine Sicherung sie nur, wenn du das auswählst."
                    }
                    "generated" => {
                        "Von Hourgate aus deinem ROM erstellt. Wird nie gesichert: Hourgate erstellt es erneut aus deinem \
                         ROM, und es darf nicht weitergegeben werden."
                    }
                    "logs" => {
                        "Protokolle und Absturzberichte zur Fehlersuche. Werden nie gesichert; „Diagnose“ verwendet \
                         sie."
                    }
                    _ => "Dateien, die Hourgate verwendet.",
                }
                .to_string(),
            )
        }
        DataNotCreated => "noch nicht erstellt",
        DataOriginDefault => "Standardort",
        DataOriginExplicit => "Von dir festgelegt",
        DataOriginLegacy => "Ältere Version",
        DataBackupInclude => "In jeder Sicherung",
        DataBackupOptional => "In einer Sicherung, wenn du es auswählst",
        DataBackupExclude => "Wird nicht gesichert",
        ButtonWhatIsThis => "Was ist das?",
        ButtonHideHelp => "Hilfe ausblenden",
        DataActionsHeading => "Wenn etwas nicht klappt",
        ButtonBackUp => "Sichern...",
        ButtonRestore => "Wiederherstellen...",
        ButtonClearCache => "Grafik-Cache leeren",
        ButtonRebuild => "Spiel neu aufbauen",
        ButtonRemoveGame => "Spiel entfernen...",
        ButtonUninstallHelp => "Deinstallieren",
        ButtonChooseBackupFile => "Speicherort wählen...",
        ButtonConfirmRestore => "Diese Dateien wiederherstellen",
        ButtonConfirmClear => "Cache leeren",
        ButtonConfirmRebuild => "Jetzt neu erstellen",
        ButtonConfirmRemove => "Spiel entfernen",
        ButtonRecover => "Dateien zurückholen",
        BackupPanelBody { files, size } => {
            return Some(format!(
                "Eine Sicherung enthält deine Spielstände, Speicherstände und Einstellungen: {files} Dateien, {size}. \
                 Sie ist eine einzige .zip-Datei, die du überall aufbewahren kannst."
            ))
        }
        BackupOptionalHeading => "Zusätzlich aufnehmen (standardmäßig nicht ausgewählt):",
        BackupExcludedNote => "Nicht enthalten: das Spiel selbst, Caches und Protokolle. Hourgate legt sie bei Bedarf neu an.",
        BackupDone { path, size } => return Some(format!("Sicherung gespeichert ({size}): {path}")),
        FilterBackup => "Hourgate-Sicherung",
        SaveBackupTitle => "Sicherung speichern",
        OpenBackupTitle => "Sicherung zum Wiederherstellen wählen",
        RestoreHeading { created, platform } => {
            return Some(format!("Sicherung vom {created}, erstellt auf {platform}"))
        }
        RestoreOtherPlatform { platform } => {
            return Some(format!(
                "Diese Sicherung wurde auf {platform} erstellt. Spielstände, Speicherstände, das HUD-Layout, die \
                 Spielsprache und die Umgebungen werden wiederhergestellt; Anzeige-, Steuerungs- und \
                 Fenstereinstellungen bleiben, wie sie hier sind."
            ))
        }
        RestoreDifferentRevision => {
            "Diese Sicherung wurde mit einer anderen Spielrevision erstellt als der hier installierten."
        }
        RestoreUnavailable { path } => {
            return Some(format!(
                "Eine Einstellung in dieser Sicherung nennt einen Ordner, den es hier nicht gibt; sie bleibt, wie sie \
                 ist: {path}"
            ))
        }
        RestoreKeptExisting { path } => {
            return Some(format!(
                "Eine Datei dieser Sicherung wird nicht wiederhergestellt, die hiesige bleibt: {path}"
            ))
        }
        RestoreGroupLine { label, replaced, added, removed } => {
            return Some(format!("{label}: {replaced} ersetzt, {added} hinzugefügt, {removed} entfernt"))
        }
        RestoreKeptSettings { files } => {
            return Some(format!("Diese Einstellungen bleiben, wie sie hier sind: {files}"))
        }
        RestoreSkipped { labels } => return Some(format!("Hier nicht wiederhergestellt: {labels}")),
        RestoreSnapshotNote { path } => {
            return Some(format!(
                "Bevor sich etwas ändert, kopiert Hourgate jede Datei, die ersetzt oder entfernt wird, in einen \
                 Wiederherstellungsordner in {path}. Wird die Wiederherstellung unterbrochen, legt Hourgate deine \
                 vorherigen Dateien zurück, bevor du spielen kannst."
            ))
        }
        RestoreDone { path } => {
            return Some(format!("Wiederhergestellt. Die ersetzten Dateien werden aufbewahrt in {path}"))
        }
        ClearCacheBody { size } => return Some(format!("Das löscht den Grafik-Cache ({size}). Das Spiel legt ihn neu an; der nächste Start kann länger dauern.")),
        ClearCacheEmpty => "Es gibt keinen Grafik-Cache zu leeren.",
        ClearCacheDone => "Der Grafik-Cache wurde geleert.",
        RemoveGameBody { size } => return Some(format!("Das löscht das Spiel von diesem Computer ({size}). Spielstände und Einstellungen bleiben. Um wieder zu spielen, brauchst du deine Spieldatei.")),
        RemoveGameKeep => "Auch deine Mods und Downloads bleiben, du musst sie nicht neu laden.",
        RemoveGameDone => "Das Spiel wurde entfernt. Wähle unter Start deine Spieldatei, um es wieder einzurichten.",
        RebuildBody { size } => return Some(format!("Das richtet das Spiel aus den Dateien auf diesem Computer neu ein ({size}). Spielstände und Einstellungen bleiben. Es kann einige Minuten dauern.")),
        RebuildNoSource => "Die nötigen Dateien fehlen. Wähle unter Start deine Spieldatei, um das Spiel neu einzurichten.",
        RebuildDone => "Das Spiel wurde neu aufgebaut.",
        UninstallWindows { path } => {
            return Some(format!(
                "Sichere zuerst deine Dateien und lösche dann diesen Ordner: {path}. Sonst wurde nichts auf diesem \
                 Computer installiert."
            ))
        }
        UninstallPortable { path } => {
            return Some(format!("Sichere zuerst deine Dateien und lösche dann diesen Ordner: {path}"))
        }
        UninstallAppImage { appimage, path } => {
            return Some(format!(
                "Sichere zuerst deine Dateien. Lösche dann das AppImage ({appimage}) und, wenn du deine Spielstände \
                 nicht mehr brauchst, diesen Ordner: {path}"
            ))
        }
        UninstallFlatpak { id, path } => {
            return Some(format!(
                "Sichere zuerst deine Dateien. Führe dann aus: flatpak uninstall {id}. Deine Dateien bleiben in \
                 {path}; lösche diesen Ordner selbst, wenn du willst."
            ))
        }
        UninstallMacApp { path } => {
            return Some(format!(
                "Sichere zuerst deine Dateien. Lege dann Hourgate.app in den Papierkorb und lösche, wenn du deine \n                 Spielstände nicht mehr brauchst, diesen Ordner: {path}"
            ))
        }
        UninstallAndroid { path } => {
            return Some(format!(
                "Exportiere zuerst deine Dateien. Beim Deinstallieren der App wird ihr App-Speicher entfernt, \
                 einschließlich {path}."
            ))
        }
        UninstallExternal => "Diese Ordner gehören dir und liegen außerhalb der Installation; Hourgate löscht sie nie:",
        UninstallKeep => {
            "Wenn du eventuell erneut installierst, behalte deine Mods und Downloads: Hourgate lädt sie dann nicht \
             erneut herunter."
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
        DataGameRunning => "Hourwood läuft. Schließe das Spiel, um zu sichern, wiederherzustellen oder aufzuräumen.",
        DataForgeRunning => "Ein anderes Fenster arbeitet gerade am Spiel. Warte, bis es fertig ist.",
        DataRecoveryPending => {
            "Eine Wiederherstellung wurde unterbrochen. „Dateien zurückholen“ legt deine vorherigen Dateien zurück; \
             „Spielen“ bleibt bis dahin gesperrt."
        }
        RecoveryDone => {
            "Die unterbrochene Wiederherstellung wurde rückgängig gemacht; deine vorherigen Dateien sind zurück."
        }
        DataLoading => "Die Speicherorte deiner Dateien werden gelesen...",
        DataBackingUp => "Deine Dateien werden gesichert...",
        DataCheckingBackup => "Die Sicherung wird geprüft...",
        DataRestoring => "Deine Dateien werden wiederhergestellt...",
        DataClearingCache => "Der Grafik-Cache wird geleert...",
        DataRemovingGame => "Das Spiel wird entfernt...",
        DataRebuilding => "Das Spiel wird neu aufgebaut...",
        DataRecovering => "Die unterbrochene Wiederherstellung wird rückgängig gemacht...",
        DiagnosticsBody => "Etwas funktioniert nicht? Versuche es in dieser Reihenfolge.",
        StateLabel { state } => return Some(format!("Das Spiel jetzt: {state}")),
        Copied => "In die Zwischenablage kopiert.",
        LastGameRun { started, seconds, meaning } => {
            return Some(format!("Letzter Spielstart: gestartet {started}, Laufzeit {seconds} s, {meaning}."))
        }
        GameRunning => "Das Spiel läuft.",
        NoGameRun => "Das Spiel wurde von hier noch nicht gestartet.",
        CollectingDiagnostics => "Der Bericht wird vorbereitet...",
        DiagnosticsFailed { error } => return Some(format!("Die Diagnose konnte nicht gesammelt werden: {error}")),
        GameLogFolder => "Spielprotokoll",
        BundleContents => {
            "„Support-Paket speichern...“ schreibt eine ZIP-Datei mit diesen Dateien, ohne Benutzernamen und \
             Installationsordner. Sie enthält nie Spielstände, Speicherstände, Spieldaten oder Absturzabbilder."
        }
        BundleOmitted { name, reason } => return Some(format!("Ausgelassen: {name} ({reason})")),
        ButtonSaveBundle => "Bericht speichern...",
        SaveBundleTitle => "Support-Paket speichern",
        FilterZip => "ZIP-Archiv",
        BundleSaved { path } => return Some(format!("Support-Paket gespeichert: {path}")),
        BundleFailed { error } => return Some(format!("Das Support-Paket konnte nicht gespeichert werden: {error}")),
        SteamDeckHeading => "Steam Deck und Controller",
        SteamDeckBody => {
            "Hourgate funktioniert ohne Maus: Tab und Umschalt+Tab wechseln zwischen den Bedienelementen, Eingabe \
             aktiviert das hervorgehobene und Esc schließt einen Dialog. Bereite das Spiel auf dem Steam Deck im \
             Desktop-Modus vor und füge das AppImage dann als Nicht-Steam-Spiel zu Steam hinzu (ohne Proton). \
             Wähle in seinen Controller-Einstellungen die Steam-Input-Vorlage „Gamepad with Mouse Trackpad“ \
             (Gamepad mit Trackpad als Maus): Sticks und Tasten bleiben für das Spiel ein Gamepad, und das rechte \
             Trackpad bewegt den Zeiger und klickt, sodass Hourgate auch im Spielmodus bedienbar ist."
        }
        Version { version } => return Some(format!("Version {version}")),
        AboutBody => return Some(format!("{} führt deine eigene Kopie des Spiels auf deinem Computer aus. Es ist freie Software (GNU General Public License, Version 3 oder neuer) und enthält keine Spieldateien.", super::title_name())),
        AboutCredits => "Hourwood ist eine veränderte Fassung von TriAevum von coccofresco und Mitwirkenden; das meiste, was das Spiel zum Laufen bringt, ist ihre Arbeit. Die Oberfläche, die Kamera, die Steuerung, dieser Launcher und viele Korrekturen stammen von Hourwood. Danke an RLG (M-1), dessen SingleScreen den Weg zu einem Bildschirm gezeigt hat, und an chubbycubby für die HD-Bilder der Oberfläche und an Henriko Magnifico für die 4K-Texturpakete, die du beide hinzufügen kannst.",
        SupportedRevisions => "Unterstützte Spiele",
        NoSupportedRevisions => "Dieses Paket führt keine unterstützten Spielrevisionen auf.",
        ProjectPage => "Projektseite",
        UserGuide => "Benutzerhandbuch",
        ForgeLanguage => "Sprache dieses Launchers",
        ForgeLanguageNote => "Die Sprache des Spiels wählst du unter Start.",
        SelfUpdateHeading { version } => return Some(format!("Hourgate {version} ist da")),
        SelfUpdateBody { megabytes } => return Some(format!("Ein Klick aktualisiert Hourgate und beide Spiele ({megabytes} MB zum Herunterladen). Deine Spielstände und Einstellungen bleiben.")),
        SelfUpdateByHand => "Lade es von seiner Seite herunter und installiere es über dieses. Deine Spielstände und Einstellungen bleiben.",
        ButtonSelfUpdate => "Hourgate aktualisieren",
        ButtonSelfUpdatePage => "Download-Seite öffnen",
        SelfUpdateNews => "Was ist neu?",
        SelfUpdateRunning => "Hourgate wird aktualisiert",
        SelfUpdateDownload { done, total } => return Some(format!("Herunterladen: {done} von {total} MB")),
        SelfUpdateInstalling => "Installation läuft. Hourgate schließt sich und öffnet sich von selbst wieder.",
        SelfUpdateDone { version } => return Some(format!("Hourgate ist jetzt Version {version}. Deine Spielstände und Einstellungen wurden behalten.")),
        SelfUpdateFailed { error } => return Some(format!("Hourgate konnte nicht aktualisiert werden. Deine Spielstände sind sicher, du kannst es noch einmal versuchen.\n\n{error}")),
        SelfUpdateNoRoom { gigabytes } => return Some(format!("Die Aktualisierung braucht {gigabytes} GB freien Platz auf dem Laufwerk von Hourgate. Schaffe Platz und versuche es noch einmal.")),
        SelfUpdateStop => "Aktualisierung abbrechen? Beim nächsten Mal wird alles neu heruntergeladen.",
        SelfUpdateStopped => "Aktualisierung abgebrochen. Nichts wurde geändert.",
        SelfUpdateCheckbox => "Beim Öffnen von Hourgate nach einer neuen Version suchen",
        SelfUpdateCheckboxNote => "Hourgate fragt GitHub nur nach der neuesten Version. Ohne dein Ja wird nichts heruntergeladen.",
        StateOn => "Deine Wahl: an",
        StateOff => "Deine Wahl: aus",
        StateApplied => "Wird in deinem Spiel verwendet.",
        StateNotApplied => "Wird in deinem Spiel nicht verwendet.",
        StateApplyPending => "Dein Spiel hat diese Änderung noch nicht: „Änderungen anwenden“ drücken.",
        StateAppliedLater => "Wird verwendet, sobald das Spiel eingerichtet ist.",
        HdPreferenceNotSaved { error } => return Some(format!("Die Wahl der HD-Oberfläche konnte nicht gespeichert werden: {error}")),
        TexturesHeading => "Dein Texturpaket",
        TexturesDescription => "Dein eigenes Azahar- oder Citra-Texturpaket, als Ordner oder .zip. Es wird kopiert, das Original bleibt unverändert.",
        HenrikoHeading => "4K-Texturen von Henriko Magnifico",
        TexturesHenriko { game } => return Some(format!("Lade das Paket für {game} von Henrikos Seite herunter und importiere die .zip hier, so wie sie ist. Die 1080p-Fassung ist kleiner und passt zu einem 1080p-Bildschirm.")),
        ButtonHenriko => "Henrikos 4K-Paket holen",
        TexturesImported { files } => return Some(format!("Importiert: {files} Dateien")),
        TexturesNone => "Importiert: noch kein Texturpaket",
        TexturesLoadCheckbox => "Mein Texturpaket verwenden",
        TexturesApplied => "Angewendet: Das Spiel lädt es beim Start",
        TexturesShadowedSettings => "Nicht geladen: F1 > Materials > Texture packs nennt einen anderen Ordner (unten).",
        TexturesShadowedEnvironment => "Nicht geladen: Die Umgebungsvariable OOT3D_AZAHAR_LOAD_DIRECTORY nennt einen anderen Ordner (unten).",
        TexturesShadowedAzahar => "Nicht geladen: Das Spiel lädt noch das Paket im Azahar-Ordner (unten). Importiere es, um den Ordner deiner Installation zu verwenden.",
        TexturesOlderProfile => "Noch nicht geladen: Drücke „Änderungen anwenden“, damit das Spiel diesen Ordner verwendet.",
        TexturesLegacy => "Im eigenen Ordner von Azahar liegt ein Texturpaket. Importiere es, um es bei dieser Installation zu behalten; das Original bleibt, wo es ist.",
        ButtonUseThisFolder => "Ordner der Installation verwenden",
        ButtonImportTextureFolder => "Ordner importieren...",
        ButtonImportTextureZip => ".zip importieren...",
        ButtonImportLegacy => "Importieren",
        TexturesImporting => "Dein Texturpaket wird geprüft und kopiert...",
        TexturesChoosing => "Wähle dein Texturpaket im Dialog aus...",
        TexturesImportDone { textures, files } => return Some(format!("Texturpaket importiert: {textures} Texturen in {files} Dateien. „Eigene Texturen laden“ ist an.")),
        TexturesImportOtherTitle { title } => return Some(format!("Es wurde für {title} erstellt; Texturen werden an ihrem Inhalt erkannt, daher funktioniert es auch hier.")),
        TexturesOtherGame { made_for, game } => return Some(format!("Dieses Paket ist für {made_for} und bewirkt in {game} nichts. Es wurde nichts geändert. Wähle auf „Start“ {made_for} und importiere es dort.")),
        TexturesImportFailed { error } => return Some(format!("Das Texturpaket wurde nicht importiert: {error}. Dein bisheriges Paket ist unverändert.")),
        TexturesSettingsFailed { error } => return Some(format!("Die Textureinstellung konnte nicht geändert werden: {error}")),
        TexturesFlatQuestion => "Dieses Paket hat keinen nach einem Spiel benannten Ordner. Trotzdem beim installierten Spiel ablegen?",
        ButtonPlaceIt => "Ablegen",
        PickTexturesFolder => "Ordner deines Texturpakets auswählen",
        PickTexturesZip => "Dein Texturpaket auswählen (.zip)",
        CustomRomfsHeading => "Spieldateien ersetzen (Experten)",
        CustomRomfsWarning => "Nicht unterstützt: kann das Spiel beschädigen; nicht vom Support abgedeckt.",
        CustomRomfsDescription => "Für eigene Experimente: Dateien in diesem Ordner ersetzen die Dateien des Spiels mit demselben RomFS-Pfad, zum Beispiel actor/zelda_link_boy_new.zar. Ersetzt werden nur Dateien, die das Spiel hat; höchstens 4096 Dateien mit je bis zu 64 MB, 1 GB insgesamt. Eine optionale triaevum-custom-romfs.json kann die Sammlung benennen. Hourwood verpackt oder teilt diese Dateien nie.",
        CustomRomfsFiles { files } => return Some(format!("Im Ordner: {files} Dateien")),
        CustomRomfsNamed { name, files } => return Some(format!("Im Ordner: {name}, {files} Dateien")),
        CustomRomfsEmpty => "Im Ordner: noch nichts",
        CustomRomfsRejected { reason } => return Some(format!("Nicht verwendbar: {reason}")),
        CustomRomfsFlagged { reason } => return Some(format!("Hinweis: {reason}")),
        CustomRomfsCheckbox => "Eigenen RomFS-Ordner verwenden",
        CustomRomfsConfirm => "Eigenen RomFS-Ordner einschalten? Nicht unterstützt: kann das Spiel beschädigen; nicht vom Support abgedeckt. Du kannst ihn jederzeit ausschalten und die Änderungen erneut anwenden.",
        ButtonTurnOn => "Einschalten",
        CustomRomfsApplied { files } => return Some(format!("Angewendet: {files} Dateien ersetzen die des Spiels")),
        ApplyHeading => "Änderungen anwenden",
        ApplyPending => "Du hast etwas geändert. Mit „Änderungen anwenden“ kommt es ins Spiel.",
        ApplyCurrent => "Dein Spiel verwendet diese Auswahl bereits.",
        ApplyNotInstalled => "Richte zuerst das Spiel unter Start ein. Dann gilt deine Auswahl.",
        ButtonApplyChanges => "Änderungen anwenden",
        HudLayoutPolicyAsk => "Du hast Elemente auf dem Spielbildschirm verschoben. Bevor sich daran etwas ändert, wirst du gefragt.",
        ApplyingEnhancements => "Deine Auswahl an Verbesserungen wird angewendet...",
        ApplyChanged { list } => return Some(format!("Durch das Anwenden geändert: {list}")),
        EnhancementsLoading => "Der Stand der Verbesserungen wird gelesen...",
        EnhancementsGameRunning => "Das Spiel läuft: Schließe es, um Änderungen anzuwenden oder die Textureinstellung zu ändern.",
        EnhancementsStatusFailed { error } => return Some(format!("Der Stand der Verbesserungen kann nicht gelesen werden: {error}")),
        SettingNotSaved { error } => return Some(format!("Die Einstellung konnte nicht gespeichert werden: {error}")),
        SavingSetting => "Die Einstellung wird gespeichert...",
        DataInactive => "Nicht in Gebrauch",
        DataOldProfileNote => "Einige Dateien liegen noch in den Ordnern einer älteren Version. Mit „Aktualisieren“ oder „Reparieren“ unter Start oder „Änderungen anwenden“ unter „Grafik & Mods“ verwendest du die neuen Ordner.",
        EnhancementsApplied { kept } => {
            let kept = if kept { "Deine Spielstände und Einstellungen wurden beibehalten." } else { "Deine Spielstände wurden beibehalten." };
            return Some(format!("Verbesserungen angewendet. {kept}"));
        }
        ForgeLanguageNotSaved { error } => {
            return Some(format!("Die Hourgate-Sprache konnte nicht gespeichert werden: {error}"))
        }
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
                "Die Oberfläche von Hourgate ist fehlgeschlagen: {error}\n\nDas Befehlszeilenwerkzeug \
                 triaevum-forge kann Spiele weiterhin vorbereiten."
            ))
        }
        _ => return None,
    };
    Some(fixed.to_string())
}
