// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! English, the complete table and every other language's fallback. Texts
//! the Python Forge window showed keep its wording (`forge_gui.py`).

use super::Msg;

pub fn text(msg: &Msg) -> String {
    use Msg::*;
    let fixed = match *msg {
        WindowTitle => return format!("{}", super::LAUNCHER_NAME),
        DialogTitle => "Hourgate",
        NavHome => "Home",
        NavEnhancements => "Graphics & mods",
        NavData => "Saves & backups",
        NavDiagnostics => "Help",
        NavAbout => "About",
        Checking => "Checking the game files...",
        PickRom => "Set up your game",
        RomLabel => "Your game file",
        Browse => "Browse...",
        UseExtracted => "Use a folder with extracted files instead...",
        WhatForgeNeeds => "Which file do I need?",
        Subtitle => "A copy of the Nintendo 3DS game made from your own cartridge, as a .3ds or .cci file. It must be decrypted: Hourgate cannot decrypt it for you. The game itself is never included or downloaded. If you already extracted the game, you can also choose the folder with code.bin, exheader.bin and romfs.bin.",
        PreparingHeading => "Setting up the game",
        PreparingElapsed { minutes, seconds } => return format!("Elapsed: {minutes}:{seconds:02}"),
        ProgressCount { done, total } => return format!("{done} of {total}"),
        PreparingElsewhere => "The game is being set up in another window",
        PreparingElsewhereBody => "Wait until it is done, then press Check again.",
        PrepareAgain => "Set up again from your game file",
        UpdateHeading { installed, present } => return format!("A new version of Hourwood is here ({installed} to {present})"),
        UpdateHeadingVersion { present } => return format!("A new version of Hourwood is here ({present})"),
        UpdateHeadingPlain => "A new version of Hourwood is here",
        UpdateBody => "Press Update to use it. You do not need your game file, and your saves and settings are kept.",
        RepairBody => "Repair puts back what is missing. Your saves and settings are kept.",
        NeedsGameInputHeading => "Your game file is needed again",
        NeedsGameInputBody => "Some files of the game are missing. Choose your game file below, then press Repair.",
        Updating => "Installing the update...",
        Repairing => "Repairing the installation...",
        Updated { version, kept } => {
            let version = if version.is_empty() { String::new() } else { format!(" to {version}") };
            let kept = if kept { "Your saves and settings were kept." } else { "Your saves were kept." };
            return format!("Updated{version}. {kept}");
        }
        Repaired { kept } => {
            let kept = if kept { "Your saves and settings were kept." } else { "Your saves were kept." };
            return format!("Repaired. {kept}");
        }
        AlreadyCurrent => "This installation already uses this package.",
        UpdateChanged { list } => return format!("Update changed: {list}"),
        RepairChanged { list } => return format!("Repair changed: {list}"),
        ChangeCreated { file } => return format!("{file} was created with its defaults"),
        ChangeStandardLayout => "the HUD layout was reset to the standard profile",
        ChangeLanguage => "the game language you chose was selected",
        ChangeRemoved { file } => return format!("{file} was removed"),
        ChangeOther { file } => return format!("{file} was changed"),
        HudLayoutQuestion => "Reset the HUD layout to the standard profile?",
        HudLayoutBody => {
            "Your HUD layout differs from the standard profile. Keep mine leaves it as it is; Use standard changes \
             these settings:"
        }
        HudLayoutField { name, yours, standard } => return format!("{name}: yours {yours}, standard {standard}"),
        ButtonKeepMine => "Keep mine",
        ButtonUseStandard => "Use standard",
        DowngradeHeading => "Install an older package?",
        DowngradeBody { installed, present } => {
            return format!(
                "This package ({present}) is older than the installed one ({installed}). Install the older version \
                 anyway?"
            )
        }
        ButtonInstallOlder => "Install older version",
        ButtonUpdateFromZip => "Update from a downloaded .zip...",
        PickUpdateZipTitle => "Choose the downloaded Hourwood ZIP",
        CheckingUpdatePackage => "Checking the update package...",
        ZipPreviewHeading { version } => return format!("Update to {version}?"),
        ZipPreviewBody { installed, version } => return format!("The Hourwood program files of this installation are replaced ({installed} becomes {version}). Your saves, settings, save states, mods and downloads are kept. Hourgate closes during the update and opens again when it is done."),
        ZipSigned { key } => return format!("Signed by the Hourwood publisher (key {key})."),
        ZipUnsigned => "Warning: this package is not signed by the Hourwood publisher. It is accepted only because the developer override is on.",
        ZipLocallyModified { list } => return format!("These package files were changed on this computer and are replaced: {list}"),
        ButtonUpdateNow => "Update",
        UpdateHandingOff => "Updating: Hourgate closes now and opens again when the update is finished.",
        UpdateRolledBack { error } => return format!("The update did not finish, so the previous version was restored. Your saves and settings were kept.\n\n{error}"),
        UpdateRefused { error } => return format!("The update did not start; nothing was changed.\n\n{error}"),
        UpdateRecoveryNeeded { error } => return format!("The interrupted update could not be undone automatically. Choose Repair to try again; Play stays blocked until then.\n\n{error}"),
        UpdateRecovered => "The interrupted update was undone; the previous version is back.",
        UpdateCompleted => "The interrupted update was completed.",
        ShowDetails => "Show details",
        HideDetails => "Hide details",
        Dismiss => "Dismiss",
        HomeHdDownload { megabytes } => return format!("Sharper menus and icons are downloaded too ({megabytes} MB). You can turn this off under Graphics & mods."),
        HomeHdReady => "Sharper menus and icons are included.",
        HomeHdOff => "Sharper menus and icons are off. You can turn them on under Graphics & mods.",
        ButtonPrepare => "Set up",
        ButtonPlay => "Play",
        ButtonCheckGame => "Check the game",
        ReadyTitle => "Ready to play",
        SetupIntro => "You only do this once.",
        SetupStepFile => "1. Choose your game file",
        SetupFileHint => "A .3ds or .cci file made from your own cartridge.",
        SetupStepStart => "3. Press Set up",
        PreparingHint => "This is done only once and can take several minutes. Please leave this window open.",
        BackUpHint => "Puts your saves and settings into one .zip file.",
        RestoreHint => "Puts back a backup you made. You see what changes first.",
        ClearCacheHint => "If the picture flickers or looks wrong.",
        RebuildHint => "If the game does not start. Takes several minutes; saves are kept.",
        RemoveGameHint => "Frees disk space. Your saves are kept.",
        UninstallHint => "Shows what to delete to remove Hourwood.",
        CheckHint => "Looks for missing or damaged game files.",
        ReportSaveHint => "A .zip to send with your question. No saves and no game files inside.",
        ReportCopyHint => "The same details as text, to paste into a message.",
        TechnicalDetails => "Technical details",
        MoreAbout => "Credits and manual download",
        Advanced => "For experts",
        HdSummary => "The hearts, buttons, menus and maps in high resolution.",
        ModSummary => "More detailed models for Link and his items.",
        StatusPressButton { button } => return format!("Press \"{button}\" to go on."),
        ButtonUpdate => "Update",
        ButtonRepair => "Repair",
        ButtonCancel => "Cancel",
        ButtonCheckInstallation => "Check again",
        ButtonChooseRom => "Choose game file...",
        ButtonCopyDiagnostics => "Copy report",
        ButtonViewDiagnostics => "Open Help",
        ButtonSupportedRevisions => "Supported versions",
        ButtonDataPage => "Saves & backups",
        ButtonRetry => "Retry",
        ButtonContinue => "Continue",
        ButtonOk => "OK",
        ButtonYes => "Yes",
        ButtonNo => "No",
        WindowMinimize => "Minimize",
        WindowClose => "Close",
        ButtonOpenFolder => "Open folder",
        StatusSelectRom => "Choose your game file first.",
        StatusChooseLanguage => "Choose the language, then press Set up.",
        StatusReady => "Ready to play.",
        StatusActionNeeded => "Something needs your attention: see Home.",
        StatusCancelled => "Setup cancelled. What was there before still works.",
        StatusPreparingElsewhere => "The game is being set up in another window.",
        LanguageSaved => "Language saved. You will see it the next time you start the game.",
        NoLanguages => "The languages of your game appear here once you have chosen the file.",
        GameLanguage => "Game language",
        Recognizing => "Reading your game file...",
        RomNotRecognized => "This file does not work",
        ChooseLanguage => "2. Choose the game language",
        LanguageForInstall => "You can change it later, here or in the game.",
        LanguageInstalled => "A change shows the next time you start the game.",
        RomRecognized { label } => return format!("Game found: {label}"),
        LanguagesUnreadable { error } => {
            return format!("The game languages are read during the installation. {error}")
        }
        LanguageChosen { label } => return format!("Game language for this installation: {label}."),
        LanguageSettingsUnreadable { error } => return format!("Cannot read game language settings: {error}"),
        Starting => "Starting title preparation...",
        DownloadingHdFirst => "Downloading the HD textures before the title preparation...",
        DownloadingModFirst => "Downloading the enabled mod before the title preparation...",
        DownloadAmount { done, total } => return format!("Downloading the extra pictures: {done} of {total} MB. Their server can be slow."),
        ReadyDialog => return format!("The title is ready. You can launch {} now.", super::title_name()),
        CloseWhileBusy => "The game is still being set up. Close anyway?",
        ConfirmCancel => "Stop the setup? What was there before still works.",
        EnhancementsBody => "Tick what you want, then press Apply changes. The game also works without any of it.",
        HdHeading => "Sharper menus and icons (recommended)",
        HdDescription { title, version, author, credits, license } => {
            return format!(
                "{title} {version} by {author} (credits: {credits}): HD textures for the HUD, the menus and \
                 TopScreen, in the game language you choose here or in game. Licensed {license}: Hourgate does not \
                 distribute it. Hourgate downloads the author's original archive from GameBanana, verifies it and \
                 keeps it in your private data folder. If the download does not work, download the zip from the mod \
                 page and select it here. Thanks to RLG (M-1) for SingleScreen, the mod Hourgate's TopScreen is \
                 based on."
            )
        }
        HdDownload => "Download now",
        SelectZip => "Select .zip...",
        SelectFolder => "Select extracted folder...",
        ModPage => "Mod page",
        License => "License",
        HdAutoDownload => "Use the sharper menus and icons",
        NotAvailable => "Not available for this version of the game.",
        CheckingStored => "Checking the stored files...",
        HdCheckFailed { error } => return format!("Cannot check the HD textures: {error}"),
        HdReady => "Downloaded and ready to use.",
        HdArchive => "Downloaded and ready to use.",
        HdMissingAuto { megabytes } => return format!("Not downloaded yet ({megabytes} MB). It is downloaded when you press Set up or Apply changes."),
        HdMissing => "Off: the game shows its original menus and icons.",
        ModHeading => "Optional mods",
        ModDescription { title, version, author, testing, tools, license } => {
            return format!(
                "{title} {version} by {author}: higher-fidelity models for Link and his items. Testing: {testing}. \
                 Tools: {tools}. Licensed {license}: Hourgate does not distribute it. Hourgate downloads the author's \
                 original archive from GameBanana, verifies it and applies it to your local game data only. If the \
                 download does not work, download the archive from the mod page and select it here."
            )
        }
        ModCheckbox { title } => return format!("Use {title}"),
        ModDownload => "Download now",
        SelectRar => "Select .rar...",
        ModSettingsUnreadable { error } => return format!("Cannot read the mod settings: {error}"),
        ModCheckFailed { error } => return format!("Cannot check the mod files: {error}"),
        ModMissingEnabled => "Not downloaded yet. It is downloaded when you press Set up or Apply changes.",
        ModOff => "Off: the game uses its original models.",
        ModOn => "Downloaded and ready to use.",
        ModOffKept => "Off: the game uses its original models. The download is kept.",
        ApplyModChange => " Press Apply changes to apply it.",
        HdDownloadFailed { error } => return format!("HD texture download failed: {error} The title is prepared with the native textures. Download the zip from the mod page and select it with \"Select .zip...\", then apply changes."),
        ModDownloadFailed { error } => {
            return format!(
                "Mod download failed: {error} The title is prepared with the native models. Download the archive \
                 from the mod page and select it with \"Select .rar...\"."
            )
        }
        ManualHdFailure { error, archive, page } => {
            return format!(
                "{error}\n\nDownload {archive} from the mod page ({page}) and select it with \"Select .zip...\"."
            )
        }
        ManualModFailure { error, archive, page } => {
            return format!(
                "{error}\n\nDownload {archive} from the mod page ({page}) and select it with \"Select .rar...\"."
            )
        }
        VerifyingArchive => "Verifying the selected archive...",
        VerifyingTextures => "Verifying the extracted textures...",
        VerifyingFiles => "Verifying the extracted files...",
        DownloadingHd => "Downloading the HD textures...",
        DownloadingMod { title } => return format!("Downloading {title}..."),
        HdReadyReinstall => "HD textures ready. Press Apply changes to use them.",
        ModReadyReinstall { title } => return format!("{title} is ready. Press Apply changes to use it."),
        HdArchiveApplied => "HD texture archive ready. It is applied by this installation.",
        DownloadsFolderNote => {
            "Hourgate keeps the archives it downloads in this folder, and a checked copy of each archive you select. \
             Without a network, download the archive from the mod page on any device and select it with the \
             buttons above."
        }
        ModSettingSaveFailed { error } => return format!("Cannot save the mod setting: {error}"),
        RevisionsUnreadable { error } => return format!("Cannot read the supported game revisions: {error}"),
        PickRomTitle => "Choose your game file (.3ds or .cci)",
        FilterRom => "Nintendo 3DS ROM",
        Filter3ds => "3DS image",
        FilterCci => "CCI image",
        PickExtractedTitle => "Select extracted title data",
        PickArchive { name } => return format!("Select {name}"),
        PickArchiveFallbackHd => "Select the texture pack zip",
        PickArchiveFallbackMod => "Select the archive",
        FilterTexturePack => "Texture pack archive",
        PickFolder { title } => return format!("Select the extracted {title} folder"),
        FilterModArchive => "Mod archive",
        DataBody => "Keep your saves safe, or put them back.",
        DataFolder => "Data folder",
        ForgeLog => "Hourgate log",
        DataYourFiles => "Where your files are",
        DataEntryLabel { name } => {
            return match name {
                "save_data" => "Saves",
                "save_states" => "Save states",
                "save_states_default" => "Save states left in the earlier folder",
                "config" => "Settings",
                "runtime_config" => "Game settings file",
                "topscreen_config" => "HUD layout",
                "controls_config" => "Controls",
                "game_language" => "Game language",
                "romfs_mods" => "Mod choices",
                "savestates_index" => "Save-state list",
                "environments" => "Environments",
                "imgui_layout" => "F1 window layout",
                "imgui_layout_legacy" => "F1 window layout of an older version",
                "android_host_config" => "Android display settings",
                "touch_preferences" => "Touch controls",
                "texture_load" => "Your texture pack",
                "texture_dump" => "Dumped textures",
                "mods" => "Mods",
                "downloads" => "Downloads",
                "sources" => "Copy of your game file",
                "titles" => "The game",
                "cache" => "Loading cache",
                "shader_seeds" => "Graphics cache of the setup",
                "interior_sun" => "Interior lighting data",
                "renderer_cache" => "Renderer cache",
                "translator_cache" => "Translator cache",
                "game_logs" => "Game logs",
                "forge_logs" => "Hourgate logs",
                "crash_dumps" => "Crash reports",
                "android_diagnostics" => "Startup reports",
                "texture_load_legacy" => "Texture pack in Azahar's folder",
                "save_states_legacy" => "Save states in the earlier folder",
                "game_logs_legacy" => "Game logs in the earlier folder",
                "crash_dumps_legacy" => "Crash reports in the earlier folder",
                "active_title" => "Installed game record",
                other => other,
            }
            .to_string()
        }
        DataCategoryHelp { category } => {
            return match category {
                "saves" => "The game's own save files, as on the cartridge. Always in your backups.",
                "save_states" => {
                    "Save states (F5/F8 and the save-state menu) with their pictures. Always in your backups."
                }
                "settings" => {
                    "Your settings: graphics, HUD layout, controls, game language and environments, and the layout of \
                     the F1 window. Always in your backups."
                }
                "textures" => {
                    "A texture pack you added yourself, and textures dumped from the game. Your pack can be added to \
                     a backup; dumps are never backed up."
                }
                "enhancements" => {
                    "Mods and downloaded archives. They can be downloaded again, so a backup includes them only if \
                     you choose it."
                }
                "generated" => {
                    "Made by Hourgate from your ROM. Never backed up: Hourgate makes it again from your ROM, and it must \
                     not be shared."
                }
                "logs" => "Logs and crash reports for troubleshooting. Never backed up; Diagnostics uses them.",
                _ => "Files Hourgate uses.",
            }
            .to_string()
        }
        DataNotCreated => "not created yet",
        DataOriginDefault => "Default location",
        DataOriginExplicit => "Set by you",
        DataOriginLegacy => "Older version",
        DataBackupInclude => "In every backup",
        DataBackupOptional => "In a backup if you choose it",
        DataBackupExclude => "Not backed up",
        ButtonWhatIsThis => "What is this?",
        ButtonHideHelp => "Hide help",
        DataActionsHeading => "If something goes wrong",
        ButtonBackUp => "Back up...",
        ButtonRestore => "Restore...",
        ButtonClearCache => "Clear graphics cache",
        ButtonRebuild => "Rebuild the game",
        ButtonRemoveGame => "Remove the game...",
        ButtonUninstallHelp => "How to uninstall",
        ButtonChooseBackupFile => "Choose where to save...",
        ButtonConfirmRestore => "Restore these files",
        ButtonConfirmClear => "Clear the cache",
        ButtonConfirmRebuild => "Rebuild now",
        ButtonConfirmRemove => "Remove the game",
        ButtonRecover => "Finish the recovery",
        BackupPanelBody { files, size } => {
            return format!(
                "A backup holds your saves, save states and settings: {files} files, {size}. It is one .zip file you \
                 can keep anywhere."
            )
        }
        BackupOptionalHeading => "Also include (not selected by default):",
        BackupExcludedNote => "Not included: the game itself, caches and logs. Hourgate makes them again when needed.",
        BackupDone { path, size } => return format!("Backup saved ({size}): {path}"),
        FilterBackup => "Hourgate backup",
        SaveBackupTitle => "Save the backup",
        OpenBackupTitle => "Choose a backup to restore",
        RestoreHeading { created, platform } => return format!("Backup of {created}, made on {platform}"),
        RestoreOtherPlatform { platform } => {
            return format!(
                "This backup was made on {platform}. Saves, save states, the HUD layout, the game language and \
                 environments are restored; display, controls and window settings stay as they are here."
            )
        }
        RestoreDifferentRevision => {
            "This backup was made with another revision of the game than the one installed here."
        }
        RestoreUnavailable { path } => {
            return format!(
                "A setting in this backup names a folder that does not exist here; it stays as it is: {path}"
            )
        }
        RestoreKeptExisting { path } => {
            return format!("A file of this backup is not restored, the one here stays: {path}")
        }
        RestoreGroupLine { label, replaced, added, removed } => {
            return format!("{label}: {replaced} replaced, {added} added, {removed} removed")
        }
        RestoreKeptSettings { files } => return format!("These settings stay as they are here: {files}"),
        RestoreSkipped { labels } => return format!("Not restored here: {labels}"),
        RestoreSnapshotNote { path } => {
            return format!(
                "Before anything changes, Hourgate copies every file it replaces or removes into a restore folder in \
                 {path}. If the restore is interrupted, Hourgate puts your previous files back before you can play."
            )
        }
        RestoreDone { path } => return format!("Restored. The files it replaced are kept in {path}"),
        ClearCacheBody { size } => return format!("This deletes the graphics cache ({size}). The game makes it again, so the next start can take longer."),
        ClearCacheEmpty => "There is no graphics cache to clear.",
        ClearCacheDone => "The graphics cache was cleared.",
        RemoveGameBody { size } => return format!("This deletes the game from this computer ({size}). Your saves and settings stay. To play again you need your game file."),
        RemoveGameKeep => "Your mods and downloads stay too, so you do not have to download them again.",
        RemoveGameDone => "The game was removed. Choose your game file on Home to set it up again.",
        RebuildBody { size } => return format!("This sets the game up again from the files already on this computer ({size}). Your saves and settings stay. It can take several minutes."),
        RebuildNoSource => "The files needed for this are missing. Choose your game file on Home to set the game up again.",
        RebuildDone => "The game was rebuilt.",
        UninstallWindows { path } => {
            return format!(
                "Back up your files first, then delete this folder: {path}. Nothing else was installed on this \
                 computer."
            )
        }
        UninstallPortable { path } => return format!("Back up your files first, then delete this folder: {path}"),
        UninstallAppImage { appimage, path } => {
            return format!(
                "Back up your files first. Then delete the AppImage ({appimage}) and, if you do not want your saves \
                 any more, this folder: {path}"
            )
        }
        UninstallFlatpak { id, path } => {
            return format!(
                "Back up your files first. Then run: flatpak uninstall {id}. Your files stay in {path}; delete that \
                 folder yourself if you want."
            )
        }
        UninstallMacApp { path } => {
            return format!(
                "Back up your files first. Then move Hourgate.app to the Bin and, if you do not want your saves any \n                 more, delete this folder: {path}"
            )
        }
        UninstallAndroid { path } => {
            return format!(
                "Export your files first. Uninstalling the app removes its app-specific storage, including {path}."
            )
        }
        UninstallExternal => "These folders are yours, outside the installation; Hourgate never deletes them:",
        UninstallKeep => {
            "If you may install again, keep your mods and downloads: Hourgate then does not download them again."
        }
        PlatformName { code } => {
            return match code {
                "windows_portable" => "Windows",
                "linux_portable" => "Linux",
                "appimage" => "Linux (AppImage)",
                "flatpak" => "Linux (Flatpak)",
                "android" => "Android",
                other => other,
            }
            .to_string()
        }
        DataGameRunning => "Hourwood is running. Close the game to back up, restore or clean up.",
        DataForgeRunning => "Another window is working on the game. Wait until it is done.",
        DataRecoveryPending => {
            "A restore was interrupted. Finish the recovery to put your previous files back; Play stays blocked \
             until then."
        }
        RecoveryDone => "The interrupted restore was undone; your previous files are back.",
        DataLoading => "Reading where your files are...",
        DataBackingUp => "Backing up your files...",
        DataCheckingBackup => "Checking the backup...",
        DataRestoring => "Restoring your files...",
        DataClearingCache => "Clearing the graphics cache...",
        DataRemovingGame => "Removing the game...",
        DataRebuilding => "Rebuilding the game...",
        DataRecovering => "Undoing the interrupted restore...",
        DiagnosticsBody => "Something not working? Try these in order.",
        StateLabel { state } => return format!("The game now: {state}"),
        Copied => "Copied to the clipboard.",
        LastGameRun { started, seconds, meaning } => {
            return format!("Last game run: started {started}, ran for {seconds} s, {meaning}.")
        }
        GameRunning => "The game is running.",
        NoGameRun => "The game has not been started from here yet.",
        CollectingDiagnostics => "Preparing the report...",
        DiagnosticsFailed { error } => return format!("The diagnostics could not be collected: {error}"),
        GameLogFolder => "Game log",
        BundleContents => {
            "Save support bundle writes a zip with these files, with user names and installation folders removed. \
             It never contains saves, save states, game data or crash dump files."
        }
        BundleOmitted { name, reason } => return format!("Left out: {name} ({reason})"),
        ButtonSaveBundle => "Save a report...",
        SaveBundleTitle => "Save the support bundle",
        FilterZip => "Zip archive",
        BundleSaved { path } => return format!("Support bundle saved: {path}"),
        BundleFailed { error } => return format!("The support bundle could not be saved: {error}"),
        SteamDeckHeading => "Steam Deck and controllers",
        SteamDeckBody => {
            "Hourgate works without a mouse: Tab and Shift+Tab move between controls, Enter activates the highlighted \
             one and Esc closes a dialog. On Steam Deck, prepare the game in Desktop Mode, then add the AppImage to \
             Steam as a non-Steam game (without Proton). In its controller settings choose the Steam Input template \
             \"Gamepad with Mouse Trackpad\": the sticks and buttons stay a gamepad for the game, and the right \
             trackpad moves the pointer and clicks, so Hourgate can also be used in Gaming Mode."
        }
        Version { version } => return format!("Version {version}"),
        AboutBody => return format!("{} runs your own copy of the game on your computer. It is free software (GNU General Public License, version 3 or later) and contains no game files.", super::title_name()),
        AboutCredits => "Hourwood is a modified version of TriAevum by coccofresco and its contributors; most of what makes the game run is their work. The interface, the camera, the controls, this launcher and many fixes are Hourwood's own. Thanks to RLG (M-1), whose SingleScreen showed the way to one screen, to chubbycubby for the HD interface pictures and to Henriko Magnifico for the 4K texture packs you can add.",
        SupportedRevisions => "Games that work",
        NoSupportedRevisions => "This package lists no supported game revisions.",
        ProjectPage => "Project page",
        UserGuide => "User guide",
        ForgeLanguage => "Language of this launcher",
        ForgeLanguageNote => "The language of the game itself is on Home.",
        SelfUpdateHeading { version } => return format!("Hourgate {version} is here"),
        SelfUpdateBody { megabytes } => return format!("One press updates Hourgate and both games ({megabytes} MB to download). Your saves and settings stay."),
        SelfUpdateByHand => "Download it from its page and install it over this one. Your saves and settings stay.",
        ButtonSelfUpdate => "Update Hourgate",
        ButtonSelfUpdatePage => "Open the download page",
        SelfUpdateNews => "What is new",
        SelfUpdateRunning => "Updating Hourgate",
        SelfUpdateDownload { done, total } => return format!("Downloading: {done} of {total} MB"),
        SelfUpdateInstalling => "Installing. Hourgate closes and opens again by itself.",
        SelfUpdateDone { version } => return format!("Hourgate is now version {version}. Your saves and settings were kept."),
        SelfUpdateFailed { error } => return format!("Hourgate could not be updated. Your saves are safe, and you can try again.\n\n{error}"),
        SelfUpdateNoRoom { gigabytes } => return format!("The update needs {gigabytes} GB of free space on the disk where Hourgate is. Make some room, then try again."),
        SelfUpdateStop => "Stop the update? The next one downloads everything again.",
        SelfUpdateStopped => "Update stopped. Nothing was changed.",
        SelfUpdateCheckbox => "Look for a new version when Hourgate opens",
        SelfUpdateCheckboxNote => "It only asks GitHub for the newest version. Nothing is downloaded until you say so.",
        StateOn => "Your choice: on",
        StateOff => "Your choice: off",
        StateApplied => "In use in your game.",
        StateNotApplied => "Not used in your game.",
        StateApplyPending => "Your game does not have this change yet: press Apply changes.",
        StateAppliedLater => "Used as soon as the game is set up.",
        HdPreferenceNotSaved { error } => return format!("The HD interface choice could not be saved: {error}"),
        TexturesHeading => "Your texture pack",
        TexturesDescription => "Your own Azahar or Citra texture pack, as a folder or a .zip. It is copied, so your original stays as it is.",
        HenrikoHeading => "4K textures by Henriko Magnifico",
        TexturesHenriko { game } => return format!("Download the pack for {game} from Henriko's page, then import the .zip here as it is. The 1080p version is smaller and fits a 1080p screen."),
        ButtonHenriko => "Get Henriko's 4K pack",
        TexturesImported { files } => return format!("Imported: {files} files"),
        TexturesNone => "Imported: no texture pack yet",
        TexturesLoadCheckbox => "Use my texture pack",
        TexturesApplied => "Applied: the game loads it when it starts",
        TexturesShadowedSettings => "Not loaded: F1 > Materials > Texture packs names another folder (below).",
        TexturesShadowedEnvironment => "Not loaded: the OOT3D_AZAHAR_LOAD_DIRECTORY environment variable names another folder (below).",
        TexturesShadowedAzahar => "Not loaded: the game still loads the pack in Azahar's folder (below). Import it to use your installation's folder.",
        TexturesOlderProfile => "Not loaded yet: press Apply changes so the game uses this folder.",
        TexturesLegacy => "A texture pack is in Azahar's own folder. Import it to keep it with this installation; the original stays where it is.",
        ButtonUseThisFolder => "Use the installation's folder",
        ButtonImportTextureFolder => "Import folder...",
        ButtonImportTextureZip => "Import .zip...",
        ButtonImportLegacy => "Import it",
        TexturesImporting => "Checking and copying your texture pack...",
        TexturesChoosing => "Choose your texture pack in the dialog...",
        TexturesImportDone { textures, files } => return format!("Texture pack imported: {textures} textures in {files} files. Load custom textures is on."),
        TexturesImportOtherTitle { title } => return format!("It was made for {title}; textures are matched by their content, so it works here too."),
        TexturesOtherGame { made_for, game } => return format!("This pack is for {made_for}, so it does nothing in {game}. Nothing was changed. Choose {made_for} on Home, then import it there."),
        TexturesImportFailed { error } => return format!("The texture pack was not imported: {error}. Your previous pack is unchanged."),
        TexturesSettingsFailed { error } => return format!("The texture setting could not be changed: {error}"),
        TexturesFlatQuestion => "This pack has no folder named after a game. Place it under the installed game anyway?",
        ButtonPlaceIt => "Place it",
        PickTexturesFolder => "Select your texture pack folder",
        PickTexturesZip => "Select your texture pack (.zip)",
        CustomRomfsHeading => "Replace game files (experts)",
        CustomRomfsWarning => "Unsupported: may break the game; not covered by support.",
        CustomRomfsDescription => "For your own experiments: files in this folder replace the game's files with the same RomFS path, for example actor/zelda_link_boy_new.zar. Only files the game has are replaced; at most 4096 files of up to 64 MB each, 1 GB in total. An optional triaevum-custom-romfs.json can name the set. Hourwood never packages or shares these files.",
        CustomRomfsFiles { files } => return format!("In the folder: {files} files"),
        CustomRomfsNamed { name, files } => return format!("In the folder: {name}, {files} files"),
        CustomRomfsEmpty => "In the folder: nothing yet",
        CustomRomfsRejected { reason } => return format!("Not usable: {reason}"),
        CustomRomfsFlagged { reason } => return format!("Note: {reason}"),
        CustomRomfsCheckbox => "Use the custom RomFS folder",
        CustomRomfsConfirm => "Turn on the custom RomFS folder? Unsupported: may break the game; not covered by support. You can turn it off and apply changes again at any time.",
        ButtonTurnOn => "Turn it on",
        CustomRomfsApplied { files } => return format!("Applied: {files} files replace the game's"),
        ApplyHeading => "Apply changes",
        ApplyPending => "You changed something. Press Apply changes to use it in the game.",
        ApplyCurrent => "Your game already uses these choices.",
        ApplyNotInstalled => "Set up the game on Home first. Your choices are used then.",
        ButtonApplyChanges => "Apply changes",
        HudLayoutPolicyAsk => "You moved things on the game screen. You will be asked before that changes.",
        ApplyingEnhancements => "Applying your enhancement choices...",
        ApplyChanged { list } => return format!("Apply changed: {list}"),
        EnhancementsLoading => "Reading the enhancement states...",
        EnhancementsGameRunning => "The game is running: close it to apply changes or change the texture setting.",
        EnhancementsStatusFailed { error } => return format!("Cannot read the enhancement states: {error}"),
        SettingNotSaved { error } => return format!("The setting could not be saved: {error}"),
        SavingSetting => "Saving the setting...",
        DataInactive => "Not in use",
        DataOldProfileNote => "Some files are still in the folders of an older version. Press Update or Repair on Home, or Apply changes under Graphics & mods, to use the new folders.",
        EnhancementsApplied { kept } => {
            let kept = if kept { "Your saves and settings were kept." } else { "Your saves were kept." };
            return format!("Enhancements applied. {kept}");
        }
        ForgeLanguageNotSaved { error } => return format!("The Hourgate language could not be saved: {error}"),
        Size { value, power } => {
            let unit = match power {
                0 => "B",
                1 => "KB",
                2 => "MB",
                3 => "GB",
                _ => "TB",
            };
            return format!("{value} {unit}");
        }
        GuiFailed { error } => {
            return format!(
                "Hourgate GUI failed: {error}\n\nThe command line tool triaevum-forge can still prepare titles."
            )
        }
    };
    fixed.to_string()
}
