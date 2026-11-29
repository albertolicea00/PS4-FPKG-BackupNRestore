#pragma once

enum class Language {
    English,
    Spanish,
    Portuguese,
    French,
    German,
    Italian,
    Count
};

enum class TextId {
    HeaderSubtitle, ControllerReady, ConnectController, Offline,
    OfflineByDesign, NoAccounts, Select, Back, Toggle, Info, Sections,
    HomeYourPackages, HomeUnderControl, HomeLine1, HomeLine2,
    InterfacePreview, ServicesPending,
    BackupLabel, RestoreLabel, InstallerLabel, SettingsLabel,
    BackupDesc, RestoreDesc, InstallerDesc, SettingsDesc,
    MainMenu, Preferences, ProjectStatus, On, Off, PressXOpen, SelectOpen, OpenSection, BackupVsDump, DumpNote,
    PageHome, PageHomeTitle, PageBackupTitle, PageRestoreTitle, PageInstallerTitle, PageSettingsTitle,
    AdapterPending, BackupPending,
    BackupNoTitles, BackupInstalledTitles, CatalogScanComplete, CatalogAccessFail,
    CatalogPs4Only, BackupSelectNote, VersionUnavailable, TypeUnknown, FpkgType,
    RetailPkg, Patch, SelectedWord, UsbStatusUnavailable, TotalSizeUnavailable, OriginalUntouched,
    RestoreLine1, RestoreLine2, RestoreLine3,
    InstallerLine1, InstallerLine2, InstallerLine3,
    CurrentState, IdleNoOperation,
    SettingsDescription, SettingSafeArea, SettingHints, SettingConfirm, SettingLanguage,
    OfflineNotice,
    HelpTitle, HelpMove, HelpConfirm, HelpBack, HelpToggle, HelpInfo, HelpSections,
    Count
};

const char* tr(Language language, TextId id);
const char* languageName(Language language);
