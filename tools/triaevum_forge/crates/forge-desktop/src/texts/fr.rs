// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! French (fr): every message of `en.rs`, in the same order.

use super::Msg;

pub fn text(msg: &Msg) -> Option<String> {
    use Msg::*;
    #[allow(unreachable_patterns)]
    let fixed = match *msg {
        WindowTitle => return Some(format!("{}", super::LAUNCHER_NAME)),
        DialogTitle => "Hourgate",
        NavHome => "Accueil",
        NavEnhancements => "Graphismes et mods",
        NavData => "Sauvegardes",
        NavDiagnostics => "Aide",
        NavAbout => "À propos",
        Checking => "Vérification des fichiers du jeu...",
        PickRom => "Installez votre jeu",
        RomLabel => "Votre fichier de jeu",
        Browse => "Parcourir...",
        UseExtracted => "Utiliser plutôt un dossier de fichiers extraits...",
        WhatForgeNeeds => "Quel fichier me faut-il ?",
        Subtitle => "Une copie du jeu Nintendo 3DS faite à partir de votre propre cartouche, au format .3ds ou .cci. Elle doit être déchiffrée : Hourgate ne peut pas le faire pour vous. Le jeu n'est jamais fourni ni téléchargé. Si vous avez déjà extrait le jeu, vous pouvez aussi choisir le dossier contenant code.bin, exheader.bin et romfs.bin.",
        PreparingHeading => "Installation du jeu",
        PreparingElapsed { minutes, seconds } => return Some(format!("Temps écoulé : {minutes}:{seconds:02}")),
        ProgressCount { done, total } => return Some(format!("{done} sur {total}")),
        PreparingElsewhere => "Le jeu s'installe dans une autre fenêtre",
        PreparingElsewhereBody => "Attendez la fin, puis choisissez « Revérifier ».",
        PrepareAgain => "Réinstaller depuis votre fichier de jeu",
        UpdateHeading { installed, present } => return Some(format!("Une nouvelle version de Hourwood est là ({installed} vers {present})")),
        UpdateHeadingVersion { present } => return Some(format!("Une nouvelle version de Hourwood est là ({present})")),
        UpdateHeadingPlain => "Une nouvelle version de Hourwood est là",
        UpdateBody => "Choisissez « Mettre à jour » pour l'utiliser. Votre fichier de jeu n'est pas nécessaire ; vos sauvegardes et paramètres sont conservés.",
        RepairBody => "« Réparer » remet ce qui manque. Vos sauvegardes et paramètres sont conservés.",
        NeedsGameInputHeading => "Votre fichier de jeu est à nouveau nécessaire",
        NeedsGameInputBody => "Il manque des fichiers du jeu. Choisissez votre fichier de jeu ci-dessous, puis « Réparer ».",
        Updating => "Installation de la mise à jour...",
        Repairing => "Réparation de l'installation...",
        Updated { version, kept } => {
            let version = if version.is_empty() { String::new() } else { format!(" vers {version}") };
            let kept = if kept {
                "Vos sauvegardes et paramètres ont été conservés."
            } else {
                "Vos sauvegardes ont été conservées."
            };
            return Some(format!("Mise à jour{version} terminée. {kept}"));
        }
        Repaired { kept } => {
            let kept = if kept {
                "Vos sauvegardes et paramètres ont été conservés."
            } else {
                "Vos sauvegardes ont été conservées."
            };
            return Some(format!("Réparation terminée. {kept}"));
        }
        AlreadyCurrent => "Cette installation utilise déjà ce paquet.",
        UpdateChanged { list } => return Some(format!("Modifications de la mise à jour : {list}")),
        RepairChanged { list } => return Some(format!("Modifications de la réparation : {list}")),
        ChangeCreated { file } => return Some(format!("{file} a été créé avec ses valeurs par défaut")),
        ChangeStandardLayout => "la disposition du HUD a été réinitialisée au profil standard",
        ChangeLanguage => "la langue de jeu choisie a été sélectionnée",
        ChangeRemoved { file } => return Some(format!("{file} a été supprimé")),
        ChangeOther { file } => return Some(format!("{file} a été modifié")),
        HudLayoutQuestion => "Réinitialiser la disposition du HUD au profil standard ?",
        HudLayoutBody => {
            "Votre disposition du HUD diffère du profil standard. « Garder la mienne » la laisse telle quelle ; \
             « Utiliser le standard » modifie ces paramètres :"
        }
        HudLayoutField { name, yours, standard } => {
            return Some(format!("{name} : votre valeur {yours}, standard {standard}"))
        }
        ButtonKeepMine => "Garder la mienne",
        ButtonUseStandard => "Utiliser le standard",
        DowngradeHeading => "Installer un paquet plus ancien ?",
        DowngradeBody { installed, present } => {
            return Some(format!(
                "Ce paquet ({present}) est plus ancien que celui qui est installé ({installed}). Installer quand même \
                 l'ancienne version ?"
            ))
        }
        ButtonInstallOlder => "Installer l'ancienne version",
        ButtonUpdateFromZip => "Mettre à jour depuis un .zip téléchargé...",
        PickUpdateZipTitle => "Choisissez le ZIP Hourwood téléchargé",
        CheckingUpdatePackage => "Vérification du paquet de mise à jour...",
        ZipPreviewHeading { version } => return Some(format!("Mettre à jour vers {version} ?")),
        ZipPreviewBody { installed, version } => return Some(format!("Les fichiers du programme Hourwood de cette installation sont remplacés ({installed} devient {version}). Vos sauvegardes, paramètres, états de sauvegarde, mods et téléchargements sont conservés. Hourgate se ferme pendant la mise à jour et se rouvre quand elle est terminée.")),
        ZipSigned { key } => return Some(format!("Signé par l'éditeur de Hourwood (clé {key}).")),
        ZipUnsigned => "Attention : ce paquet n'est pas signé par l'éditeur de Hourwood. Il n'est accepté que parce que l'exception pour développeurs est active.",
        ZipLocallyModified { list } => return Some(format!("Ces fichiers du paquet ont été modifiés sur cet ordinateur et sont remplacés : {list}")),
        ButtonUpdateNow => "Mettre à jour",
        UpdateHandingOff => "Mise à jour en cours : Hourgate se ferme maintenant et se rouvre quand la mise à jour est terminée.",
        UpdateRolledBack { error } => return Some(format!("La mise à jour n'a pas abouti, la version précédente a donc été restaurée. Vos sauvegardes et paramètres ont été conservés.\n\n{error}")),
        UpdateRefused { error } => return Some(format!("La mise à jour n'a pas démarré ; rien n'a été modifié.\n\n{error}")),
        UpdateRecoveryNeeded { error } => return Some(format!("La mise à jour interrompue n'a pas pu être annulée automatiquement. Choisissez « Réparer » pour réessayer ; « Jouer » reste bloqué jusque-là.\n\n{error}")),
        UpdateRecovered => "La mise à jour interrompue a été annulée ; la version précédente est revenue.",
        UpdateCompleted => "La mise à jour interrompue a été terminée.",
        ShowDetails => "Afficher les détails",
        HideDetails => "Masquer les détails",
        Dismiss => "Fermer",
        HomeHdDownload { megabytes } => return Some(format!("Des menus et icônes plus nets sont aussi téléchargés ({megabytes} Mo). Vous pouvez les désactiver dans « Graphismes et mods ».")),
        HomeHdReady => "Des menus et icônes plus nets sont inclus.",
        HomeHdOff => "Les menus et icônes plus nets sont désactivés. Vous pouvez les activer dans « Graphismes et mods ».",
        ButtonPrepare => "Installer",
        ButtonPlay => "Jouer",
        ButtonCheckGame => "Vérifier le jeu",
        ReadyTitle => "Prêt à jouer",
        SetupIntro => "Vous ne le faites qu'une fois.",
        SetupStepFile => "1. Choisissez votre fichier de jeu",
        SetupFileHint => "Un fichier .3ds ou .cci fait à partir de votre propre cartouche.",
        SetupStepStart => "3. Choisissez « Installer »",
        PreparingHint => "Cela ne se fait qu'une fois et peut prendre plusieurs minutes. Laissez cette fenêtre ouverte.",
        BackUpHint => "Met vos sauvegardes et paramètres dans un seul fichier .zip.",
        RestoreHint => "Remet une copie que vous avez faite. Vous voyez d'abord ce qui change.",
        ClearCacheHint => "Si l'image scintille ou s'affiche mal.",
        RebuildHint => "Si le jeu ne démarre pas. Prend plusieurs minutes ; les sauvegardes sont conservées.",
        RemoveGameHint => "Libère de l'espace disque. Vos sauvegardes sont conservées.",
        UninstallHint => "Montre quoi supprimer pour retirer Hourwood.",
        CheckHint => "Cherche des fichiers du jeu manquants ou endommagés.",
        ReportSaveHint => "Un .zip à joindre à votre question. Sans sauvegardes ni fichiers du jeu.",
        ReportCopyHint => "Les mêmes détails en texte, à coller dans un message.",
        TechnicalDetails => "Détails techniques",
        MoreAbout => "Crédits et téléchargement manuel",
        Advanced => "Pour les experts",
        HdSummary => "Les cœurs, boutons, menus et cartes en haute résolution.",
        ModSummary => "Des modèles plus détaillés pour Link et ses objets.",
        StatusPressButton { button } => return Some(format!("Choisissez « {button} » pour continuer.")),
        ButtonUpdate => "Mettre à jour",
        ButtonRepair => "Réparer",
        ButtonCancel => "Annuler",
        ButtonCheckInstallation => "Revérifier",
        ButtonChooseRom => "Choisir le fichier...",
        ButtonCopyDiagnostics => "Copier le rapport",
        ButtonViewDiagnostics => "Ouvrir l'aide",
        ButtonSupportedRevisions => "Versions acceptées",
        ButtonDataPage => "Sauvegardes",
        ButtonRetry => "Réessayer",
        ButtonContinue => "Continuer",
        ButtonOk => "OK",
        ButtonYes => "Oui",
        ButtonNo => "Non",
        WindowMinimize => "Réduire",
        WindowClose => "Fermer",
        ButtonOpenFolder => "Ouvrir le dossier",
        StatusSelectRom => "Choisissez d'abord votre fichier de jeu.",
        StatusChooseLanguage => "Choisissez la langue, puis « Installer ».",
        StatusReady => "Prêt à jouer.",
        StatusActionNeeded => "Une action est nécessaire : voir Accueil.",
        StatusCancelled => "Installation annulée. Ce qui était déjà installé fonctionne toujours.",
        StatusPreparingElsewhere => "Le jeu s'installe dans une autre fenêtre.",
        LanguageSaved => "Langue enregistrée. Elle sera utilisée au prochain démarrage du jeu.",
        NoLanguages => "Les langues de votre jeu s'affichent ici une fois le fichier choisi.",
        GameLanguage => "Langue du jeu",
        Recognizing => "Lecture de votre fichier de jeu...",
        RomNotRecognized => "Ce fichier ne convient pas",
        ChooseLanguage => "2. Choisissez la langue du jeu",
        LanguageForInstall => "Vous pourrez la changer plus tard, ici ou dans le jeu.",
        LanguageInstalled => "Un changement est visible au prochain démarrage du jeu.",
        RomRecognized { label } => return Some(format!("Jeu trouvé : {label}")),
        LanguagesUnreadable { error } => {
            return Some(format!("Les langues du jeu sont lues pendant l'installation. {error}"))
        }
        LanguageChosen { label } => return Some(format!("Langue du jeu pour cette installation : {label}.")),
        LanguageSettingsUnreadable { error } => {
            return Some(format!("Impossible de lire les paramètres de langue du jeu : {error}"))
        }
        Starting => "Démarrage de la préparation du jeu...",
        DownloadingHdFirst => "Téléchargement des textures HD avant la préparation du jeu...",
        DownloadingModFirst => "Téléchargement du mod activé avant la préparation du jeu...",
        DownloadAmount { done, total } => return Some(format!("Images supplémentaires : {done} Mo sur {total}. Leur serveur est parfois lent.")),
        ReadyDialog => return Some(format!("Le jeu est prêt. Vous pouvez lancer {} maintenant.", super::title_name())),
        CloseWhileBusy => "Le jeu est encore en cours d'installation. Fermer quand même ?",
        ConfirmCancel => "Arrêter l'installation ? Ce qui était déjà installé fonctionne toujours.",
        EnhancementsBody => "Cochez ce que vous voulez, puis « Appliquer les modifications ». Le jeu fonctionne aussi sans.",
        HdHeading => "Menus et icônes plus nets (recommandé)",
        HdDescription { title, version, author, credits, license } => {
            return Some(format!(
                "{title} {version} par {author} (crédits : {credits}) : textures HD pour le HUD, les menus et \
                 TopScreen, dans la langue de jeu choisie ici ou en jeu. Sous licence {license} : Hourgate ne le \
                 distribue pas. Hourgate télécharge l'archive originale de l'auteur depuis GameBanana, la vérifie et la \
                 conserve dans votre dossier de données privé. Si le téléchargement ne fonctionne pas, téléchargez \
                 le zip depuis la page du mod et sélectionnez-le ici. Merci à RLG (M-1) pour SingleScreen, le mod \
                 sur lequel repose le TopScreen de Hourgate."
            ))
        }
        HdDownload => "Télécharger maintenant",
        SelectZip => "Sélectionner un .zip...",
        SelectFolder => "Sélectionner le dossier extrait...",
        ModPage => "Page du mod",
        License => "Licence",
        HdAutoDownload => "Utiliser les menus et icônes plus nets",
        NotAvailable => "Non disponible pour cette version du jeu.",
        CheckingStored => "Vérification des fichiers stockés...",
        HdCheckFailed { error } => return Some(format!("Impossible de vérifier les textures HD : {error}")),
        HdReady => "Téléchargé et prêt à l'emploi.",
        HdArchive => "Téléchargé et prêt à l'emploi.",
        HdMissingAuto { megabytes } => return Some(format!("Pas encore téléchargé ({megabytes} Mo). Le téléchargement se fait avec « Installer » ou « Appliquer les modifications ».")),
        HdMissing => "Désactivé : le jeu affiche ses menus et icônes d'origine.",
        ModHeading => "Mods facultatifs",
        ModDescription { title, version, author, testing, tools, license } => {
            return Some(format!(
                "{title} {version} par {author} : modèles plus fidèles pour Link et ses objets. Tests : {testing}. \
                 Outils : {tools}. Sous licence {license} : Hourgate ne le distribue pas. Hourgate télécharge l'archive \
                 originale de l'auteur depuis GameBanana, la vérifie et l'applique uniquement à vos données de jeu \
                 locales. Si le téléchargement ne fonctionne pas, téléchargez l'archive depuis la page du mod et \
                 sélectionnez-la ici."
            ))
        }
        ModCheckbox { title } => return Some(format!("Utiliser {title}")),
        ModDownload => "Télécharger maintenant",
        SelectRar => "Sélectionner un .rar...",
        ModSettingsUnreadable { error } => return Some(format!("Impossible de lire les paramètres du mod : {error}")),
        ModCheckFailed { error } => return Some(format!("Impossible de vérifier les fichiers du mod : {error}")),
        ModMissingEnabled => "Pas encore téléchargé. Le téléchargement se fait avec « Installer » ou « Appliquer les modifications ».",
        ModOff => "Désactivé : le jeu utilise ses modèles d'origine.",
        ModOn => "Téléchargé et prêt à l'emploi.",
        ModOffKept => "Désactivé : le jeu utilise ses modèles d'origine. Le téléchargement est conservé.",
        ApplyModChange => " Cliquez sur « Appliquer les modifications » pour l'appliquer.",
        HdDownloadFailed { error } => return Some(format!("Échec du téléchargement des textures HD : {error} Le jeu est préparé avec les textures natives. Téléchargez le zip depuis la page du mod et sélectionnez-le avec « Sélectionner un .zip... », puis appliquez les modifications.")),
        ModDownloadFailed { error } => {
            return Some(format!(
                "Échec du téléchargement du mod : {error} Le jeu est préparé avec les modèles natifs. Téléchargez \
                 l'archive depuis la page du mod et sélectionnez-la avec « Sélectionner un .rar... »."
            ))
        }
        ManualHdFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nTéléchargez {archive} depuis la page du mod ({page}) et sélectionnez-le avec \
                 « Sélectionner un .zip... »."
            ))
        }
        ManualModFailure { error, archive, page } => {
            return Some(format!(
                "{error}\n\nTéléchargez {archive} depuis la page du mod ({page}) et sélectionnez-le avec \
                 « Sélectionner un .rar... »."
            ))
        }
        VerifyingArchive => "Vérification de l'archive sélectionnée...",
        VerifyingTextures => "Vérification des textures extraites...",
        VerifyingFiles => "Vérification des fichiers extraits...",
        DownloadingHd => "Téléchargement des textures HD...",
        DownloadingMod { title } => return Some(format!("Téléchargement de {title}...")),
        HdReadyReinstall => "Textures HD prêtes. Cliquez sur « Appliquer les modifications » pour les utiliser.",
        ModReadyReinstall { title } => return Some(format!("{title} est prêt. Cliquez sur « Appliquer les modifications » pour l'utiliser.")),
        HdArchiveApplied => "Archive de textures HD prête. Elle est appliquée par cette installation.",
        DownloadsFolderNote => {
            "Hourgate conserve dans ce dossier les archives qu'il télécharge, ainsi qu'une copie vérifiée de chaque \
             archive que vous sélectionnez. Sans réseau, téléchargez l'archive depuis la page du mod sur n'importe \
             quel appareil et sélectionnez-la avec les boutons ci-dessus."
        }
        ModSettingSaveFailed { error } => {
            return Some(format!("Impossible d'enregistrer le paramètre du mod : {error}"))
        }
        RevisionsUnreadable { error } => {
            return Some(format!("Impossible de lire les révisions du jeu prises en charge : {error}"))
        }
        PickRomTitle => "Choisissez votre fichier de jeu (.3ds ou .cci)",
        FilterRom => "ROM Nintendo 3DS",
        Filter3ds => "Image 3DS",
        FilterCci => "Image CCI",
        PickExtractedTitle => "Sélectionnez les données de jeu extraites",
        PickArchive { name } => return Some(format!("Sélectionnez {name}")),
        PickArchiveFallbackHd => "Sélectionnez le zip du pack de textures",
        PickArchiveFallbackMod => "Sélectionnez l'archive",
        FilterTexturePack => "Archive de pack de textures",
        PickFolder { title } => return Some(format!("Sélectionnez le dossier extrait de {title}")),
        FilterModArchive => "Archive de mod",
        DataBody => "Protégez vos sauvegardes, ou remettez-les en place.",
        DataFolder => "Dossier de données",
        ForgeLog => "Journal de Hourgate",
        DataYourFiles => "Où sont vos fichiers",
        DataEntryLabel { name } => {
            return Some(
                match name {
                    "save_data" => "Sauvegardes",
                    "save_states" => "États de sauvegarde",
                    "save_states_default" => "États de sauvegarde restés dans l'ancien dossier",
                    "config" => "Paramètres",
                    "runtime_config" => "Fichier de paramètres du jeu",
                    "topscreen_config" => "Disposition du HUD",
                    "controls_config" => "Commandes",
                    "game_language" => "Langue du jeu",
                    "romfs_mods" => "Choix des mods",
                    "savestates_index" => "Liste des états de sauvegarde",
                    "environments" => "Environnements",
                    "imgui_layout" => "Disposition de la fenêtre F1",
                    "imgui_layout_legacy" => "Disposition de la fenêtre F1 d'une ancienne version",
                    "android_host_config" => "Paramètres d'affichage Android",
                    "touch_preferences" => "Commandes tactiles",
                    "texture_load" => "Votre pack de textures",
                    "texture_dump" => "Textures exportées",
                    "mods" => "Mods",
                    "downloads" => "Téléchargements",
                    "sources" => "Copie de votre fichier de jeu",
                    "titles" => "Le jeu",
                    "cache" => "Cache de chargement",
                    "shader_seeds" => "Cache graphique de l'installation",
                    "interior_sun" => "Données d'éclairage intérieur",
                    "renderer_cache" => "Cache du moteur de rendu",
                    "translator_cache" => "Cache du traducteur",
                    "game_logs" => "Journaux du jeu",
                    "forge_logs" => "Journaux de Hourgate",
                    "crash_dumps" => "Rapports de plantage",
                    "android_diagnostics" => "Rapports de démarrage",
                    "texture_load_legacy" => "Pack de textures dans le dossier d'Azahar",
                    "save_states_legacy" => "États sauvegardés dans l'ancien dossier",
                    "game_logs_legacy" => "Journaux du jeu dans l'ancien dossier",
                    "crash_dumps_legacy" => "Rapports de plantage dans l'ancien dossier",
                    "active_title" => "Fiche du jeu installé",
                    other => other,
                }
                .to_string(),
            )
        }
        DataCategoryHelp { category } => {
            return Some(
                match category {
                    "saves" => {
                        "Les fichiers de sauvegarde du jeu lui-même, comme sur la cartouche. Toujours inclus dans vos \
                         copies de sauvegarde."
                    }
                    "save_states" => {
                        "États de sauvegarde (F5/F8 et menu des états de sauvegarde) avec leurs images. Toujours \
                         inclus dans vos copies de sauvegarde."
                    }
                    "settings" => {
                        "Vos paramètres : graphismes, disposition du HUD, commandes, langue du jeu et environnements, \
                         ainsi que la disposition de la fenêtre F1. Toujours inclus dans vos copies de sauvegarde."
                    }
                    "textures" => {
                        "Un pack de textures que vous avez ajouté vous-même, et les textures exportées depuis le jeu. \
                         Votre pack peut être ajouté à une copie de sauvegarde ; les textures exportées n'y sont \
                         jamais incluses."
                    }
                    "enhancements" => {
                        "Mods et archives téléchargées. Comme ils peuvent être téléchargés à nouveau, une copie de \
                         sauvegarde ne les inclut que si vous le choisissez."
                    }
                    "generated" => {
                        "Créé par Hourgate à partir de votre ROM. Jamais inclus dans une copie de sauvegarde : Hourgate le \
                         recrée à partir de votre ROM, et il ne doit pas être partagé."
                    }
                    "logs" => {
                        "Journaux et rapports de plantage pour le dépannage. Jamais inclus dans une copie de \
                         sauvegarde ; « Diagnostic » les utilise."
                    }
                    _ => "Fichiers utilisés par Hourgate.",
                }
                .to_string(),
            )
        }
        DataNotCreated => "pas encore créé",
        DataOriginDefault => "Emplacement par défaut",
        DataOriginExplicit => "Défini par vous",
        DataOriginLegacy => "Ancienne version",
        DataBackupInclude => "Dans chaque copie de sauvegarde",
        DataBackupOptional => "Dans une copie de sauvegarde si vous le choisissez",
        DataBackupExclude => "Exclu des copies de sauvegarde",
        ButtonWhatIsThis => "Qu'est-ce que c'est ?",
        ButtonHideHelp => "Masquer l'aide",
        DataActionsHeading => "En cas de problème",
        ButtonBackUp => "Sauvegarder...",
        ButtonRestore => "Restaurer...",
        ButtonClearCache => "Vider le cache graphique",
        ButtonRebuild => "Reconstruire le jeu",
        ButtonRemoveGame => "Supprimer le jeu...",
        ButtonUninstallHelp => "Désinstaller",
        ButtonChooseBackupFile => "Choisir l'emplacement...",
        ButtonConfirmRestore => "Restaurer ces fichiers",
        ButtonConfirmClear => "Vider le cache",
        ButtonConfirmRebuild => "Reconstruire maintenant",
        ButtonConfirmRemove => "Supprimer le jeu",
        ButtonRecover => "Terminer la récupération",
        BackupPanelBody { files, size } => {
            return Some(format!(
                "Une copie de sauvegarde contient vos sauvegardes, états de sauvegarde et paramètres : {files} \
                 fichiers, {size}. C'est un seul fichier .zip que vous pouvez conserver n'importe où."
            ))
        }
        BackupOptionalHeading => "Inclure aussi (non sélectionné par défaut) :",
        BackupExcludedNote => "Non inclus : le jeu lui-même, les caches et les journaux. Hourgate les recrée si besoin.",
        BackupDone { path, size } => return Some(format!("Copie de sauvegarde enregistrée ({size}) : {path}")),
        FilterBackup => "Copie de sauvegarde Hourgate",
        SaveBackupTitle => "Enregistrer la copie de sauvegarde",
        OpenBackupTitle => "Choisir une copie de sauvegarde à restaurer",
        RestoreHeading { created, platform } => {
            return Some(format!("Copie de sauvegarde du {created}, créée sur {platform}"))
        }
        RestoreOtherPlatform { platform } => {
            return Some(format!(
                "Cette copie de sauvegarde a été créée sur {platform}. Les sauvegardes, les états de sauvegarde, la \
                 disposition du HUD, la langue du jeu et les environnements sont restaurés ; les paramètres \
                 d'affichage, de commandes et de fenêtre restent tels qu'ils sont ici."
            ))
        }
        RestoreDifferentRevision => {
            "Cette copie de sauvegarde a été créée avec une autre révision du jeu que celle installée ici."
        }
        RestoreUnavailable { path } => {
            return Some(format!(
                "Un paramètre de cette copie de sauvegarde désigne un dossier qui n'existe pas ici ; il reste \
                 inchangé : {path}"
            ))
        }
        RestoreKeptExisting { path } => {
            return Some(format!(
                "Un fichier de cette copie de sauvegarde n'est pas restauré, celui d'ici est conservé : {path}"
            ))
        }
        RestoreGroupLine { label, replaced, added, removed } => {
            return Some(format!("{label} : {replaced} remplacés, {added} ajoutés, {removed} supprimés"))
        }
        RestoreKeptSettings { files } => return Some(format!("Ces paramètres restent tels qu'ils sont ici : {files}")),
        RestoreSkipped { labels } => return Some(format!("Non restauré ici : {labels}")),
        RestoreSnapshotNote { path } => {
            return Some(format!(
                "Avant toute modification, Hourgate copie chaque fichier qu'il remplace ou supprime dans un dossier de \
                 restauration dans {path}. Si la restauration est interrompue, Hourgate remet vos fichiers précédents \
                 en place avant que vous puissiez jouer."
            ))
        }
        RestoreDone { path } => {
            return Some(format!("Restauration terminée. Les fichiers remplacés sont conservés dans {path}"))
        }
        ClearCacheBody { size } => return Some(format!("Ceci supprime le cache graphique ({size}). Le jeu le recrée : le prochain démarrage peut être plus long.")),
        ClearCacheEmpty => "Il n'y a pas de cache graphique à vider.",
        ClearCacheDone => "Le cache graphique a été vidé.",
        RemoveGameBody { size } => return Some(format!("Ceci supprime le jeu de cet ordinateur ({size}). Vos sauvegardes et paramètres restent. Pour rejouer, il vous faudra votre fichier de jeu.")),
        RemoveGameKeep => "Vos mods et téléchargements restent aussi : inutile de les télécharger à nouveau.",
        RemoveGameDone => "Le jeu a été supprimé. Choisissez votre fichier de jeu dans Accueil pour le réinstaller.",
        RebuildBody { size } => return Some(format!("Ceci réinstalle le jeu à partir des fichiers déjà présents sur cet ordinateur ({size}). Vos sauvegardes et paramètres restent. Cela peut prendre plusieurs minutes.")),
        RebuildNoSource => "Les fichiers nécessaires manquent. Choisissez votre fichier de jeu dans Accueil pour réinstaller le jeu.",
        RebuildDone => "Le jeu a été reconstruit.",
        UninstallWindows { path } => {
            return Some(format!(
                "Faites d'abord une copie de sauvegarde de vos fichiers, puis supprimez ce dossier : {path}. Rien \
                 d'autre n'a été installé sur cet ordinateur."
            ))
        }
        UninstallPortable { path } => {
            return Some(format!(
                "Faites d'abord une copie de sauvegarde de vos fichiers, puis supprimez ce dossier : {path}"
            ))
        }
        UninstallAppImage { appimage, path } => {
            return Some(format!(
                "Faites d'abord une copie de sauvegarde de vos fichiers. Supprimez ensuite l'AppImage ({appimage}) \
                 et, si vous ne voulez plus de vos sauvegardes, ce dossier : {path}"
            ))
        }
        UninstallFlatpak { id, path } => {
            return Some(format!(
                "Faites d'abord une copie de sauvegarde de vos fichiers. Exécutez ensuite : flatpak uninstall {id}. \
                 Vos fichiers restent dans {path} ; supprimez vous-même ce dossier si vous le souhaitez."
            ))
        }
        UninstallMacApp { path } => {
            return Some(format!(
                "Sauvegardez d'abord vos fichiers. Placez ensuite Hourgate.app dans la Corbeille et, si vous ne voulez \n                 plus vos sauvegardes, supprimez ce dossier : {path}"
            ))
        }
        UninstallAndroid { path } => {
            return Some(format!(
                "Exportez d'abord vos fichiers. La désinstallation de l'application supprime son stockage propre, y \
                 compris {path}."
            ))
        }
        UninstallExternal => {
            "Ces dossiers vous appartiennent, en dehors de l'installation ; Hourgate ne les supprime jamais :"
        }
        UninstallKeep => {
            "Si vous risquez de réinstaller, conservez vos mods et téléchargements : Hourgate n'aura alors pas besoin de \
             les télécharger à nouveau."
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
            "Hourwood est en cours d'exécution. Fermez le jeu pour faire une copie de sauvegarde, restaurer ou \
             nettoyer."
        }
        DataForgeRunning => "Une autre fenêtre travaille sur le jeu. Attendez qu'elle ait terminé.",
        DataRecoveryPending => {
            "Une restauration a été interrompue. Terminez la récupération pour remettre vos fichiers précédents en \
             place ; « Jouer » reste bloqué jusque-là."
        }
        RecoveryDone => "La restauration interrompue a été annulée ; vos fichiers précédents sont de retour.",
        DataLoading => "Recherche de l'emplacement de vos fichiers...",
        DataBackingUp => "Copie de sauvegarde de vos fichiers...",
        DataCheckingBackup => "Vérification de la copie de sauvegarde...",
        DataRestoring => "Restauration de vos fichiers...",
        DataClearingCache => "Vidage du cache graphique...",
        DataRemovingGame => "Suppression du jeu...",
        DataRebuilding => "Reconstruction du jeu...",
        DataRecovering => "Annulation de la restauration interrompue...",
        DiagnosticsBody => "Un problème ? Essayez dans cet ordre.",
        StateLabel { state } => return Some(format!("État du jeu : {state}")),
        Copied => "Copié dans le presse-papiers.",
        LastGameRun { started, seconds, meaning } => {
            return Some(format!("Dernière session de jeu : démarrée {started}, durée {seconds} s, {meaning}."))
        }
        GameRunning => "Le jeu est en cours d'exécution.",
        NoGameRun => "Le jeu n'a pas encore été lancé d'ici.",
        CollectingDiagnostics => "Préparation du rapport...",
        DiagnosticsFailed { error } => return Some(format!("Le diagnostic n'a pas pu être collecté : {error}")),
        GameLogFolder => "Journal du jeu",
        BundleContents => {
            "« Enregistrer l'archive d'assistance... » écrit un zip contenant ces fichiers, sans noms d'utilisateur ni \
             dossiers d'installation. Il ne contient jamais de sauvegardes, d'états de sauvegarde, de données de jeu \
             ni de fichiers de vidage de plantage."
        }
        BundleOmitted { name, reason } => return Some(format!("Exclu : {name} ({reason})")),
        ButtonSaveBundle => "Enregistrer un rapport...",
        SaveBundleTitle => "Enregistrer l'archive d'assistance",
        FilterZip => "Archive zip",
        BundleSaved { path } => return Some(format!("Archive d'assistance enregistrée : {path}")),
        BundleFailed { error } => return Some(format!("L'archive d'assistance n'a pas pu être enregistrée : {error}")),
        SteamDeckHeading => "Steam Deck et manettes",
        SteamDeckBody => {
            "Hourgate fonctionne sans souris : Tab et Maj+Tab passent d'une commande à l'autre, Entrée active celle qui \
             est en surbrillance et Échap ferme une boîte de dialogue. Sur Steam Deck, préparez le jeu en mode \
             Bureau, puis ajoutez l'AppImage à Steam comme jeu non-Steam (sans Proton). Dans ses paramètres de \
             manette, choisissez le modèle Steam Input « Gamepad with Mouse Trackpad » (manette avec pavé tactile \
             en souris) : les sticks et les boutons restent une manette pour le jeu, et le pavé tactile droit \
             déplace le pointeur et clique, si bien que Hourgate s'utilise aussi en mode Jeu."
        }
        Version { version } => return Some(format!("Version {version}")),
        AboutBody => return Some(format!("{} fait tourner votre propre copie du jeu sur votre ordinateur. C'est un logiciel libre (licence publique générale GNU, version 3 ou ultérieure) sans aucun fichier du jeu.", super::title_name())),
        AboutCredits => "Hourwood est une version modifiée de TriAevum, de coccofresco et de ses contributeurs ; l'essentiel de ce qui fait tourner le jeu est leur travail. L'interface, la caméra, les commandes, ce lanceur et de nombreuses corrections sont propres à Hourwood. Merci à RLG (M-1), dont SingleScreen a montré la voie vers l'écran unique, et à chubbycubby pour les images d'interface HD et à Henriko Magnifico pour les packs de textures 4K, que vous pouvez ajouter.",
        SupportedRevisions => "Jeux compatibles",
        NoSupportedRevisions => "Ce paquet n'indique aucune révision du jeu prise en charge.",
        ProjectPage => "Page du projet",
        UserGuide => "Guide de l'utilisateur",
        ForgeLanguage => "Langue de ce lanceur",
        ForgeLanguageNote => "La langue du jeu se choisit dans Accueil.",
        SelfUpdateHeading { version } => return Some(format!("Hourgate {version} est disponible")),
        SelfUpdateBody { megabytes } => return Some(format!("Un seul clic met à jour Hourgate et les deux jeux ({megabytes} Mo à télécharger). Vos sauvegardes et paramètres sont conservés.")),
        SelfUpdateByHand => "Téléchargez-la depuis sa page et installez-la par-dessus celle-ci. Vos sauvegardes et paramètres sont conservés.",
        ButtonSelfUpdate => "Mettre à jour Hourgate",
        ButtonSelfUpdatePage => "Ouvrir la page de téléchargement",
        SelfUpdateNews => "Nouveautés",
        SelfUpdateRunning => "Mise à jour de Hourgate",
        SelfUpdateDownload { done, total } => return Some(format!("Téléchargement : {done} Mo sur {total}")),
        SelfUpdateInstalling => "Installation. Hourgate se ferme et se rouvre tout seul.",
        SelfUpdateDone { version } => return Some(format!("Hourgate est maintenant en version {version}. Vos sauvegardes et paramètres ont été conservés.")),
        SelfUpdateFailed { error } => return Some(format!("Hourgate n'a pas pu être mis à jour. Vos sauvegardes sont intactes et vous pouvez réessayer.\n\n{error}")),
        SelfUpdateNoRoom { gigabytes } => return Some(format!("La mise à jour a besoin de {gigabytes} Go libres sur le disque où se trouve Hourgate. Faites de la place, puis réessayez.")),
        SelfUpdateStop => "Arrêter la mise à jour ? La prochaine fois, tout sera téléchargé à nouveau.",
        SelfUpdateStopped => "Mise à jour arrêtée. Rien n'a changé.",
        SelfUpdateCheckbox => "Chercher une nouvelle version à l'ouverture de Hourgate",
        SelfUpdateCheckboxNote => "Hourgate demande seulement à GitHub quelle est la dernière version. Rien n'est téléchargé sans votre accord.",
        StateOn => "Votre choix : activé",
        StateOff => "Votre choix : désactivé",
        StateApplied => "Utilisé dans votre jeu.",
        StateNotApplied => "Non utilisé dans votre jeu.",
        StateApplyPending => "Votre jeu n'a pas encore ce changement : choisissez « Appliquer les modifications ».",
        StateAppliedLater => "Utilisé dès que le jeu est installé.",
        HdPreferenceNotSaved { error } => return Some(format!("Le choix de l'interface HD n'a pas pu être enregistré : {error}")),
        TexturesHeading => "Votre pack de textures",
        TexturesDescription => "Votre propre pack de textures Azahar ou Citra, en dossier ou en .zip. Il est copié : l'original ne change pas.",
        HenrikoHeading => "Textures 4K de Henriko Magnifico",
        TexturesHenriko { game } => return Some(format!("Téléchargez le pack de {game} sur la page de Henriko, puis importez ici le .zip tel quel. La version 1080p est plus légère et convient à un écran 1080p.")),
        ButtonHenriko => "Obtenir le pack 4K",
        TexturesImported { files } => return Some(format!("Importé : {files} fichiers")),
        TexturesNone => "Importé : aucun pack de textures pour l'instant",
        TexturesLoadCheckbox => "Utiliser mon pack de textures",
        TexturesApplied => "Appliqué : le jeu le charge au démarrage",
        TexturesShadowedSettings => "Non chargé : F1 > Materials > Texture packs indique un autre dossier (ci-dessous).",
        TexturesShadowedEnvironment => "Non chargé : la variable d'environnement OOT3D_AZAHAR_LOAD_DIRECTORY indique un autre dossier (ci-dessous).",
        TexturesShadowedAzahar => "Non chargé : le jeu charge encore le pack du dossier d'Azahar (ci-dessous). Importez-le pour utiliser le dossier de votre installation.",
        TexturesOlderProfile => "Pas encore chargé : cliquez sur « Appliquer les modifications » pour que le jeu utilise ce dossier.",
        TexturesLegacy => "Un pack de textures se trouve dans le dossier d'Azahar. Importez-le pour le garder avec cette installation ; l'original reste à sa place.",
        ButtonUseThisFolder => "Utiliser le dossier de l'installation",
        ButtonImportTextureFolder => "Importer un dossier...",
        ButtonImportTextureZip => "Importer un .zip...",
        ButtonImportLegacy => "L'importer",
        TexturesImporting => "Vérification et copie de votre pack de textures...",
        TexturesChoosing => "Choisissez votre pack de textures dans la fenêtre...",
        TexturesImportDone { textures, files } => return Some(format!("Pack de textures importé : {textures} textures dans {files} fichiers. « Charger les textures personnalisées » est activé.")),
        TexturesImportOtherTitle { title } => return Some(format!("Il a été fait pour {title} ; les textures sont reconnues par leur contenu, il fonctionne donc ici aussi.")),
        TexturesOtherGame { made_for, game } => return Some(format!("Ce pack est fait pour {made_for} et ne sert à rien dans {game}. Rien n'a été modifié. Choisissez {made_for} dans l'accueil, puis importez-le là.")),
        TexturesImportFailed { error } => return Some(format!("Le pack de textures n'a pas été importé : {error}. Votre pack précédent est inchangé.")),
        TexturesSettingsFailed { error } => return Some(format!("Le réglage des textures n'a pas pu être modifié : {error}")),
        TexturesFlatQuestion => "Ce pack n'a pas de dossier au nom d'un jeu. Le placer quand même sous le jeu installé ?",
        ButtonPlaceIt => "Le placer",
        PickTexturesFolder => "Sélectionnez le dossier de votre pack de textures",
        PickTexturesZip => "Sélectionnez votre pack de textures (.zip)",
        CustomRomfsHeading => "Remplacer des fichiers du jeu (experts)",
        CustomRomfsWarning => "Non pris en charge : peut casser le jeu ; non couvert par l'assistance.",
        CustomRomfsDescription => "Pour vos propres expériences : les fichiers de ce dossier remplacent les fichiers du jeu ayant le même chemin RomFS, par exemple actor/zelda_link_boy_new.zar. Seuls les fichiers que le jeu possède sont remplacés ; au plus 4096 fichiers de 64 Mo chacun au maximum, 1 Go au total. Un fichier facultatif triaevum-custom-romfs.json peut nommer l'ensemble. Hourwood n'empaquette ni ne partage jamais ces fichiers.",
        CustomRomfsFiles { files } => return Some(format!("Dans le dossier : {files} fichiers")),
        CustomRomfsNamed { name, files } => return Some(format!("Dans le dossier : {name}, {files} fichiers")),
        CustomRomfsEmpty => "Dans le dossier : rien pour l'instant",
        CustomRomfsRejected { reason } => return Some(format!("Inutilisable : {reason}")),
        CustomRomfsFlagged { reason } => return Some(format!("Remarque : {reason}")),
        CustomRomfsCheckbox => "Utiliser le dossier RomFS personnalisé",
        CustomRomfsConfirm => "Activer le dossier RomFS personnalisé ? Non pris en charge : peut casser le jeu ; non couvert par l'assistance. Vous pouvez le désactiver et appliquer à nouveau les modifications à tout moment.",
        ButtonTurnOn => "L'activer",
        CustomRomfsApplied { files } => return Some(format!("Appliqué : {files} fichiers remplacent ceux du jeu")),
        ApplyHeading => "Appliquer les modifications",
        ApplyPending => "Vous avez changé quelque chose. Choisissez « Appliquer les modifications » pour l'utiliser dans le jeu.",
        ApplyCurrent => "Votre jeu utilise déjà ces choix.",
        ApplyNotInstalled => "Installez d'abord le jeu dans Accueil. Vos choix seront alors utilisés.",
        ButtonApplyChanges => "Appliquer les modifications",
        HudLayoutPolicyAsk => "Vous avez déplacé des éléments à l'écran du jeu. On vous demandera avant de les changer.",
        ApplyingEnhancements => "Application de vos choix d'améliorations...",
        ApplyChanged { list } => return Some(format!("Modifications de l'application : {list}")),
        EnhancementsLoading => "Lecture de l'état des améliorations...",
        EnhancementsGameRunning => "Le jeu est en cours d'exécution : fermez-le pour appliquer les modifications ou changer le réglage des textures.",
        EnhancementsStatusFailed { error } => return Some(format!("Impossible de lire l'état des améliorations : {error}")),
        SettingNotSaved { error } => return Some(format!("Le réglage n'a pas pu être enregistré : {error}")),
        SavingSetting => "Enregistrement du réglage...",
        DataInactive => "Inutilisé",
        DataOldProfileNote => "Certains fichiers sont encore dans les dossiers d'une ancienne version. Choisissez « Mettre à jour » ou « Réparer » dans Accueil, ou « Appliquer les modifications » dans « Graphismes et mods », pour utiliser les nouveaux dossiers.",
        EnhancementsApplied { kept } => {
            let kept = if kept { "Vos sauvegardes et paramètres ont été conservés." } else { "Vos sauvegardes ont été conservées." };
            return Some(format!("Améliorations appliquées. {kept}"));
        }
        ForgeLanguageNotSaved { error } => {
            return Some(format!("Impossible d'enregistrer la langue de Hourgate : {error}"))
        }
        Size { value, power } => {
            let unit = match power {
                0 => "o",
                1 => "Ko",
                2 => "Mo",
                3 => "Go",
                _ => "To",
            };
            return Some(format!("{} {unit}", value.replace('.', ",")));
        }
        GuiFailed { error } => {
            return Some(format!(
                "Échec de l'interface graphique de Hourgate : {error}\n\nL'outil en ligne de commande \
                 triaevum-forge peut toujours préparer des jeux."
            ))
        }
        _ => return None,
    };
    Some(fixed.to_string())
}
