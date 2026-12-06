#pragma once

#include <initializer_list>
#include <string>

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
    // Shell
    ControllerReady, ConnectController, Offline, OfflineByDesign,
    Select, Back, Toggle, Options, CopyToUsb, RestoreAction, InstallAction, OpenAction,
    BackupLabel, RestoreLabel, InstallerLabel, SettingsLabel,
    BackupDesc, RestoreDesc, InstallerDesc, SettingsDesc,
    OpenSection, Info, PageHomeTitle,
    PageBackupTitle, PageRestoreTitle, PageInstallerTitle, PageSettingsTitle,
    UsbFreeHeader, NoUsbHeader,
    // Backup page
    BackupNoTitles, ScanningGames, BackupInstalledTitles, CatalogScanComplete, CatalogAccessFail, JailbreakFailed,
    VersionUnavailable, TypeUnknown, FpkgType, RetailPkg, Patch, DlcCount, SelectedWord,
    TotalSizeFmt, NothingSelected, DestinationFmt, NoDestination, OriginalUntouched,
    BackupVsDump, DumpNote,
    // Restore page
    RestoreNoBackups, RestoreFoundFmt, RestorePlanTitle, RestoreNoBase, NoteOlderPatch, NoteNotPartOfGame,
    NoteUnreadable, NoteDuplicateBase, RestoreConnectUsb,
    // Installer page
    InstallerDevices, InstallerNoUsb, InstallerEmpty, ParentFolder, MetaTitle, MetaTitleId, MetaType,
    MetaVersion, MetaSize, MetaContentId, MetaPackage, MetaUnreadable, SelectedPkgFmt,
    // Menus
    MenuTitle, MenuBackupSelected, MenuBackupFocused, MenuDump, MenuSelectAll, MenuClearSelection,
    MenuRescan, MenuHelp, MenuExit, MenuCancel, MenuInstallSelected, MenuInstallFocused, MenuRestoreGame,
    DumpAll, DumpBase, DumpPatch, DumpAddOns, DumpRemaster,
    // Dialogs
    DlgContinue, DlgCancel, DlgOk, DlgBackupTitle, DlgBackupBody, DlgNoSpace, DlgDumpTitle, DlgDumpBody,
    DlgLaunchTitle, DlgLaunchBody, DlgLaunchFailed, DlgInstallTitle, DlgInstallBody, DlgRestoreTitle,
    DlgRestoreBody, DlgCancelTitle, DlgCancelCopy, DlgCancelInstall, DlgBusy, DlgNoDestination,
    DlgNothingSelected, DlgDumpExists, DlgPs4Only,
    // Operations
    OpBackup, OpDump, OpInstall, OpRestore, StQueued, StRunning, StDone, StSkipped, StFailed,
    OpGame, OpPackage, OpTransferred, OpSpeed, OpTimeLeft, OpItemOf, OpFinished, OpFinishedErrors,
    OpCancelled, OpSummary, PressToClose, CancelPending,
    MsgPreparing, MsgCopying, MsgCopied, MsgExists, MsgSourceMissing, MsgReadFailed, MsgWriteFailed,
    MsgUsbRemoved, MsgDiskFull, MsgFileTooLarge, MsgIncomplete, MsgFinalizeFailed, MsgAddOnsFailed,
    MsgRegistering, MsgInstalling, MsgInstalled, MsgAlreadyInstalled, MsgBaseMissing, MsgInstallBusy,
    MsgInstallError, MsgInstallerUnavailable, MsgInstallStalled, MsgBadPkg, MsgDumpRunning, MsgDumpDone,
    MsgDumpFailed, MsgDumpExists, MsgGameNotRunning, MsgPs4Only, MsgCancelled, MsgNotStarted,
    // Settings
    SettingsDescription, SettingSafeArea, SettingHints, SettingConfirm, SettingLanguage, SettingDestination,
    ConfirmSystem, ConfirmCross, ConfirmCircle, DestinationAuto, DestinationUsbFmt, On, Off,
    StorageTitle, StorageDeviceFmt, StorageReadOnly, OfflineNotice,
    // Help
    HelpTitle, HelpMove, HelpConfirm, HelpBack, HelpToggle, HelpInfo, HelpSections,
    Count
};

const char* tr(Language language, TextId id);
const char* languageName(Language language);
// Replaces {0}, {1}, ... in pattern with the given values.
std::string format(const char* pattern, std::initializer_list<std::string> values);
