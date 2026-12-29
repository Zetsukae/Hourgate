// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! Italian (it): every message of `en.rs`, in the same order. Button and
//! page names quoted in sentences are this table's labels.

use super::Msg;

pub fn text(msg: &Msg) -> Option<String> {
    use Msg::*;
    #[allow(unreachable_patterns)]
    let fixed = match *msg {
        WindowTitle => return Some(format!("{}", super::LAUNCHER_NAME)),
        DialogTitle => "Hourgate",
        NavHome => "Home",
        NavEnhancements => "Grafica e mod",
        NavData => "Salvataggi e backup",
        NavDiagnostics => "Aiuto",
        NavAbout => "Informazioni",
        Checking => "Controllo dei file del gioco...",
        PickRom => "Installa il tuo gioco",
        RomLabel => "Il file del tuo gioco",
        Browse => "Sfoglia...",
        UseExtracted => "Usa invece una cartella con i file estratti...",
        WhatForgeNeeds => "Quale file mi serve?",
        Subtitle => "Una copia del gioco per Nintendo 3DS fatta dalla tua cartuccia, in un file .3ds o .cci. Deve essere decifrata: Hourgate non può farlo per te. Il gioco non è mai incluso né scaricato. Se hai già estratto il gioco, puoi anche scegliere la cartella con code.bin, exheader.bin e romfs.bin.",
        PreparingHeading => "Installazione del gioco",
        PreparingElapsed { minutes, seconds } => return Some(format!("Tempo trascorso: {minutes}:{seconds:02}")),
        ProgressCount { done, total } => return Some(format!("{done} di {total}")),
        PreparingElsewhere => "Il gioco si sta installando in un'altra finestra",
        PreparingElsewhereBody => "Attendi la fine, poi premi «Ricontrolla».",
        PrepareAgain => "Installa di nuovo dal file del gioco",
        UpdateHeading { installed, present } => return Some(format!("È arrivata una nuova versione di Hourwood (da {installed} a {present})")),
        UpdateHeadingVersion { present } => return Some(format!("È arrivata una nuova versione di Hourwood ({present})")),
        UpdateHeadingPlain => "È arrivata una nuova versione di Hourwood",
        UpdateBody => "Premi «Aggiorna» per usarla. Il file del gioco non serve; salvataggi e impostazioni restano.",
        RepairBody => "«Ripara» rimette ciò che manca. Salvataggi e impostazioni restano.",
        NeedsGameInputHeading => "Serve di nuovo il file del gioco",
        NeedsGameInputBody => "Mancano alcuni file del gioco. Scegli qui sotto il file del gioco, poi premi «Ripara».",
        Updating => "Installazione dell'aggiornamento...",
        Repairing => "Riparazione dell'installazione...",
        Updated { version, kept } => {
            let version = if version.is_empty() { String::new() } else { format!(" alla versione {version}") };
            let kept = if kept {
                "I salvataggi e le impostazioni sono stati mantenuti."
            } else {
                "I salvataggi sono stati mantenuti."
            };
            return Some(format!("Aggiornato{version}. {kept}"));
        }
        Repaired { kept } => {
            let kept = if kept {
                "I salvataggi e le impostazioni sono stati mantenuti."
            } else {
                "I salvataggi sono stati mantenuti."
            };
            return Some(format!("Riparato. {kept}"));
        }
        AlreadyCurrent => "Questa installazione usa già questo pacchetto.",
        UpdateChanged { list } => return Some(format!("Modifiche dell'aggiornamento: {list}")),
        RepairChanged { list } => return Some(format!("Modifiche della riparazione: {list}")),
        ChangeCreated { file } => return Some(format!("{file} è stato creato con i valori predefiniti")),
        ChangeStandardLayout => "il layout dell'HUD è stato riportato al profilo standard",
        ChangeLanguage => "è stata impostata la lingua del gioco che hai scelto",
        ChangeRemoved { file } => return Some(format!("{file} è stato rimosso")),
        ChangeOther { file } => return Some(format!("{file} è stato modificato")),
        HudLayoutQuestion => "Riportare il layout dell'HUD al profilo standard?",
        HudLayoutBody => {
            "Il tuo layout dell'HUD è diverso dal profilo standard. «Mantieni il mio» lo lascia com'è; «Usa \
             standard» cambia queste impostazioni:"
        }
        HudLayoutField { name, yours, standard } => return Some(format!("{name}: tuo {yours}, standard {standard}")),
        ButtonKeepMine => "Mantieni il mio",
        ButtonUseStandard => "Usa standard",
        DowngradeHeading => "Installare un pacchetto meno recente?",
        DowngradeBody { installed, present } => {
            return Some(format!(
                "Questo pacchetto ({present}) è meno recente di quello installato ({installed}). Installare \
                 comunque la versione precedente?"
            ))
        }
        ButtonInstallOlder => "Installa versione precedente",
        ButtonUpdateFromZip => "Aggiorna da un .zip scaricato...",
        PickUpdateZipTitle => "Scegli lo ZIP di Hourwood scaricato",
        CheckingUpdatePackage => "Controllo del pacchetto di aggiornamento...",
        ZipPreviewHeading { version } => return Some(format!("Aggiornare alla versione {version}?")),
        ZipPreviewBody { installed, version } => return Some(format!("I file del programma Hourwood di questa installazione vengono sostituiti ({installed} diventa {version}). Salvataggi, impostazioni, stati salvati, mod e download vengono mantenuti. Hourgate si chiude durante l'aggiornamento e si riapre quando ha finito.")),
        ZipSigned { key } => return Some(format!("Firmato dall'editore di Hourwood (chiave {key}).")),
        ZipUnsigned => "Attenzione: questo pacchetto non è firmato dall'editore di Hourwood. Viene accettato solo perché l'eccezione per sviluppatori è attiva.",
        ZipLocallyModified { list } => return Some(format!("Questi file del pacchetto sono stati modificati su questo computer e vengono sostituiti: {list}")),
        ButtonUpdateNow => "Aggiorna",
        UpdateHandingOff => "Aggiornamento in corso: Hourgate si chiude ora e si riapre quando l'aggiornamento è finito.",
        UpdateRolledBack { error } => return Some(format!("L'aggiornamento non è terminato, quindi è stata ripristinata la versione precedente. I salvataggi e le impostazioni sono stati mantenuti.\n\n{error}")),
        UpdateRefused { error } => return Some(format!("L'aggiornamento non è partito; non è stato modificato nulla.\n\n{error}")),
        UpdateRecoveryNeeded { error } => return Some(format!("Non è stato possibile annullare automaticamente l'aggiornamento interrotto. Scegli «Ripara» per riprovare; fino ad allora «Gioca» resta bloccato.\n\n{error}")),
        UpdateRecovered => "L'aggiornamento interrotto è stato annullato; è tornata la versione precedente.",
        UpdateCompleted => "L'aggiornamento interrotto è stato completato.",
        ShowDetails => "Mostra dettagli",
        HideDetails => "Nascondi dettagli",
        Dismiss => "Chiudi",
        HomeHdDownload { megabytes } => return Some(format!("Si scaricano anche menu e icone più nitidi ({megabytes} MB). Puoi disattivarli in «Grafica e mod».")),
        HomeHdReady => "Menu e icone più nitidi sono inclusi.",
        HomeHdOff => "Menu e icone più nitidi sono disattivati. Puoi attivarli in «Grafica e mod».",
        ButtonPrepare => "Installa",
        ButtonPlay => "Gioca",
        ButtonCheckGame => "Controlla il gioco",
        ReadyTitle => "Pronto per giocare",
        SetupIntro => "Si fa una volta sola.",
        SetupStepFile => "1. Scegli il file del gioco",
        SetupFileHint => "Un file .3ds o .cci fatto dalla tua cartuccia.",
        SetupStepStart => "3. Premi «Installa»",
        PreparingHint => "Si fa una volta sola e può richiedere diversi minuti. Lascia aperta questa finestra.",
        BackUpHint => "Mette salvataggi e impostazioni in un solo file .zip.",
        RestoreHint => "Ripristina un backup che hai fatto. Prima vedi cosa cambia.",
        ClearCacheHint => "Se l'immagine sfarfalla o si vede male.",
        RebuildHint => "Se il gioco non parte. Richiede diversi minuti; i salvataggi restano.",
        RemoveGameHint => "Libera spazio su disco. I salvataggi restano.",
        UninstallHint => "Mostra cosa eliminare per togliere Hourwood.",
        CheckHint => "Cerca file del gioco mancanti o danneggiati.",
        ReportSaveHint => "Un .zip da inviare con la tua domanda. Senza salvataggi né file del gioco.",
        ReportCopyHint => "Gli stessi dettagli come testo, da incollare in un messaggio.",
        TechnicalDetails => "Dettagli tecnici",
        MoreAbout => "Crediti e download manuale",
        Advanced => "Per esperti",
        HdSummary => "Cuori, pulsanti, menu e mappe in alta risoluzione.",
        ModSummary => "Modelli più dettagliati per Link e i suoi oggetti.",
        StatusPressButton { button } => return Some(format!("Premi «{button}» per continuare.")),
        ButtonUpdate => "Aggiorna",
        ButtonRepair => "Ripara",
        ButtonCancel => "Annulla",
        ButtonCheckInstallation => "Ricontrolla",
        ButtonChooseRom => "Scegli il file...",
        ButtonCopyDiagnostics => "Copia rapporto",
        ButtonViewDiagnostics => "Apri l'aiuto",
        ButtonSupportedRevisions => "Versioni supportate",
        ButtonDataPage => "Salvataggi e backup",
        ButtonRetry => "Riprova",
        ButtonContinue => "Continua",
        ButtonOk => "OK",
        ButtonYes => "Sì",
        ButtonNo => "No",
        WindowMinimize => "Riduci a icona",
        WindowClose => "Chiudi",
        ButtonOpenFolder => "Apri cartella",
        StatusSelectRom => "Scegli prima il file del gioco.",
        StatusChooseLanguage => "Scegli la lingua, poi premi «Installa».",
        StatusReady => "Pronto per giocare.",
        StatusActionNeeded => "Serve il tuo intervento: vedi Home.",
        StatusCancelled => "Installazione annullata. Ciò che c'era prima funziona ancora.",
        StatusPreparingElsewhere => "Il gioco si sta installando in un'altra finestra.",
        LanguageSaved => "Lingua salvata. La vedrai al prossimo avvio del gioco.",
        NoLanguages => "Le lingue del tuo gioco appaiono qui dopo aver scelto il file.",
        GameLanguage => "Lingua del gioco",
        Recognizing => "Lettura del file del gioco...",
        RomNotRecognized => "Questo file non va bene",
        ChooseLanguage => "2. Scegli la lingua del gioco",
        LanguageForInstall => "Puoi cambiarla più tardi, qui o nel gioco.",
        LanguageInstalled => "La modifica si vede al prossimo avvio del gioco.",
        RomRecognized { label } => return Some(format!("Gioco trovato: {label}")),
        LanguagesUnreadable { error } => {
            return Some(format!("Le lingue del gioco vengono lette durante l'installazione. {error}"))
        }
        LanguageChosen { label } => return Some(format!("Lingua del gioco per questa installazione: {label}.")),
        LanguageSettingsUnreadable { error } => {
            return Some(format!("Impossibile leggere le impostazioni della lingua del gioco: {error}"))
        }
        Starting => "Avvio della preparazione del gioco...",
        DownloadingHdFirst => "Download delle texture HD prima della preparazione del gioco...",
        DownloadingModFirst => "Download della mod attivata prima della preparazione del gioco...",
        DownloadAmount { done, total } => return Some(format!("Download delle immagini aggiuntive: {done} di {total} MB. Il loro server a volte è lento.")),
        ReadyDialog => return Some(format!("Il gioco è pronto. Ora puoi avviare {}.", super::title_name())),
        CloseWhileBusy => "Il gioco si sta ancora installando. Chiudere comunque?",
        ConfirmCancel => "Interrompere l'installazione? Ciò che c'era prima funziona ancora.",
        EnhancementsBody => "Spunta ciò che vuoi, poi premi «Applica le modifiche». Il gioco funziona anche senza.",
        HdHeading => "Menu e icone più nitidi (consigliato)",
        HdDescription { title, version, author, credits, license } => {
            return Some(format!(
                "{title} {version} di {author} (riconoscimenti: {credits}): texture HD per l'HUD, i menu e \
                 TopScreen, nella lingua del gioco che scegli qui o nel gioco. Licenza {license}: Hourgate non la \
                 distribuisce. Hourgate scarica l'archivio originale dell'autore da GameBanana, lo verifica e lo \
                 conserva nella tua cartella dei dati privati. Se il download non riesce, scarica lo zip dalla \
                 pagina della mod e selezionalo qui. Grazie a RLG (M-1) per SingleScreen, la mod su cui si basa \
                 TopScreen di Hourgate."
            ))
        }
        HdDownload => "Scarica ora",
        SelectZip => "Seleziona .zip...",
        SelectFolder => "Seleziona cartella estratta...",
        ModPage => "Pagina della mod",
        License => "Licenza",
        HdAutoDownload => "Usa menu e icone più nitidi",
        NotAvailable => "Non disponibile per questa versione del gioco.",
        CheckingStored => "Controllo dei file salvati...",
        HdCheckFailed { error } => return Some(format!("Impossibile controllare le texture HD: {error}")),
        HdReady => "Scaricato e pronto all'uso.",
        HdArchive => "Scaricato e pronto all'uso.",
        HdMissingAuto { megabytes } => return Some(format!("Non ancora scaricato ({megabytes} MB). Si scarica quando premi «Installa» o «Applica le modifiche».")),
        HdMissing => "Disattivato: il gioco mostra menu e icone originali.",
        ModHeading => "Mod facoltative",
        ModDescription { title, version, author, testing, tools, license } => {
            return Some(format!(
                "{title} {version} di {author}: modelli più fedeli per Link e i suoi oggetti. Test: {testing}. \
                 Strumenti: {tools}. Licenza {license}: Hourgate non la distribuisce. Hourgate scarica l'archivio \
                 originale dell'autore da GameBanana, lo verifica e lo applica solo ai dati del gioco sul tuo \
                 computer. Se il download non riesce, scarica l'archivio dalla pagina della mod e selezionalo qui."
            ))
        }
        ModCheckbox { title } => return Some(format!("Usa {title}")),
        ModDownload => "Scarica ora",
        SelectRar => "Seleziona .rar...",
        ModSettingsUnreadable { error } => {
            return Some(format!("Impossibile leggere le impostazioni delle mod: {error}"))
        }
        ModCheckFailed { error } => return Some(format!("Impossibile controllare i file della mod: {error}")),
        ModMissingEnabled => "Non ancora scaricato. Si scarica quando premi «Installa» o «Applica le modifiche».",
        ModOff => "Disattivato: il gioco usa i modelli originali.",
        ModOn => "Scaricato e pronto all'uso.",
        ModOffKept => "Disattivato: il gioco usa i modelli originali. Il download viene conservato.",
        ApplyModChange => " Premi «Applica le modifiche» per applicarla.",
        HdDownloadFailed { error } => return Some(format!("Download delle texture HD non riuscito: {error} Il gioco viene preparato con le texture native. Scarica lo zip dalla pagina della mod e selezionalo con «Seleziona .zip...», poi applica le modifiche.")),
        ModDownloadFailed { error } => {
            return Some(format!(
                "Download della mod non riuscito: {error} Il gioco viene preparato con i modelli nativi. Scarica \
                 l'archivio dalla pagina della mod e selezionalo con «Seleziona .rar...»."
            ))
        }
        ManualHdFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nScarica {archive} dalla pagina della mod ({page}) e selezionalo con «Seleziona .zip...»."
            ))
        }
        ManualModFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nScarica {archive} dalla pagina della mod ({page}) e selezionalo con «Seleziona .rar...»."
            ))
        }
        VerifyingArchive => "Verifica dell'archivio selezionato...",
        VerifyingTextures => "Verifica delle texture estratte...",
        VerifyingFiles => "Verifica dei file estratti...",
        DownloadingHd => "Download delle texture HD...",
        DownloadingMod { title } => return Some(format!("Download di {title}...")),
        HdReadyReinstall => "Texture HD pronte. Premi «Applica le modifiche» per usarle.",
        ModReadyReinstall { title } => return Some(format!("{title} è pronta. Premi «Applica le modifiche» per usarla.")),
        HdArchiveApplied => "Archivio delle texture HD pronto. Viene applicato da questa installazione.",
        DownloadsFolderNote => {
            "Hourgate conserva in questa cartella gli archivi che scarica e una copia verificata di ogni archivio che \
             selezioni. Senza rete, scarica l'archivio dalla pagina della mod da qualsiasi dispositivo e selezionalo \
             con i pulsanti qui sopra."
        }
        ModSettingSaveFailed { error } => {
            return Some(format!("Impossibile salvare l'impostazione della mod: {error}"))
        }
        RevisionsUnreadable { error } => {
            return Some(format!("Impossibile leggere le revisioni del gioco supportate: {error}"))
        }
        PickRomTitle => "Scegli il file del gioco (.3ds o .cci)",
        FilterRom => "ROM Nintendo 3DS",
        Filter3ds => "Immagine 3DS",
        FilterCci => "Immagine CCI",
        PickExtractedTitle => "Seleziona i dati estratti del gioco",
        PickArchive { name } => return Some(format!("Seleziona {name}")),
        PickArchiveFallbackHd => "Seleziona lo zip del pacchetto di texture",
        PickArchiveFallbackMod => "Seleziona l'archivio",
        FilterTexturePack => "Archivio del pacchetto di texture",
        PickFolder { title } => return Some(format!("Seleziona la cartella estratta di {title}")),
        FilterModArchive => "Archivio della mod",
        DataBody => "Metti al sicuro i salvataggi, o ripristinali.",
        DataFolder => "Cartella dei dati",
        ForgeLog => "Log di Hourgate",
        DataYourFiles => "Dove sono i tuoi file",
        DataEntryLabel { name } => {
            return Some(
                match name {
                    "save_data" => "Salvataggi",
                    "save_states" => "Stati salvati",
                    "save_states_default" => "Stati salvati rimasti nella cartella precedente",
                    "config" => "Impostazioni",
                    "runtime_config" => "File delle impostazioni del gioco",
                    "topscreen_config" => "Layout dell'HUD",
                    "controls_config" => "Controlli",
                    "game_language" => "Lingua del gioco",
                    "romfs_mods" => "Scelte delle mod",
                    "savestates_index" => "Elenco degli stati salvati",
                    "environments" => "Ambienti",
                    "imgui_layout" => "Layout della finestra F1",
                    "imgui_layout_legacy" => "Layout della finestra F1 di una versione precedente",
                    "android_host_config" => "Impostazioni di visualizzazione Android",
                    "touch_preferences" => "Controlli touch",
                    "texture_load" => "Il tuo pacchetto di texture",
                    "texture_dump" => "Texture estratte dal gioco",
                    "mods" => "Mod",
                    "downloads" => "Download",
                    "sources" => "Copia del file del gioco",
                    "titles" => "Il gioco",
                    "cache" => "Cache di caricamento",
                    "shader_seeds" => "Cache grafica dell'installazione",
                    "interior_sun" => "Dati dell'illuminazione degli interni",
                    "renderer_cache" => "Cache del renderer",
                    "translator_cache" => "Cache del traduttore",
                    "game_logs" => "Log del gioco",
                    "forge_logs" => "Log di Hourgate",
                    "crash_dumps" => "Rapporti sui crash",
                    "android_diagnostics" => "Rapporti di avvio",
                    "texture_load_legacy" => "Pacchetto di texture nella cartella di Azahar",
                    "save_states_legacy" => "Stati salvati nella cartella precedente",
                    "game_logs_legacy" => "Log del gioco nella cartella precedente",
                    "crash_dumps_legacy" => "Rapporti sui crash nella cartella precedente",
                    "active_title" => "Registro del gioco installato",
                    other => other,
                }
                .to_string(),
            )
        }
        DataCategoryHelp { category } => {
            return Some(
                match category {
                    "saves" => "I file di salvataggio del gioco, come sulla cartuccia. Sempre inclusi nei backup.",
                    "save_states" => {
                        "Gli stati salvati (F5/F8 e il menu degli stati salvati) con le loro immagini. Sempre \
                         inclusi nei backup."
                    }
                    "settings" => {
                        "Le tue impostazioni: grafica, layout dell'HUD, controlli, lingua del gioco e ambienti, e il \
                         layout della finestra F1. Sempre incluse nei backup."
                    }
                    "textures" => {
                        "Un pacchetto di texture che hai aggiunto tu e le texture estratte dal gioco. Il tuo \
                         pacchetto può essere incluso in un backup; le texture estratte non lo sono mai."
                    }
                    "enhancements" => {
                        "Mod e archivi scaricati. Si possono scaricare di nuovo, quindi un backup li include solo \
                         se lo scegli tu."
                    }
                    "generated" => {
                        "Creati da Hourgate a partire dalla tua ROM. Mai inclusi nei backup: Hourgate li ricrea dalla tua \
                         ROM, e non vanno condivisi."
                    }
                    "logs" => {
                        "Log e rapporti sui crash per la risoluzione dei problemi. Mai inclusi nei backup; li usa \
                         la Diagnostica."
                    }
                    _ => "File usati da Hourgate.",
                }
                .to_string(),
            )
        }
        DataNotCreated => "non ancora creato",
        DataOriginDefault => "Posizione predefinita",
        DataOriginExplicit => "Scelta da te",
        DataOriginLegacy => "Versione precedente",
        DataBackupInclude => "In ogni backup",
        DataBackupOptional => "In un backup, se lo scegli",
        DataBackupExclude => "Escluso dai backup",
        ButtonWhatIsThis => "Che cos'è?",
        ButtonHideHelp => "Nascondi aiuto",
        DataActionsHeading => "Se qualcosa non va",
        ButtonBackUp => "Fai un backup...",
        ButtonRestore => "Ripristina...",
        ButtonClearCache => "Svuota cache grafica",
        ButtonRebuild => "Ricostruisci il gioco",
        ButtonRemoveGame => "Rimuovi il gioco...",
        ButtonUninstallHelp => "Come disinstallare",
        ButtonChooseBackupFile => "Scegli dove salvare...",
        ButtonConfirmRestore => "Ripristina questi file",
        ButtonConfirmClear => "Svuota la cache",
        ButtonConfirmRebuild => "Ricrea ora",
        ButtonConfirmRemove => "Rimuovi il gioco",
        ButtonRecover => "Completa il recupero",
        BackupPanelBody { files, size } => {
            return Some(format!(
                "Un backup contiene i tuoi salvataggi, gli stati salvati e le impostazioni: {files} file, {size}. \
                 È un unico file .zip che puoi conservare dove vuoi."
            ))
        }
        BackupOptionalHeading => "Includi anche (non selezionati di norma):",
        BackupExcludedNote => "Non inclusi: il gioco stesso, le cache e i log. Hourgate li ricrea quando serve.",
        BackupDone { path, size } => return Some(format!("Backup salvato ({size}): {path}")),
        FilterBackup => "Backup di Hourgate",
        SaveBackupTitle => "Salva il backup",
        OpenBackupTitle => "Scegli un backup da ripristinare",
        RestoreHeading { created, platform } => return Some(format!("Backup del {created}, creato su {platform}")),
        RestoreOtherPlatform { platform } => {
            return Some(format!(
                "Questo backup è stato creato su {platform}. Vengono ripristinati i salvataggi, gli stati salvati, \
                 il layout dell'HUD, la lingua del gioco e gli ambienti; le impostazioni di schermo, controlli e \
                 finestra restano quelle di qui."
            ))
        }
        RestoreDifferentRevision => {
            "Questo backup è stato creato con una revisione del gioco diversa da quella installata qui."
        }
        RestoreUnavailable { path } => {
            return Some(format!(
                "Un'impostazione di questo backup indica una cartella che qui non esiste; resta com'è: {path}"
            ))
        }
        RestoreKeptExisting { path } => {
            return Some(format!("Un file di questo backup non viene ripristinato, resta quello di qui: {path}"))
        }
        RestoreGroupLine { label, replaced, added, removed } => {
            return Some(format!("{label}: {replaced} sostituiti, {added} aggiunti, {removed} rimossi"))
        }
        RestoreKeptSettings { files } => return Some(format!("Queste impostazioni restano quelle di qui: {files}")),
        RestoreSkipped { labels } => return Some(format!("Non ripristinati qui: {labels}")),
        RestoreSnapshotNote { path } => {
            return Some(format!(
                "Prima di qualsiasi modifica, Hourgate copia ogni file che sostituisce o rimuove in una cartella di \
                 ripristino in {path}. Se il ripristino si interrompe, Hourgate rimette a posto i file precedenti prima \
                 che tu possa giocare."
            ))
        }
        RestoreDone { path } => {
            return Some(format!("Ripristino completato. I file sostituiti sono conservati in {path}"))
        }
        ClearCacheBody { size } => return Some(format!("Questo elimina la cache grafica ({size}). Il gioco la ricrea; il prossimo avvio può richiedere più tempo.")),
        ClearCacheEmpty => "Non c'è cache grafica da svuotare.",
        ClearCacheDone => "La cache grafica è stata svuotata.",
        RemoveGameBody { size } => return Some(format!("Questo elimina il gioco da questo computer ({size}). Salvataggi e impostazioni restano. Per giocare di nuovo ti servirà il file del gioco.")),
        RemoveGameKeep => "Restano anche mod e download: non dovrai scaricarli di nuovo.",
        RemoveGameDone => "Il gioco è stato rimosso. Scegli il file del gioco in Home per installarlo di nuovo.",
        RebuildBody { size } => return Some(format!("Questo reinstalla il gioco dai file già presenti su questo computer ({size}). Salvataggi e impostazioni restano. Può richiedere diversi minuti.")),
        RebuildNoSource => "Mancano i file necessari. Scegli il file del gioco in Home per installarlo di nuovo.",
        RebuildDone => "Il gioco è stato ricostruito.",
        UninstallWindows { path } => {
            return Some(format!(
                "Prima fai il backup dei tuoi file, poi elimina questa cartella: {path}. Non è stato installato \
                 nient'altro su questo computer."
            ))
        }
        UninstallPortable { path } => {
            return Some(format!("Prima fai il backup dei tuoi file, poi elimina questa cartella: {path}"))
        }
        UninstallAppImage { appimage, path } => {
            return Some(format!(
                "Prima fai il backup dei tuoi file. Poi elimina l'AppImage ({appimage}) e, se non vuoi più i tuoi \
                 salvataggi, questa cartella: {path}"
            ))
        }
        UninstallFlatpak { id, path } => {
            return Some(format!(
                "Prima fai il backup dei tuoi file. Poi esegui: flatpak uninstall {id}. I tuoi file restano in \
                 {path}; elimina tu quella cartella, se vuoi."
            ))
        }
        UninstallMacApp { path } => {
            return Some(format!(
                "Prima fai una copia dei tuoi file. Poi sposta Hourgate.app nel Cestino e, se non vuoi più i tuoi \n                 salvataggi, elimina questa cartella: {path}"
            ))
        }
        UninstallAndroid { path } => {
            return Some(format!(
                "Prima esporta i tuoi file. La disinstallazione dell'app rimuove la sua memoria riservata, compresa \
                 {path}."
            ))
        }
        UninstallExternal => "Queste cartelle sono tue, fuori dall'installazione; Hourgate non le elimina mai:",
        UninstallKeep => {
            "Se potresti installare di nuovo, conserva le tue mod e i download: così Hourgate non deve scaricarli di \
             nuovo."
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
        DataGameRunning => "Hourwood è in esecuzione. Chiudi il gioco per fare il backup, ripristinare o fare pulizia.",
        DataForgeRunning => "Un'altra finestra sta lavorando sul gioco. Attendi che finisca.",
        DataRecoveryPending => {
            "Un ripristino è stato interrotto. Completa il recupero per rimettere a posto i file precedenti; fino ad \
             allora «Gioca» resta bloccato."
        }
        RecoveryDone => "Il ripristino interrotto è stato annullato; i file precedenti sono di nuovo al loro posto.",
        DataLoading => "Lettura della posizione dei tuoi file...",
        DataBackingUp => "Backup dei tuoi file in corso...",
        DataCheckingBackup => "Controllo del backup...",
        DataRestoring => "Ripristino dei tuoi file...",
        DataClearingCache => "Svuotamento della cache grafica...",
        DataRemovingGame => "Rimozione del gioco...",
        DataRebuilding => "Ricostruzione del gioco...",
        DataRecovering => "Annullamento del ripristino interrotto...",
        DiagnosticsBody => "Qualcosa non funziona? Prova in quest'ordine.",
        StateLabel { state } => return Some(format!("Il gioco adesso: {state}")),
        Copied => "Copiato negli appunti.",
        LastGameRun { started, seconds, meaning } => {
            return Some(format!("Ultima sessione di gioco: avviata {started}, durata {seconds} s, {meaning}."))
        }
        GameRunning => "Il gioco è in esecuzione.",
        NoGameRun => "Il gioco non è ancora stato avviato da qui.",
        CollectingDiagnostics => "Preparazione del rapporto...",
        DiagnosticsFailed { error } => return Some(format!("Impossibile raccogliere la diagnostica: {error}")),
        GameLogFolder => "Log del gioco",
        BundleContents => {
            "«Salva pacchetto per l'assistenza» scrive uno zip con questi file, senza nomi utente né cartelle \
             d'installazione. Non contiene mai salvataggi, stati salvati, dati del gioco o file di crash dump."
        }
        BundleOmitted { name, reason } => return Some(format!("Escluso: {name} ({reason})")),
        ButtonSaveBundle => "Salva un rapporto...",
        SaveBundleTitle => "Salva il pacchetto per l'assistenza",
        FilterZip => "Archivio zip",
        BundleSaved { path } => return Some(format!("Pacchetto per l'assistenza salvato: {path}")),
        BundleFailed { error } => return Some(format!("Impossibile salvare il pacchetto per l'assistenza: {error}")),
        SteamDeckHeading => "Steam Deck e controller",
        SteamDeckBody => {
            "Hourgate funziona senza mouse: Tab e Maiusc+Tab passano da un controllo all'altro, Invio attiva quello \
             evidenziato ed Esc chiude una finestra di dialogo. Su Steam Deck prepara il gioco in modalità Desktop, \
             poi aggiungi l'AppImage a Steam come gioco non di Steam (senza Proton). Nelle impostazioni del \
             controller scegli il modello di Steam Input «Gamepad with Mouse Trackpad» (gamepad con trackpad come \
             mouse): levette e pulsanti restano un gamepad per il gioco, e il trackpad destro muove il puntatore e \
             fa clic, così Hourgate si usa anche in modalità Gioco."
        }
        Version { version } => return Some(format!("Versione {version}")),
        AboutBody => return Some(format!("{} esegue la tua copia del gioco sul tuo computer. È software libero (GNU General Public License, versione 3 o successiva) e non contiene file del gioco.", super::title_name())),
        AboutCredits => "Hourwood è una versione modificata di TriAevum, di coccofresco e dei suoi collaboratori; gran parte di ciò che fa funzionare il gioco è opera loro. L'interfaccia, la telecamera, i comandi, questo launcher e molte correzioni sono propri di Hourwood. Grazie a RLG (M-1), il cui SingleScreen ha indicato la strada verso lo schermo unico, e a chubbycubby per le immagini HD dell'interfaccia e a Henriko Magnifico per i pacchetti di texture 4K, che puoi aggiungere.",
        SupportedRevisions => "Giochi compatibili",
        NoSupportedRevisions => "Questo pacchetto non elenca nessuna revisione del gioco supportata.",
        ProjectPage => "Pagina del progetto",
        UserGuide => "Guida per l'utente",
        ForgeLanguage => "Lingua di questo launcher",
        ForgeLanguageNote => "La lingua del gioco si sceglie in Home.",
        SelfUpdateHeading { version } => return Some(format!("È arrivato Hourgate {version}")),
        SelfUpdateBody { megabytes } => return Some(format!("Con un solo clic si aggiornano Hourgate e i due giochi ({megabytes} MB da scaricare). Salvataggi e impostazioni restano.")),
        SelfUpdateByHand => "Scaricalo dalla sua pagina e installalo sopra a questo. Salvataggi e impostazioni restano.",
        ButtonSelfUpdate => "Aggiorna Hourgate",
        ButtonSelfUpdatePage => "Apri la pagina di download",
        SelfUpdateNews => "Novità",
        SelfUpdateRunning => "Aggiornamento di Hourgate",
        SelfUpdateDownload { done, total } => return Some(format!("Download: {done} di {total} MB")),
        SelfUpdateInstalling => "Installazione in corso. Hourgate si chiude e si riapre da solo.",
        SelfUpdateDone { version } => return Some(format!("Hourgate è ora alla versione {version}. Salvataggi e impostazioni sono rimasti.")),
        SelfUpdateFailed { error } => return Some(format!("Non è stato possibile aggiornare Hourgate. I salvataggi sono al sicuro e puoi riprovare.\n\n{error}")),
        SelfUpdateNoRoom { gigabytes } => return Some(format!("L'aggiornamento richiede {gigabytes} GB liberi sul disco dove si trova Hourgate. Libera spazio, poi riprova.")),
        SelfUpdateStop => "Interrompere l'aggiornamento? La prossima volta si scaricherà tutto di nuovo.",
        SelfUpdateStopped => "Aggiornamento interrotto. Non è cambiato nulla.",
        SelfUpdateCheckbox => "Cerca una nuova versione all'apertura di Hourgate",
        SelfUpdateCheckboxNote => "Chiede solo a GitHub qual è l'ultima versione. Non si scarica nulla senza il tuo consenso.",
        StateOn => "La tua scelta: attivo",
        StateOff => "La tua scelta: disattivato",
        StateApplied => "In uso nel tuo gioco.",
        StateNotApplied => "Non in uso nel tuo gioco.",
        StateApplyPending => "Il tuo gioco non ha ancora questa modifica: premi «Applica le modifiche».",
        StateAppliedLater => "Usato appena il gioco è installato.",
        HdPreferenceNotSaved { error } => return Some(format!("Impossibile salvare la scelta dell'interfaccia HD: {error}")),
        TexturesHeading => "Il tuo pacchetto di texture",
        TexturesDescription => "Il tuo pacchetto di texture di Azahar o Citra, in cartella o .zip. Viene copiato: l'originale non cambia.",
        HenrikoHeading => "Texture 4K di Henriko Magnifico",
        TexturesHenriko { game } => return Some(format!("Scarica il pacchetto di {game} dalla pagina di Henriko, poi importa qui il .zip così com'è. La versione 1080p è più leggera e va bene per uno schermo 1080p.")),
        ButtonHenriko => "Ottieni il pacchetto 4K",
        TexturesImported { files } => return Some(format!("Importato: {files} file")),
        TexturesNone => "Importato: ancora nessun pacchetto di texture",
        TexturesLoadCheckbox => "Usa il mio pacchetto di texture",
        TexturesApplied => "Applicato: il gioco lo carica all'avvio",
        TexturesShadowedSettings => "Non caricato: F1 > Materials > Texture packs indica un'altra cartella (qui sotto).",
        TexturesShadowedEnvironment => "Non caricato: la variabile d'ambiente OOT3D_AZAHAR_LOAD_DIRECTORY indica un'altra cartella (qui sotto).",
        TexturesShadowedAzahar => "Non caricato: il gioco carica ancora il pacchetto nella cartella di Azahar (qui sotto). Importalo per usare la cartella della tua installazione.",
        TexturesOlderProfile => "Non ancora caricato: premi «Applica le modifiche» perché il gioco usi questa cartella.",
        TexturesLegacy => "C'è un pacchetto di texture nella cartella di Azahar. Importalo per tenerlo con questa installazione; l'originale resta dov'è.",
        ButtonUseThisFolder => "Usa la cartella dell'installazione",
        ButtonImportTextureFolder => "Importa cartella...",
        ButtonImportTextureZip => "Importa .zip...",
        ButtonImportLegacy => "Importalo",
        TexturesImporting => "Controllo e copia del tuo pacchetto di texture...",
        TexturesChoosing => "Scegli il tuo pacchetto di texture nella finestra...",
        TexturesImportDone { textures, files } => return Some(format!("Pacchetto di texture importato: {textures} texture in {files} file. «Carica le texture personalizzate» è attivo.")),
        TexturesImportOtherTitle { title } => return Some(format!("È stato fatto per {title}; le texture vengono riconosciute dal contenuto, quindi funziona anche qui.")),
        TexturesOtherGame { made_for, game } => return Some(format!("Questo pacchetto è per {made_for} e non serve in {game}. Non è cambiato nulla. Scegli {made_for} in «Home» e importalo lì.")),
        TexturesImportFailed { error } => return Some(format!("Il pacchetto di texture non è stato importato: {error}. Il pacchetto precedente non è cambiato.")),
        TexturesSettingsFailed { error } => return Some(format!("Impossibile cambiare l'impostazione delle texture: {error}")),
        TexturesFlatQuestion => "Questo pacchetto non ha una cartella con il nome di un gioco. Metterlo comunque sotto il gioco installato?",
        ButtonPlaceIt => "Mettilo",
        PickTexturesFolder => "Seleziona la cartella del tuo pacchetto di texture",
        PickTexturesZip => "Seleziona il tuo pacchetto di texture (.zip)",
        CustomRomfsHeading => "Sostituisci file del gioco (esperti)",
        CustomRomfsWarning => "Non supportato: può rompere il gioco; non coperto dall'assistenza.",
        CustomRomfsDescription => "Per i tuoi esperimenti: i file di questa cartella sostituiscono i file del gioco con lo stesso percorso RomFS, per esempio actor/zelda_link_boy_new.zar. Vengono sostituiti solo i file che il gioco ha; al massimo 4096 file di 64 MB ciascuno, 1 GB in totale. Un triaevum-custom-romfs.json facoltativo può dare un nome all'insieme. Hourwood non impacchetta né condivide mai questi file.",
        CustomRomfsFiles { files } => return Some(format!("Nella cartella: {files} file")),
        CustomRomfsNamed { name, files } => return Some(format!("Nella cartella: {name}, {files} file")),
        CustomRomfsEmpty => "Nella cartella: ancora niente",
        CustomRomfsRejected { reason } => return Some(format!("Non utilizzabile: {reason}")),
        CustomRomfsFlagged { reason } => return Some(format!("Nota: {reason}")),
        CustomRomfsCheckbox => "Usa la cartella RomFS personalizzata",
        CustomRomfsConfirm => "Attivare la cartella RomFS personalizzata? Non supportato: può rompere il gioco; non coperto dall'assistenza. Puoi disattivarla e applicare di nuovo le modifiche in qualsiasi momento.",
        ButtonTurnOn => "Attivala",
        CustomRomfsApplied { files } => return Some(format!("Applicato: {files} file sostituiscono quelli del gioco")),
        ApplyHeading => "Applica le modifiche",
        ApplyPending => "Hai cambiato qualcosa. Premi «Applica le modifiche» per usarlo nel gioco.",
        ApplyCurrent => "Il tuo gioco usa già queste scelte.",
        ApplyNotInstalled => "Installa prima il gioco in Home. Allora si useranno le tue scelte.",
        ButtonApplyChanges => "Applica le modifiche",
        HudLayoutPolicyAsk => "Hai spostato elementi nella schermata di gioco. Ti verrà chiesto prima di cambiarli.",
        ApplyingEnhancements => "Applicazione delle tue scelte di miglioramenti...",
        ApplyChanged { list } => return Some(format!("Modifiche dell'applicazione: {list}")),
        EnhancementsLoading => "Lettura dello stato dei miglioramenti...",
        EnhancementsGameRunning => "Il gioco è in esecuzione: chiudilo per applicare le modifiche o cambiare l'impostazione delle texture.",
        EnhancementsStatusFailed { error } => return Some(format!("Impossibile leggere lo stato dei miglioramenti: {error}")),
        SettingNotSaved { error } => return Some(format!("Impossibile salvare l'impostazione: {error}")),
        SavingSetting => "Salvataggio dell'impostazione...",
        DataInactive => "Non in uso",
        DataOldProfileNote => "Alcuni file sono ancora nelle cartelle di una versione precedente. Premi «Aggiorna» o «Ripara» in Home, o «Applica le modifiche» in «Grafica e mod», per usare le nuove cartelle.",
        EnhancementsApplied { kept } => {
            let kept = if kept { "I salvataggi e le impostazioni sono stati mantenuti." } else { "I salvataggi sono stati mantenuti." };
            return Some(format!("Miglioramenti applicati. {kept}"));
        }
        ForgeLanguageNotSaved { error } => return Some(format!("Impossibile salvare la lingua di Forge: {error}")),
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
                "Impossibile avviare l'interfaccia di Hourgate: {error}\n\nLo strumento a riga di comando \
                 triaevum-forge può comunque preparare i giochi."
            ))
        }
        _ => return None,
    };
    Some(fixed.to_string())
}
