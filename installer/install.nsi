; -*- coding: utf-8 -*-
; FileSpacer, Windows 10+ x64. Compile from the project root through NMAKE.
Unicode True
Name "FileSpacer"
OutFile "..\build\FileSpacer-install.exe"
SetCompressor /SOLID lzma
ManifestDPIAware True
ManifestSupportedOS Win10
ShowInstDetails show
ShowUninstDetails show

RequestExecutionLevel user
InstallDir ""
!include MUI2.nsh
!include LogicLib.nsh
!include WinVer.nsh
!include FileFunc.nsh
!include x64.nsh
!include Sections.nsh
!ifndef EM_SETZOOM
!define /math EM_SETZOOM ${WM_USER} + 225
!endif
!define FILESPACER_DOCS "..\build\offline-docs"
; SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
!macro CleanInstalledDocumentation Mode FailureLabel
    IfErrors documentation_failed_${Mode}
    !insertmacro WORKER_LOG "Documentation ${Mode}: help=$INSTDIR\help; script=$PLUGINSDIR\FileSpacer-doc-cleanup.ps1"
    InitPluginsDir
    IfErrors documentation_failed_${Mode}
    !insertmacro WORKER_LOG "Extract cleanup script: $PLUGINSDIR\FileSpacer-doc-cleanup.ps1"
    File /oname=$PLUGINSDIR\FileSpacer-doc-cleanup.ps1 "RemoveDocumentation.ps1"
    IfErrors documentation_failed_${Mode}
!if "${Mode}" == "Upgrade"
    !insertmacro WORKER_LOG "Extract replacement documentation inventory: $PLUGINSDIR\FileSpacer-doc-current.json"
    File /oname=$PLUGINSDIR\FileSpacer-doc-current.json "${FILESPACER_DOCS}\build-info.json"
    IfErrors documentation_failed_${Mode}
    !insertmacro WORKER_LOG "Run documentation ${Mode}: $SYSDIR\WindowsPowerShell\v1.0\powershell.exe; replacement inventory=$PLUGINSDIR\FileSpacer-doc-current.json"
    nsExec::ExecToStack '"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$PLUGINSDIR\FileSpacer-doc-cleanup.ps1" -HelpRoot "$INSTDIR\help" -DiagnosticLog "$logPath" -CurrentInventory "$PLUGINSDIR\FileSpacer-doc-current.json"'
!else
    IfErrors documentation_failed_${Mode}
    !insertmacro WORKER_LOG "Run documentation ${Mode}: $SYSDIR\WindowsPowerShell\v1.0\powershell.exe"
    nsExec::ExecToStack '"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$PLUGINSDIR\FileSpacer-doc-cleanup.ps1" -HelpRoot "$INSTDIR\help" -DiagnosticLog "$logPath"'
!endif
    Pop $0
    Pop $1
    !insertmacro WORKER_LOG "Documentation ${Mode}: exit=$0; captured output (up to 1024 characters): $1"
    ${If} $0 != 0
        DetailPrint "Documentation cleanup failed: $0"
        Goto documentation_failed_${Mode}
    ${EndIf}
    ClearErrors
    Goto documentation_done_${Mode}
documentation_failed_${Mode}:
    !insertmacro WORKER_LOG "ERROR: documentation ${Mode} failed (script extraction, inventory extraction or command execution)."
!if "${Mode}" == "Upgrade"
    Goto ${FailureLabel}
!else
    DetailPrint "Documentation cleanup failed; preserving the remaining help files and inventory."
    StrCpy $documentationCleanupFailed 1
    ClearErrors
!endif
documentation_done_${Mode}:
!macroend
!include "..\build\offline-docs.nsh"
!include EnumUsersReg.nsh
!addplugindir /x86-unicode "plugins"

!define APP_ID "FileSpacer.FileSpacer"
!define EXECUTE_GUID "{c79db990-30a8-47e7-9f84-9db1316ae89b}"
!define REG_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\FileSpacer"
!define REG_APPPATH_KEY "Software\Microsoft\Windows\CurrentVersion\App Paths\FileSpacer.exe"
; Exit codes of the elevated worker (/MachineWorker), explained by the parent.
; 1 stays the cancellation code and 2 the generic failure of either process.
!define EXIT_CLOSED 3
!define EXIT_SCOPE 4
!define EXIT_FILES 5
!define EXIT_REGISTRY 6
!define EXIT_SHORTCUT 7
!define EXIT_CONTEXT 8
!define EXIT_OPTIONS 9
!macro WORKER_EXIT CODE
    ${If} $machineWorker == 1
        SetErrorLevel ${CODE}
    ${Else}
        SetErrorLevel 2
    ${EndIf}
!macroend
!getdllversion /productversion "..\build\release\FileSpacer.exe" PRODUCT_VERSION_
!define PRODUCT_VERSION "${PRODUCT_VERSION_1}.${PRODUCT_VERSION_2}.${PRODUCT_VERSION_3}"
VIProductVersion "${PRODUCT_VERSION}.${PRODUCT_VERSION_4}"
VIAddVersionKey /LANG=1033 "ProductName" "FileSpacer"
VIAddVersionKey /LANG=1033 "FileDescription" "FileSpacer installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${PRODUCT_VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Copyright (c) 2026 Benco; original ChromaFiler (c) 2023 J. van't Hoog"
BrandingText "FileSpacer ${PRODUCT_VERSION} (x64)"

!define MUI_ICON "..\build\installer-assets\FileSpacer-install.ico"
!define MUI_UNICON "..\src\res\FileSpacer.ico"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_SMALLDESC
!define MUI_TEXTCOLOR "20252E"
!define MUI_BGCOLOR "FFFFFF"
!define MUI_CUSTOMFUNCTION_GUIINIT SetWizardArtwork
!define MUI_CUSTOMFUNCTION_UNGUIINIT un.SetWizardArtwork
Page Custom ScopePageShow ScopePageLeave
!define MUI_PAGE_CUSTOMFUNCTION_SHOW SetPagePalette
!define MUI_LICENSEPAGE_BGCOLOR "FFFFFF"
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW SetPagePalette
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_SHOW SetPagePalette
!insertmacro MUI_PAGE_DIRECTORY
Page Custom LockedListShow LockedListLeave
!define MUI_PAGE_CUSTOMFUNCTION_SHOW SetPagePalette
!insertmacro MUI_PAGE_INSTFILES
Page Custom FinishPageShow
!define MUI_PAGE_CUSTOMFUNCTION_SHOW un.SetPagePalette
!insertmacro MUI_UNPAGE_CONFIRM
UninstPage Custom un.LockedListShow un.LockedListLeave
!define MUI_PAGE_CUSTOMFUNCTION_SHOW un.SetPagePalette
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Portuguese"
!insertmacro MUI_LANGUAGE "Greek"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "Ukrainian"
ChangeUI IDD_INST "..\build\installer-assets\wizard-ui.dll"
!include "language.de.nsh"
!include "language.it.nsh"
!include "language.es.nsh"
!include "language.pt.nsh"
!include "language.el.nsh"
!include "language.pl.nsh"
!include "language.nl.nsh"
!include "language.uk.nsh"

LangString SCOPE_TITLE ${LANG_ENGLISH} "Install FileSpacer ${PRODUCT_VERSION}"
LangString SCOPE_TITLE ${LANG_FRENCH} "Installer FileSpacer ${PRODUCT_VERSION}"
LangString BRANDING_SUBTITLE ${LANG_ENGLISH} "Spatial file manager"
LangString BRANDING_SUBTITLE ${LANG_FRENCH} "Gestionnaire de fichiers$\r$\nspatial"
LangString SCOPE_SUBTITLE ${LANG_ENGLISH} "Choose who can use FileSpacer."
LangString SCOPE_SUBTITLE ${LANG_FRENCH} "Choisissez qui pourra utiliser FileSpacer."
LangString SCOPE_CURRENT ${LANG_ENGLISH} "Only for me"
LangString SCOPE_CURRENT ${LANG_FRENCH} "Pour moi uniquement"
LangString SCOPE_ALL ${LANG_ENGLISH} "All users (Windows will ask you to confirm)"
LangString SCOPE_ALL ${LANG_FRENCH} "Tous les utilisateurs (Windows demandera votre confirmation)"
LangString NOTES_TITLE ${LANG_ENGLISH} "What's new"
LangString NOTES_TITLE ${LANG_FRENCH} "Nouveautés"
LangString FINISH_TITLE ${LANG_ENGLISH} "FileSpacer is installed"
LangString FINISH_TITLE ${LANG_FRENCH} "FileSpacer est installé"
LangString FINISH_TEXT ${LANG_ENGLISH} "Installation is complete.$\r$\n$\r$\nClick Finish to close this wizard."
LangString FINISH_TEXT ${LANG_FRENCH} "L'installation est terminée.$\r$\n$\r$\nCliquez sur Terminer pour fermer l'assistant."
LangString FINISH_BUTTON ${LANG_ENGLISH} "Finish"
LangString FINISH_BUTTON ${LANG_FRENCH} "Terminer"
LangString ERROR_MACHINE ${LANG_ENGLISH} "Installation for all users could not be completed."
LangString ERROR_MACHINE ${LANG_FRENCH} "L'installation pour tous les utilisateurs n'a pas pu être terminée."
LangString SEC_START ${LANG_ENGLISH} "Start Menu shortcut"
LangString SEC_START ${LANG_FRENCH} "Raccourci dans le menu Démarrer"
LangString SEC_CONTEXT ${LANG_ENGLISH} "Folder context menu"
LangString SEC_CONTEXT ${LANG_FRENCH} "Menu contextuel des dossiers"
LangString SEC_DEFAULT ${LANG_ENGLISH} "Make FileSpacer the default file manager"
LangString SEC_DEFAULT ${LANG_FRENCH} "Définir FileSpacer comme gestionnaire de fichiers par défaut"
LangString DESC_BASE ${LANG_ENGLISH} "FileSpacer and its licenses."
LangString DESC_BASE ${LANG_FRENCH} "FileSpacer et ses licences."
LangString DESC_START ${LANG_ENGLISH} "Add FileSpacer to the Start Menu."
LangString DESC_START ${LANG_FRENCH} "Ajouter FileSpacer au menu Démarrer."
LangString DESC_CONTEXT ${LANG_ENGLISH} "Add a folder and drive menu command for the other file manager: FileSpacer or Windows File Explorer. Required for the default file manager option; does not enable it."
LangString DESC_CONTEXT ${LANG_FRENCH} "Ajouter aux dossiers et lecteurs une commande vers l'autre gestionnaire : FileSpacer ou l'explorateur Windows. Nécessaire pour l'option de gestionnaire par défaut, sans l'activer."
LangString DESC_DEFAULT ${LANG_ENGLISH} "Open folders and drives with FileSpacer instead of Windows File Explorer. You can also enable this option later or restore File Explorer at any time in FileSpacer's settings, under Integration."
LangString DESC_DEFAULT ${LANG_FRENCH} "Ouvrir les dossiers et les lecteurs avec FileSpacer à la place de l'Explorateur de fichiers Windows. Vous pouvez aussi activer cette option plus tard ou rétablir l'Explorateur à tout moment dans les paramètres de FileSpacer, onglet Intégration."
LangString CONTEXT_TEXT ${LANG_ENGLISH} "Open in FileSpacer"
LangString CONTEXT_TEXT ${LANG_FRENCH} "Ouvrir dans FileSpacer"
LangString CLOSE_TITLE ${LANG_ENGLISH} "Close FileSpacer"
LangString CLOSE_TITLE ${LANG_FRENCH} "Fermer FileSpacer"
LangString CLOSE_TEXT ${LANG_ENGLISH} "Close all FileSpacer windows before continuing."
LangString CLOSE_TEXT ${LANG_FRENCH} "Fermez toutes les fenêtres FileSpacer avant de continuer."
LangString ERROR_OS ${LANG_ENGLISH} "FileSpacer requires Windows 10 or later, 64-bit."
LangString ERROR_OS ${LANG_FRENCH} "FileSpacer nécessite Windows 10 ou ultérieur, 64 bits."
LangString ERROR_INSTALL ${LANG_ENGLISH} "Installation failed. Close FileSpacer and check access to the installation folder."
LangString ERROR_INSTALL ${LANG_FRENCH} "L'installation a échoué. Fermez FileSpacer et vérifiez l'accès au dossier d'installation."
LangString ERROR_DEFAULT ${LANG_ENGLISH} "Unable to make FileSpacer the default file manager. You can try again in FileSpacer's settings, under Integration."
LangString ERROR_DEFAULT ${LANG_FRENCH} "Impossible de définir FileSpacer comme gestionnaire de fichiers par défaut. Vous pouvez réessayer dans les paramètres de FileSpacer, onglet Intégration."
LangString ERROR_UNINSTALL ${LANG_ENGLISH} "Uninstallation failed. Close FileSpacer and try again."
LangString ERROR_UNINSTALL ${LANG_FRENCH} "La désinstallation a échoué. Fermez FileSpacer puis réessayez."
LangString WARNING_UNINSTALL_DOCUMENTATION ${LANG_ENGLISH} "FileSpacer was uninstalled, but its help could not be cleaned up. The remaining help files and build-info.json were preserved in $INSTDIR\help."
LangString WARNING_UNINSTALL_DOCUMENTATION ${LANG_FRENCH} "FileSpacer a été désinstallé, mais son aide n'a pas pu être nettoyée. Les fichiers d'aide restants et build-info.json ont été conservés dans $INSTDIR\help."
LangString ERROR_SCOPE ${LANG_ENGLISH} "An installation already exists in a different mode. Keep its mode and location, or uninstall it before changing them."
LangString ERROR_SCOPE ${LANG_FRENCH} "Une installation existe déjà dans un autre mode. Conservez son mode et son emplacement, ou désinstallez-la avant de les changer."
LangString MACHINE_WAIT ${LANG_ENGLISH} "Installing for all users: confirm the Windows elevation prompt, then wait for the elevated installer to finish..."
LangString MACHINE_WAIT ${LANG_FRENCH} "Installation pour tous les utilisateurs en cours : validez l'invite d'élévation de Windows, puis patientez jusqu'à la fin de l'installeur élevé…"
LangString OPEN_LOG ${LANG_ENGLISH} "Open the installation log?"
LangString OPEN_LOG ${LANG_FRENCH} "Ouvrir le journal d'installation ?"
LangString ERROR_MACHINE_CLOSED ${LANG_ENGLISH} "FileSpacer or its folder provider is still loaded in a session on this computer. Close FileSpacer everywhere, then try again."
LangString ERROR_MACHINE_CLOSED ${LANG_FRENCH} "FileSpacer ou son fournisseur de dossiers est encore chargé dans une session de cet ordinateur. Fermez FileSpacer partout, puis réessayez."
LangString ERROR_MACHINE_FILES ${LANG_ENGLISH} "The elevated installer could not copy the program files. Check access to the installation folder."
LangString ERROR_MACHINE_FILES ${LANG_FRENCH} "L'installeur élevé n'a pas pu copier les fichiers du programme. Vérifiez l'accès au dossier d'installation."
LangString ERROR_MACHINE_REGISTRY ${LANG_ENGLISH} "The elevated installer could not write the registration of the program for all users."
LangString ERROR_MACHINE_REGISTRY ${LANG_FRENCH} "L'installeur élevé n'a pas pu écrire l'inscription du programme pour tous les utilisateurs."
LangString ERROR_MACHINE_SHORTCUT ${LANG_ENGLISH} "The elevated installer could not create the Start Menu shortcut."
LangString ERROR_MACHINE_SHORTCUT ${LANG_FRENCH} "L'installeur élevé n'a pas pu créer le raccourci du menu Démarrer."
LangString ERROR_MACHINE_CONTEXT ${LANG_ENGLISH} "The elevated installer could not register the folder context menu."
LangString ERROR_MACHINE_CONTEXT ${LANG_FRENCH} "L'installeur élevé n'a pas pu inscrire le menu contextuel des dossiers."
LangString ERROR_MACHINE_OPTIONS ${LANG_ENGLISH} "The elevated installer could not save the installation options."
LangString ERROR_MACHINE_OPTIONS ${LANG_FRENCH} "L'installeur élevé n'a pas pu enregistrer les options d'installation."

Var locked
Var choicesScope
Var upgrading
Var installMode
Var parameters
Var requestedDirectory
Var machineWorker
Var delegated
Var scopeCurrent
Var scopeAll
Var notesText
Var elevatedParameters
Var elevatedResult
Var brandingBitmap
Var brandingTitleFont
Var brandingCaptionFont
Var titleFont
Var processList
Var logPath
Var updateResult
Var documentationCleanupFailed
Var installStep

; Logging must preserve both the caller's error flag and scratch registers.
; A logging failure must never hide an installation failure or create one.
!macro WORKER_LOG TEXT
    Push $R9
    Push $R8
    StrCpy $R8 0
    ${If} ${Errors}
        StrCpy $R8 1
    ${EndIf}
    ClearErrors
    DetailPrint "${TEXT}"
    ${If} $logPath != ""
        FileOpen $R9 "$logPath" a
        ${IfNot} ${Errors}
            FileSeek $R9 0 END
            FileWriteUTF16LE $R9 "${TEXT}$\r$\n"
            FileClose $R9
        ${Else}
            DetailPrint "Cannot open installation log: $logPath"
        ${EndIf}
    ${EndIf}
    ClearErrors
    ${If} $R8 == 1
        SetErrors
    ${EndIf}
    Pop $R8
    Pop $R9
!macroend

!macro INSTALL_STEP TEXT
    StrCpy $installStep "${TEXT}"
    !insertmacro WORKER_LOG "Starting: $installStep"
!macroend
!include Elevation.nsh
!include ShortcutAppID.nsh

!macro WIZARD_STYLE PREFIX
Function ${PREFIX}SetWizardArtwork
    !if "${PREFIX}" == ""
        SetAutoClose true
    !endif
    InitPluginsDir
    ${If} $LANGUAGE == ${LANG_FRENCH}
        File /oname=$PLUGINSDIR\sidebar.bmp "..\build\installer-assets\wizard-fr.bmp"
    ${Else}
        File /oname=$PLUGINSDIR\sidebar.bmp "..\build\installer-assets\wizard-en.bmp"
    ${EndIf}
    File /oname=$PLUGINSDIR\WizardBitmap.dll "..\build\installer-assets\WizardBitmap.dll"
    System::Store S
    SetCtlColors $HWNDPARENT 20252E F1F2F6
    GetDlgItem $0 $HWNDPARENT 1034
    SetCtlColors $0 20252E FFFFFF
    System::Call 'user32::SetWindowPos(p r0,p 1,i 0,i 0,i 0,i 0,i 0x13)'
    GetDlgItem $0 $HWNDPARENT 1025
    StrCpy $brandingBitmap 0
    System::Call 'user32::GetClientRect(p r0,@r1)i.r9'
    ${If} $9 != 0
        System::Call '*$1(i,i,i.r2,i.r3)'
        StrCpy $4 0
        System::Call '"$PLUGINSDIR\WizardBitmap.dll"::createWizardBitmap(w "$PLUGINSDIR\sidebar.bmp",i r2,i r3)p.r4'
        ${If} $4 P<> 0
            StrCpy $brandingBitmap $4
            ; Display the already resized bitmap without another sampling pass.
            SendMessage $0 ${STM_SETIMAGE} ${IMAGE_BITMAP} $brandingBitmap
        ${EndIf}
    ${EndIf}
    ${If} $brandingBitmap P= 0
        ${NSD_SetStretchedImage} $0 "$PLUGINSDIR\sidebar.bmp" $brandingBitmap
    ${EndIf}
    ; Native Segoe UI text avoids resampling glyphs with the sidebar bitmap.
    ; Match the wizard DPI and explicitly request CLEARTYPE_QUALITY (5).
    System::Call 'user32::GetDC(p $HWNDPARENT)p.r1'
    System::Call 'gdi32::GetDeviceCaps(p r1,i 90)i.r2'
    System::Call 'user32::ReleaseDC(p $HWNDPARENT,p r1)'
    System::Call 'kernel32::MulDiv(i 16,i r2,i -72)i.r3'
    System::Call 'gdi32::CreateFontW(i r3,i 0,i 0,i 0,i 600,i 0,i 0,i 0,i 0,i 0,i 0,i 5,i 0,w "Segoe UI")p.r4'
    StrCpy $brandingTitleFont $4
    System::Call 'kernel32::MulDiv(i 9,i r2,i -72)i.r3'
    System::Call 'gdi32::CreateFontW(i r3,i 0,i 0,i 0,i 400,i 0,i 0,i 0,i 0,i 0,i 0,i 5,i 0,w "Segoe UI")p.r4'
    StrCpy $brandingCaptionFont $4
    GetDlgItem $0 $HWNDPARENT 1050
    SetCtlColors $0 20252E F1F2F6
    SendMessage $0 ${WM_SETFONT} $brandingTitleFont 1
    GetDlgItem $0 $HWNDPARENT 1051
    SetCtlColors $0 69717C F1F2F6
    SendMessage $0 ${WM_SETTEXT} 0 "STR:$(BRANDING_SUBTITLE)"
    SendMessage $0 ${WM_SETFONT} $brandingCaptionFont 1
    GetDlgItem $0 $HWNDPARENT 1256
    SetCtlColors $0 69717C F1F2F6
    GetDlgItem $0 $HWNDPARENT 1028
    SetCtlColors $0 69717C F1F2F6
    CreateFont $titleFont "$(^Font)" 14 700
    GetDlgItem $0 $HWNDPARENT 1037
    SendMessage $0 ${WM_SETFONT} $titleFont 0
    System::Store L
FunctionEnd

Function ${PREFIX}SetPagePalette
    System::Store S
    System::Call 'user32::GetWindow(p $HWNDPARENT,i 5)p.r0'
    ${While} $0 != 0
        System::Call 'user32::GetClassNameW(p r0,w .r2,i ${NSIS_MAX_STRLEN})i.r9'
        ${If} $2 == "#32770"
            SetCtlColors $0 20252E FFFFFF
            System::Call 'user32::GetWindow(p r0,i 5)p.r1'
            ${While} $1 != 0
                System::Call 'user32::GetClassNameW(p r1,w .r2,i ${NSIS_MAX_STRLEN})i.r9'
                ${If} $2 == "Static"
                ${OrIf} $2 == "Button"
                ${OrIf} $2 == "Edit"
                    SetCtlColors $1 20252E FFFFFF
                ${EndIf}
                System::Call 'user32::GetWindow(p r1,i 2)p.r1'
            ${EndWhile}
        ${EndIf}
        System::Call 'user32::GetWindow(p r0,i 2)p.r0'
    ${EndWhile}
    System::Store L
FunctionEnd

Function ${PREFIX}FreeWizardArtwork
    ${If} $brandingBitmap != 0
        System::Call 'gdi32::DeleteObject(p $brandingBitmap)'
    ${EndIf}
    ${If} $titleFont != 0
        System::Call 'gdi32::DeleteObject(p $titleFont)'
    ${EndIf}
    ${If} $brandingTitleFont != 0
        System::Call 'gdi32::DeleteObject(p $brandingTitleFont)'
    ${EndIf}
    ${If} $brandingCaptionFont != 0
        System::Call 'gdi32::DeleteObject(p $brandingCaptionFont)'
    ${EndIf}
FunctionEnd
!macroend
!insertmacro WIZARD_STYLE ""
!insertmacro WIZARD_STYLE "un."

Function .onGUIEnd
    Call FreeWizardArtwork
FunctionEnd
Function un.onGUIEnd
    Call un.FreeWizardArtwork
FunctionEnd

Function FinishPageShow
    !insertmacro MUI_HEADER_TEXT $(FINISH_TITLE) ""
    System::Store S
    GetDlgItem $0 $HWNDPARENT 1
    SendMessage $0 ${WM_SETTEXT} 0 "STR:$(FINISH_BUTTON)"
    GetDlgItem $1 $HWNDPARENT 2
    System::Alloc 16
    Pop $2
    ${If} $2 != 0
        System::Call 'user32::GetWindowRect(p r1,p r2)'
        System::Call 'user32::MapWindowPoints(p 0,p $HWNDPARENT,p r2,i 2)'
        System::Call '*$2(i.r3,i.r4,i.r5,i.r6)'
        IntOp $5 $5 - $3
        IntOp $6 $6 - $4
        System::Call 'user32::SetWindowPos(p r0,p 0,i r3,i r4,i r5,i r6,i 0x14)'
        System::Free $2
    ${EndIf}
    ShowWindow $1 ${SW_HIDE}
    GetDlgItem $0 $HWNDPARENT 3
    ShowWindow $0 ${SW_HIDE}
    System::Store L
    nsDialogs::Create 1018
    Pop $0
    ${NSD_CreateLabel} 0 12u 100% 90u "$(FINISH_TEXT)"
    Pop $0
    Call SetPagePalette
    nsDialogs::Show
FunctionEnd

Function ScopePageShow
    !insertmacro MUI_HEADER_TEXT $(SCOPE_TITLE) $(SCOPE_SUBTITLE)
    nsDialogs::Create 1018
    Pop $0
    ${If} $0 == "error"
        Abort
    ${EndIf}
    ${NSD_CreateRadioButton} 15u 4u -15u 12u "$(SCOPE_CURRENT)"
    Pop $scopeCurrent
    ${NSD_CreateRadioButton} 15u 22u -15u 14u "$(SCOPE_ALL)"
    Pop $scopeAll
    ${If} $installMode == "AllUsers"
        ${NSD_Check} $scopeAll
    ${Else}
        ${NSD_Check} $scopeCurrent
    ${EndIf}
    nsDialogs::CreateControl STATIC "${DEFAULT_STYLES}|${SS_LEFT}" 0 0 30% 100% 10u "$(NOTES_TITLE)"
    Pop $0
    SetCtlColors $0 20252E FFFFFF
    nsDialogs::CreateControl ${__NSD_RichEdit_CLASS} "${DEFAULT_STYLES}|${WS_TABSTOP}|${WS_VSCROLL}|${ES_MULTILINE}|${ES_AUTOVSCROLL}" "${WS_EX_CLIENTEDGE}" 0 40% 100% 60% ""
    Pop $notesText
    ${NSD_RichEd_SetTextLimit} $notesText 1048576
    ${NSD_RichEd_SetCustomBackgroundColor} $notesText 0xFFFFFF
    FileOpen $1 "$PLUGINSDIR\changelog.rtf" r
    IfErrors notes_ready
    FileSeek $1 0 END $3
    FileSeek $1 0 SET
    IntOp $4 $3 + 1
    ; Load the complete RTF without the NSIS string-length limit.
    System::Call 'kernel32::GlobalAlloc(i 0x40,p r4)p.r2'
    ${If} $2 P<> 0
        System::Call 'kernel32::ReadFile(p r1,p r2,i r3,*i.r4,p 0)i.r5'
        ${If} $5 != 0
        ${AndIf} $4 == $3
            ; SETTEXTEX: ST_DEFAULT, CP_ACP. RTF carries Unicode escapes.
            System::Call '*(i 0,i 0)p.r6'
            ${If} $6 P<> 0
                SendMessage $notesText ${EM_SETTEXTEX} $6 $2
                System::Free $6
            ${EndIf}
        ${EndIf}
        System::Call 'kernel32::GlobalFree(p r2)'
    ${EndIf}
    FileClose $1
notes_ready:
    SendMessage $notesText ${EM_SETZOOM} 75 100
    SendMessage $notesText ${EM_SETREADONLY} 1 0
    SendMessage $notesText ${EM_SETSEL} 0 0
    SendMessage $notesText ${EM_SCROLLCARET} 0 0
    Call SetPagePalette
    nsDialogs::Show
FunctionEnd

Function ScopePageLeave
    ${NSD_GetState} $scopeAll $0
    ${If} $0 == ${BST_CHECKED}
        StrCpy $installMode "AllUsers"
    ${Else}
        StrCpy $installMode "CurrentUser"
    ${EndIf}
    Call SetInstallScope
FunctionEnd

Function .onInit
    ${IfNot} ${RunningX64}
    ${OrIfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_OS) /SD IDOK
        SetErrorLevel 2
        Quit
    ${EndIf}
    SetRegView 64
    Call InitializeInstall
    InitPluginsDir
    ${If} $LANGUAGE == ${LANG_FRENCH}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-fr.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_GERMAN}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-de.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_ITALIAN}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-it.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_SPANISH}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-es.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_PORTUGUESE}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-pt.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_GREEK}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-el.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_POLISH}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-pl.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_DUTCH}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-nl.rtf"
    ${ElseIf} $LANGUAGE == ${LANG_UKRAINIAN}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-uk.rtf"
    ${Else}
        File /oname=$PLUGINSDIR\changelog.rtf "..\build\installer-assets\changelog-en.rtf"
    ${EndIf}
    ; The NSIS host is x86; this worker lets LockedList inspect x64 processes.
    File /oname=$PLUGINSDIR\LockedList64.dll "plugins\LockedList64.dll"
FunctionEnd

Function un.onInit
    SetRegView 64
    ReadINIStr $installMode "$INSTDIR\install-info.ini" "Installation" "Mode"
    ReadINIStr $1 "$INSTDIR\install-info.ini" "Installation" "Language"
    ${If} $1 == ${LANG_ENGLISH}
    ${OrIf} $1 == ${LANG_FRENCH}
    ${OrIf} $1 == ${LANG_GERMAN}
    ${OrIf} $1 == ${LANG_ITALIAN}
    ${OrIf} $1 == ${LANG_SPANISH}
    ${OrIf} $1 == ${LANG_PORTUGUESE}
    ${OrIf} $1 == ${LANG_GREEK}
    ${OrIf} $1 == ${LANG_POLISH}
    ${OrIf} $1 == ${LANG_DUTCH}
    ${OrIf} $1 == ${LANG_UKRAINIAN}
        StrCpy $LANGUAGE $1
    ${EndIf}
    ${If} $installMode == "AllUsers"
        UserInfo::GetAccountType
        Pop $0
        ${If} $0 != "Admin"
            ${un.GetParameters} $parameters
            ClearErrors
            ${un.GetOptionsS} $parameters "/MachineWorker" $0
            ${IfNot} ${Errors}
                SetErrorLevel 2 ; Never loop if an elevated worker lacks its token.
                Quit
            ${EndIf}
            StrCpy $elevatedParameters "/MachineWorker"
            ${If} ${Silent}
                StrCpy $elevatedParameters "$elevatedParameters /S"
            ${EndIf}
            ; This process is already NSIS's temporary uninstaller copy.
            StrCpy $elevatedParameters "$elevatedParameters _?=$INSTDIR"
            Call un.RunElevated
            ${If} $elevatedResult == 1223
                StrCpy $elevatedResult 1
            ${EndIf}
            SetErrorLevel $elevatedResult
            Quit
        ${EndIf}
        SetShellVarContext all
    ${ElseIf} $installMode == "CurrentUser"
        SetShellVarContext current
    ${Else}
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_UNINSTALL) /SD IDOK
        SetErrorLevel 2
        Quit
    ${EndIf}
    InitPluginsDir
    File /oname=$PLUGINSDIR\LockedList64.dll "plugins\LockedList64.dll"
FunctionEnd

!macro LOCKED_PAGE PREFIX
Function ${PREFIX}LockedListShow
    !insertmacro MUI_HEADER_TEXT $(CLOSE_TITLE) $(CLOSE_TEXT)
    StrCpy $processList 0
    Call ${PREFIX}SearchModules
    ${If} $locked == 0
    ${AndIf} $R0 == "done"
        Abort ; Skip this page when there is nothing to close.
    ${EndIf}
    nsDialogs::Create 1018
    Pop $0
    ${NSD_CreateLabel} 0 4u 100% 28u "$(CLOSE_TEXT)"
    Pop $0
    ${NSD_CreateListBox} 0 40u 100% 88u ""
    Pop $processList
    Call ${PREFIX}SearchModules
    Call ${PREFIX}SetPagePalette
    nsDialogs::Show
    StrCpy $processList 0
FunctionEnd
Function ${PREFIX}LockedListLeave
    SendMessage $processList ${LB_RESETCONTENT} 0 0
    Call ${PREFIX}SearchModules
    ${If} $locked != 0
    ${OrIf} $R0 != "done"
        MessageBox MB_OK|MB_ICONSTOP $(CLOSE_TEXT) /SD IDOK
        Abort
    ${EndIf}
FunctionEnd
Function ${PREFIX}SearchCallback
    Pop $R0 ; process ID
    Pop $R1 ; path
    Pop $R2 ; description
    !insertmacro WORKER_LOG "Loaded installation target: PID=$R0; module=$R1; description=$R2"
    StrCpy $locked 1
    ${If} $processList != 0
        ${If} $R2 == ""
            StrCpy $R2 "FileSpacer"
        ${EndIf}
        SendMessage $processList ${LB_ADDSTRING} 0 "STR:$R2 ($R0)"
        Push true
    ${Else}
        Push false ; The final check only needs one match. Never terminate a process.
    ${EndIf}
FunctionEnd
Function ${PREFIX}SearchModules
    StrCpy $locked 0
    ; Only the application has to be closed. Explorer and every other host of
    ; a folder menu load FileSpacerFolder.dll for the verb state class and can
    ; keep it for a long time: that copy is moved aside, see PROVIDER_RELEASE.
    LockedList::AddModule "$INSTDIR\FileSpacer.exe"
    GetFunctionAddress $R0 ${PREFIX}SearchCallback
    LockedList::SilentSearch $R0
    Pop $R0
FunctionEnd
Function ${PREFIX}CheckClosed
    StrCpy $processList 0
    Call ${PREFIX}SearchModules
    ${If} $locked != 0
    ${OrIf} $R0 != "done"
        !insertmacro WORKER_LOG "FileSpacer.exe is still running (exit code ${EXIT_CLOSED})."
        DetailPrint $(CLOSE_TEXT)
        MessageBox MB_OK|MB_ICONSTOP $(CLOSE_TEXT) /SD IDOK
        !insertmacro WORKER_EXIT ${EXIT_CLOSED}
        Abort
    ${EndIf}
FunctionEnd
!macroend
!insertmacro LOCKED_PAGE ""
!insertmacro LOCKED_PAGE "un."

; Windows refuses to replace or delete a module another program has loaded,
; but lets it be renamed. A provider still loaded by Explorer is therefore
; moved aside under a numbered name, and the copies that are no longer loaded
; are deleted by a later installation or by the uninstaller.
!macro PROVIDER_RELEASE PREFIX
Function ${PREFIX}ClearRetiredProviders
    Push $R1
    ${For} $R1 0 9
        Delete "$INSTDIR\FileSpacerFolder.old$R1.dll" ; Fails while still loaded.
    ${Next}
    ClearErrors
    Pop $R1
FunctionEnd
; Frees the name FileSpacerFolder.dll; sets the error flag when it cannot.
Function ${PREFIX}ReleaseProvider
    Push $R1
    ClearErrors
    Delete "$INSTDIR\FileSpacerFolder.dll"
    ${If} ${FileExists} "$INSTDIR\FileSpacerFolder.dll"
        ${For} $R1 0 9
            ${IfNot} ${FileExists} "$INSTDIR\FileSpacerFolder.old$R1.dll"
                ClearErrors
                Rename "$INSTDIR\FileSpacerFolder.dll" "$INSTDIR\FileSpacerFolder.old$R1.dll"
                ${IfNot} ${Errors}
                    !insertmacro WORKER_LOG "FileSpacerFolder.dll is loaded by another program: moved aside as FileSpacerFolder.old$R1.dll."
                    ${Break}
                ${EndIf}
            ${EndIf}
        ${Next}
    ${EndIf}
    ClearErrors
    ${If} ${FileExists} "$INSTDIR\FileSpacerFolder.dll"
        SetErrors
    ${EndIf}
    Pop $R1
FunctionEnd
!macroend
!insertmacro PROVIDER_RELEASE ""
!insertmacro PROVIDER_RELEASE "un."

!macro INSTALL_VERB TYPE ARG
    ; Avoid making an added verb implicitly become the default.
    ReadRegStr $0 SHCTX "Software\Classes\${TYPE}\shell" ""
    ClearErrors ; A missing default value is normal for a new registration.
    ${If} $0 == ""
        !insertmacro INSTALL_STEP "Write context registry: Software\Classes\${TYPE}\shell []"
        WriteRegStr SHCTX "Software\Classes\${TYPE}\shell" "" "none"
        IfErrors context_failed
    ${EndIf}
    !insertmacro INSTALL_STEP "Write context registry: Software\Classes\${TYPE}\shell\filespacer []"
    WriteRegStr SHCTX "Software\Classes\${TYPE}\shell\filespacer" "" $(CONTEXT_TEXT)
    IfErrors context_failed
    !insertmacro INSTALL_STEP "Write context registry: Software\Classes\${TYPE}\shell\filespacer [Icon]"
    WriteRegStr SHCTX "Software\Classes\${TYPE}\shell\filespacer" "Icon" '"$INSTDIR\FileSpacer.exe",0'
    IfErrors context_failed
    !insertmacro INSTALL_STEP "Write context registry: Software\Classes\${TYPE}\shell\filespacer\command []"
    WriteRegStr SHCTX "Software\Classes\${TYPE}\shell\filespacer\command" "" '"$INSTDIR\FileSpacer.exe" "${ARG}"'
    IfErrors context_failed
    !insertmacro INSTALL_STEP "Write context registry: Software\Classes\${TYPE}\shell\filespacer\command [DelegateExecute]"
    WriteRegStr SHCTX "Software\Classes\${TYPE}\shell\filespacer\command" "DelegateExecute" "${EXECUTE_GUID}"
    IfErrors context_failed
!macroend

!macro CLEAR_CLASSES_DEFAULT ROOT PREFIX TYPE
    ReadRegStr $R0 ${ROOT} "${PREFIX}${TYPE}\shell" ""
    ${If} $R0 == "filespacer"
        WriteRegStr ${ROOT} "${PREFIX}${TYPE}\shell" "" "none"
    ${EndIf}
    DeleteRegValue ${ROOT} "${PREFIX}${TYPE}\shell\filespacer" "ProgrammaticAccessOnly"
    DeleteRegValue ${ROOT} "${PREFIX}${TYPE}\shell\filespacer" "CommandStateHandler"
    DeleteRegValue ${ROOT} "${PREFIX}${TYPE}\shell\filespacer" "CommandStateSync"
    DeleteRegKey ${ROOT} "${PREFIX}CLSID\{B6AE98A3-F59D-4F07-B5E8-CAD54DC5516C}"
    DeleteRegKey /ifempty ${ROOT} "${PREFIX}${TYPE}\shell\filespacer"
    DeleteRegKey ${ROOT} "${PREFIX}${TYPE}\shell\filespacer.explorer"
!macroend
!macro CLEAR_DEFAULT ROOT PREFIX TYPE
    !insertmacro CLEAR_CLASSES_DEFAULT ${ROOT} "${PREFIX}Software\Classes\" "${TYPE}"
!macroend

!macro REMOVE_VERBS
    DeleteRegKey SHCTX "Software\Classes\Directory\shell\filespacer"
    DeleteRegKey SHCTX "Software\Classes\Directory\Background\shell\filespacer"
    DeleteRegKey SHCTX "Software\Classes\CompressedFolder\shell\filespacer"
    DeleteRegKey SHCTX "Software\Classes\Drive\shell\filespacer"
    DeleteRegKey SHCTX "Software\Classes\NetServer\shell\filespacer"
    DeleteRegKey SHCTX "Software\Classes\NetShare\shell\filespacer"
!macroend

!macro CLEANUP_FUNCTIONS PREFIX
Function ${PREFIX}CleanupCurrentUser
    ClearErrors
    ExecWait '"$INSTDIR\FileSpacer.exe" /restore-open-verbs' $9
    ${If} ${Errors}
    ${OrIf} $9 != 0
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_DEFAULT) /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}
    !insertmacro CLEAR_DEFAULT HKCU "" "Directory"
    !insertmacro CLEAR_DEFAULT HKCU "" "CompressedFolder"
    !insertmacro CLEAR_DEFAULT HKCU "" "Drive"
    !insertmacro CLEAR_DEFAULT HKCU "" "NetServer"
    !insertmacro CLEAR_DEFAULT HKCU "" "NetShare"
    !insertmacro CLEAR_DEFAULT HKCU "" "Directory\Background"
FunctionEnd
Function ${PREFIX}CleanupUser
    Pop $0
    ClearErrors
    ExecWait '"$INSTDIR\FileSpacer.exe" /restore-open-verbs "$0"' $9
    ${If} ${Errors}
    ${OrIf} $9 != 0
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_DEFAULT) /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}
    StrCpy $1 $0 8 -8
    ${If} $1 == "_Classes"
        ; UsrClass.dat contains the Classes subtree itself, not Software\Classes.
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "Directory"
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "CompressedFolder"
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "Drive"
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "NetServer"
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "NetShare"
        !insertmacro CLEAR_CLASSES_DEFAULT HKU "$0\" "Directory\Background"
    ${Else}
        !insertmacro CLEAR_DEFAULT HKU "$0\" "Directory"
        !insertmacro CLEAR_DEFAULT HKU "$0\" "CompressedFolder"
        !insertmacro CLEAR_DEFAULT HKU "$0\" "Drive"
        !insertmacro CLEAR_DEFAULT HKU "$0\" "NetServer"
        !insertmacro CLEAR_DEFAULT HKU "$0\" "NetShare"
        !insertmacro CLEAR_DEFAULT HKU "$0\" "Directory\Background"
    ${EndIf}
FunctionEnd
!macroend
!insertmacro CLEANUP_FUNCTIONS ""
!insertmacro CLEANUP_FUNCTIONS "un."
!insertmacro _EnumUsersReg ""

!macro CLEANUP_DEFAULTS PREFIX
    !insertmacro CLEAR_DEFAULT SHCTX "" "Directory"
    !insertmacro CLEAR_DEFAULT SHCTX "" "CompressedFolder"
    !insertmacro CLEAR_DEFAULT SHCTX "" "Drive"
    !insertmacro CLEAR_DEFAULT SHCTX "" "NetServer"
    !insertmacro CLEAR_DEFAULT SHCTX "" "NetShare"
    !insertmacro CLEAR_DEFAULT SHCTX "" "Directory\Background"
    ${If} $installMode == "CurrentUser"
        Call ${PREFIX}CleanupCurrentUser
    ${Else}
        !insertmacro EnumUsersReg "${PREFIX}" ${PREFIX}CleanupUser filespacer.temp
    ${EndIf}
!macroend

Section "FileSpacer" SecBase
    SectionIn RO
    !insertmacro WORKER_LOG "Setup context: version=${PRODUCT_VERSION}; scope=$installMode; worker=$machineWorker; language=$LANGUAGE; directory=$INSTDIR; temp=$TEMP; plugins=$PLUGINSDIR; result=$updateResult"
    Call LogInstallComponents
    ClearErrors
    ${GetFileVersion} "$INSTDIR\FileSpacer.exe" $0
    ${If} ${Errors}
        StrCpy $0 "unavailable (missing file, unreadable file or absent version resource)"
    ${EndIf}
    !insertmacro WORKER_LOG "Existing executable version: $0"
    ClearErrors
    ; Prevent parallel installations from masking each other's COM registration.
    ; The parent checks the initiating user's HKCU, not an alternate admin's.
    ${If} $machineWorker != 1
        ${If} $installMode == "AllUsers"
            ReadRegStr $0 HKCU "Software\FileSpacer" "Install_Dir"
        ${Else}
            ReadRegStr $0 HKLM "Software\FileSpacer" "Install_Dir"
        ${EndIf}
        ${If} $0 != ""
            !insertmacro WORKER_LOG "ERROR: conflicting installation in the other scope: $0"
            MessageBox MB_OK|MB_ICONSTOP $(ERROR_SCOPE) /SD IDOK
            !insertmacro WORKER_EXIT ${EXIT_SCOPE}
            Abort
        ${EndIf}
    ${EndIf}
    ReadRegStr $1 SHCTX "Software\FileSpacer" "Install_Dir"
    ${If} $1 != ""
    ${AndIf} $1 != $INSTDIR
        !insertmacro WORKER_LOG "An installation already exists at $1, not at $INSTDIR."
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_SCOPE) /SD IDOK
        !insertmacro WORKER_EXIT ${EXIT_SCOPE}
        Abort
    ${EndIf}
    Call CheckClosed ; Also covers silent setup and launches after the custom page.
    ${If} $installMode == "AllUsers"
    ${AndIf} $machineWorker != 1
        StrCpy $delegated 1
        Call InstallForAllUsers
        ${If} $elevatedResult != 0
            ${If} $elevatedResult == 1223
                StrCpy $elevatedResult 1 ; Match NSIS and the updater's cancellation code.
            ${Else}
                Call ExplainWorkerFailure
            ${EndIf}
            SetErrorLevel $elevatedResult
            Abort
        ${EndIf}
        Goto install_done
    ${EndIf}
    !insertmacro WORKER_LOG "Copying the program files to $INSTDIR (mode $installMode)."
    ClearErrors
    !insertmacro INSTALL_STEP "Create/select directory: $INSTDIR"
    SetOutPath "$INSTDIR"
    IfErrors files_failed
    SetOverwrite on
    !insertmacro INSTALL_STEP "Clean installed documentation before file replacement"
    !insertmacro CleanInstalledDocumentation "Upgrade" files_failed
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\FileSpacer.exe"
    File "..\build\release\FileSpacer.exe"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Release the installed provider: $INSTDIR\FileSpacerFolder.dll"
    Call ClearRetiredProviders
    Call ReleaseProvider
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\FileSpacerFolder.dll"
    File "..\build\release\FileSpacerFolder.dll"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\LICENSE.txt"
    File /oname=LICENSE.txt "..\LICENSE"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\LockedList-LICENSE.txt"
    File /oname=LockedList-LICENSE.txt "plugins\LockedList.txt"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\Lucide-LICENSE.txt"
    File /oname=Lucide-LICENSE.txt "..\licenses\Lucide-LICENSE.txt"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\RadixIcons-LICENSE.txt"
    File /oname=RadixIcons-LICENSE.txt "..\licenses\RadixIcons-LICENSE.txt"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\SQLite-NOTICE.txt"
    File /oname=SQLite-NOTICE.txt "..\third_party\sqlite\README.txt"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\THIRD_PARTY_NOTICES.md"
    File /oname=THIRD_PARTY_NOTICES.md "..\THIRD_PARTY_NOTICES.md"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Extract file: $INSTDIR\privacy-policy.md"
    File /oname=privacy-policy.md "..\docs\en\privacy-policy.md"
    IfErrors files_failed
    !insertmacro InstallDocumentation
    !insertmacro INSTALL_STEP "Create/select directory: $INSTDIR"
    SetOutPath "$INSTDIR"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Write uninstaller: $INSTDIR\uninstall.exe"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Write INI: $INSTDIR\install-info.ini [Installation] Mode"
    WriteINIStr "$INSTDIR\install-info.ini" "Installation" "Mode" $installMode
    IfErrors files_failed
    !insertmacro INSTALL_STEP "Write INI: $INSTDIR\install-info.ini [Installation] Language"
    WriteINIStr "$INSTDIR\install-info.ini" "Installation" "Language" $LANGUAGE
    IfErrors files_failed
    !insertmacro WORKER_LOG "Files installed; writing registration (scope $installMode)."

    !insertmacro INSTALL_STEP "Write registry (SHCTX): Software\FileSpacer [InstallMode]"
    WriteRegStr SHCTX "Software\FileSpacer" "InstallMode" $installMode
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): Software\FileSpacer [Install_Dir]"
    WriteRegStr SHCTX "Software\FileSpacer" "Install_Dir" "$INSTDIR"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [DisplayName]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "DisplayName" "FileSpacer"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [DisplayVersion]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "DisplayVersion" "${PRODUCT_VERSION}"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [DisplayIcon]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "DisplayIcon" '"$INSTDIR\FileSpacer.exe",0'
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [InstallLocation]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "InstallLocation" "$INSTDIR"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [VersionMajor]"
    WriteRegDWORD SHCTX "${REG_UNINST_KEY}" "VersionMajor" ${PRODUCT_VERSION_1}
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [VersionMinor]"
    WriteRegDWORD SHCTX "${REG_UNINST_KEY}" "VersionMinor" ${PRODUCT_VERSION_2}
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [UninstallString]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe" /$installMode'
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [QuietUninstallString]"
    WriteRegStr SHCTX "${REG_UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /$installMode /S'
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [NoModify]"
    WriteRegDWORD SHCTX "${REG_UNINST_KEY}" "NoModify" 1
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [NoRepair]"
    WriteRegDWORD SHCTX "${REG_UNINST_KEY}" "NoRepair" 1
    IfErrors registry_failed
    SectionGetSize ${SecBase} $0
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_UNINST_KEY} [EstimatedSize]"
    WriteRegDWORD SHCTX "${REG_UNINST_KEY}" "EstimatedSize" $0
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_APPPATH_KEY} []"
    WriteRegStr SHCTX "${REG_APPPATH_KEY}" "" "$INSTDIR\FileSpacer.exe"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): ${REG_APPPATH_KEY} [DropTarget]"
    WriteRegStr SHCTX "${REG_APPPATH_KEY}" "DropTarget" "${EXECUTE_GUID}"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): Software\Classes\CLSID\${EXECUTE_GUID} []"
    WriteRegStr SHCTX "Software\Classes\CLSID\${EXECUTE_GUID}" "" "FileSpacer"
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): Software\Classes\CLSID\${EXECUTE_GUID}\LocalServer32 []"
    WriteRegStr SHCTX "Software\Classes\CLSID\${EXECUTE_GUID}\LocalServer32" "" '"$INSTDIR\FileSpacer.exe"'
    IfErrors registry_failed
    !insertmacro INSTALL_STEP "Write registry (SHCTX): Software\Classes\CLSID\${EXECUTE_GUID}\LocalServer32 [ServerExecutable]"
    WriteRegStr SHCTX "Software\Classes\CLSID\${EXECUTE_GUID}\LocalServer32" "ServerExecutable" "$INSTDIR\FileSpacer.exe"
    IfErrors registry_failed
    ; The mixed-sorting provider registers itself in the scope of this setup:
    ; DllRegisterServer writes HKLM from the elevated worker (all users);
    ; "/n /i:user" reaches its DllInstall, which writes HKCU (current user)
    ; whether or not this process happens to be elevated. The NSIS host is x86:
    ; without redirection, $SYSDIR\regsvr32.exe is the x64 one.
    !insertmacro INSTALL_STEP "Register COM server ($installMode): $INSTDIR\FileSpacerFolder.dll"
    ${DisableX64FSRedirection}
    ${If} $installMode == "AllUsers"
        ExecWait '"$SYSDIR\regsvr32.exe" /s "$INSTDIR\FileSpacerFolder.dll"' $0
    ${Else}
        ExecWait '"$SYSDIR\regsvr32.exe" /s /n /i:user "$INSTDIR\FileSpacerFolder.dll"' $0
    ${EndIf}
    ${EnableX64FSRedirection}
    !insertmacro WORKER_LOG "Mixed-sorting provider registration: regsvr32 exit=$0 (NSIS error flag preserved)."
    ${If} ${Errors}
    ${OrIf} $0 != 0
        Goto registry_failed
    ${EndIf}
    !insertmacro WORKER_LOG "Registration written."
    Goto install_done
files_failed:
    !insertmacro WORKER_LOG "ERROR: $installStep; NSIS file-operation failure (exit ${EXIT_FILES}; not a Windows error code)."
    !insertmacro WORKER_LOG "Copying the program files to $INSTDIR failed (exit code ${EXIT_FILES})."
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
    !insertmacro WORKER_EXIT ${EXIT_FILES}
    Abort
registry_failed:
    !insertmacro WORKER_LOG "ERROR: $installStep; NSIS registry-write failure (exit ${EXIT_REGISTRY})."
    !insertmacro WORKER_LOG "Writing the registration failed (exit code ${EXIT_REGISTRY})."
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
    !insertmacro WORKER_EXIT ${EXIT_REGISTRY}
    Abort
install_done:
SectionEnd

Section "$(SEC_START)" SecStart
    ${If} $delegated == 1
        Goto shortcut_done
    ${EndIf}
    !insertmacro WORKER_LOG "Creating the Start Menu shortcut."
    ClearErrors
    !insertmacro INSTALL_STEP "Create shortcut: $SMPROGRAMS\FileSpacer.lnk -> $INSTDIR\FileSpacer.exe"
    CreateShortcut /NoWorkingDir "$SMPROGRAMS\FileSpacer.lnk" "$INSTDIR\FileSpacer.exe"
    IfErrors shortcut_failed
    !insertmacro INSTALL_STEP "Set shortcut AppUserModelID: $SMPROGRAMS\FileSpacer.lnk"
    Call SetShortcutAppID
    Pop $0
    !insertmacro WORKER_LOG "Shortcut AppUserModelID HRESULT: $0"
    ${If} $0 != 0
shortcut_failed:
        !insertmacro WORKER_LOG "ERROR: $installStep"
        !insertmacro WORKER_LOG "Creating the Start Menu shortcut failed (exit code ${EXIT_SHORTCUT})."
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
        !insertmacro WORKER_EXIT ${EXIT_SHORTCUT}
        Abort
    ${EndIf}
shortcut_done:
SectionEnd

Section "$(SEC_CONTEXT)" SecContext
    ${If} $delegated == 1
        Goto context_done
    ${EndIf}
    !insertmacro WORKER_LOG "Registering the folder context menu."
    ClearErrors
    !insertmacro INSTALL_VERB "Directory" "%1"
    !insertmacro INSTALL_VERB "Directory\Background" "%V"
    !insertmacro INSTALL_VERB "CompressedFolder" "%1"
    !insertmacro INSTALL_VERB "Drive" "%1"
    !insertmacro INSTALL_VERB "NetServer" "%1"
    !insertmacro INSTALL_VERB "NetShare" "%1"
    Goto context_done
context_failed:
    !insertmacro WORKER_LOG "ERROR: $installStep"
    !insertmacro WORKER_LOG "Registering the folder context menu failed (exit code ${EXIT_CONTEXT})."
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
    !insertmacro WORKER_EXIT ${EXIT_CONTEXT}
    Abort
context_done:
SectionEnd

Section /o "$(SEC_DEFAULT)" SecDefault
    ; Match settings::setDefaultBrowser: this choice belongs to the current user.
    ; Leaving this option unchecked preserves an existing default association.
    ; The unelevated parent applies HKCU choices for the original user.
    ${If} $machineWorker == 1
        Goto default_done
    ${EndIf}
    ; An unattended upgrade must not reclaim a default changed since installation.
    ${If} ${Silent}
    ${AndIf} $upgrading == 1
        Goto default_done
    ${EndIf}
    ClearErrors
    !insertmacro INSTALL_STEP "Set personal default through FileSpacer"
    ExecWait '"$INSTDIR\FileSpacer.exe" /set-default-browser' $0
    IfErrors default_failed
    ${If} $0 != 0
        Goto default_failed
    ${EndIf}
    Goto default_done
default_failed:
    !insertmacro WORKER_LOG "ERROR: $installStep"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_DEFAULT) /SD IDOK
    SetErrorLevel 2
    Abort
default_done:
SectionEnd

Function .onSelChange
    ${If} ${SectionIsSelected} ${SecDefault}
        !insertmacro SelectSection ${SecContext}
    ${EndIf}
FunctionEnd

; Defined after the optional sections so their IDs are available to NSIS.
Function LogInstallComponents
    Push $0
    Push $1
    Push $2
    SectionGetFlags ${SecStart} $0
    IntOp $0 $0 & ${SF_SELECTED}
    SectionGetFlags ${SecContext} $1
    IntOp $1 $1 & ${SF_SELECTED}
    SectionGetFlags ${SecDefault} $2
    IntOp $2 $2 & ${SF_SELECTED}
    !insertmacro WORKER_LOG "Components: StartMenu=$0; ContextMenu=$1; DefaultFileManager=$2"
    Pop $2
    Pop $1
    Pop $0
FunctionEnd

!macro RESTORE_COMPONENT SECTION KEY
    ReadINIStr $0 "$INSTDIR\install-info.ini" "Components" "${KEY}"
    ${If} $0 == "1"
        !insertmacro SelectSection ${SECTION}
    ${ElseIf} $0 == "0"
        !insertmacro UnselectSection ${SECTION}
    ${EndIf}
!macroend

Function RestoreInstallChoices
    ; Called after selecting the scope and restoring its installation directory.
    ; Do not discard edits when revisiting the same scope.
    ${If} $choicesScope == $installMode
        Return
    ${EndIf}
    Push $0
    StrCpy $choicesScope $installMode
    StrCpy $upgrading 0
    !insertmacro SelectSection ${SecStart}
    !insertmacro SelectSection ${SecContext}
    !insertmacro UnselectSection ${SecDefault}
    ReadINIStr $0 "$INSTDIR\install-info.ini" "Installation" "Mode"
    ${If} $0 == $installMode
        StrCpy $upgrading 1
        ; Migrate older installers without saved checkboxes from installed state.
        ${IfNot} ${FileExists} "$SMPROGRAMS\FileSpacer.lnk"
            !insertmacro UnselectSection ${SecStart}
        ${EndIf}
        ReadRegStr $0 SHCTX "Software\Classes\Directory\shell\filespacer\command" ""
        ${If} $0 == ""
            !insertmacro UnselectSection ${SecContext}
        ${EndIf}
        ReadRegStr $0 HKCR "Directory\shell" ""
        ${If} $0 == "filespacer"
            !insertmacro SelectSection ${SecDefault}
        ${ElseIf} $0 == "open"
            ReadRegStr $0 HKCR "Directory\shell\open\command" "DelegateExecute"
            ${If} $0 == "${EXECUTE_GUID}"
                !insertmacro SelectSection ${SecDefault}
            ${EndIf}
        ${EndIf}
        !insertmacro RESTORE_COMPONENT ${SecStart} "StartMenu"
        !insertmacro RESTORE_COMPONENT ${SecContext} "ContextMenu"
        !insertmacro RESTORE_COMPONENT ${SecDefault} "DefaultFileManager"
    ${EndIf}
    Call .onSelChange
    ClearErrors
    Pop $0
FunctionEnd

Function RestoreInstallLanguage
    ; LANGUAGE is changed only during .onInit, never while revisiting a page.
    ReadINIStr $0 "$INSTDIR\install-info.ini" "Installation" "Language"
    ${If} $0 == ${LANG_ENGLISH}
    ${OrIf} $0 == ${LANG_FRENCH}
    ${OrIf} $0 == ${LANG_GERMAN}
    ${OrIf} $0 == ${LANG_ITALIAN}
    ${OrIf} $0 == ${LANG_SPANISH}
    ${OrIf} $0 == ${LANG_PORTUGUESE}
    ${OrIf} $0 == ${LANG_GREEK}
    ${OrIf} $0 == ${LANG_POLISH}
    ${OrIf} $0 == ${LANG_DUTCH}
    ${OrIf} $0 == ${LANG_UKRAINIAN}
        StrCpy $LANGUAGE $0
    ${EndIf}
    ClearErrors
FunctionEnd

Function SetInstallScope
    ${If} $choicesScope == $installMode
        Return ; Also preserve an edited installation directory on Back/Next.
    ${EndIf}
    ${If} $installMode == "AllUsers"
        SetShellVarContext all
        StrCpy $INSTDIR "$PROGRAMFILES64\FileSpacer"
    ${Else}
        SetShellVarContext current
        GetKnownFolderPath $INSTDIR {5CD7AEE2-2219-4A67-B85D-6C9CE15660CB}
        ${If} $INSTDIR == ""
            StrCpy $INSTDIR "$LOCALAPPDATA\Programs"
        ${EndIf}
        StrCpy $INSTDIR "$INSTDIR\FileSpacer"
    ${EndIf}
    ReadRegStr $0 SHCTX "Software\FileSpacer" "Install_Dir"
    ${If} $0 != ""
        StrCpy $INSTDIR $0
    ${EndIf}
    Call RestoreInstallChoices
FunctionEnd

!macro WORKER_COMPONENT SECTION KEY
    ClearErrors
    ${GetOptionsS} $parameters "/${KEY}=" $0
    IfErrors worker_invalid
    ${If} $0 == "1"
        !insertmacro SelectSection ${SECTION}
    ${ElseIf} $0 == "0"
        !insertmacro UnselectSection ${SECTION}
    ${Else}
        Goto worker_invalid
    ${EndIf}
!macroend

Function InitializeInstall
    StrCpy $requestedDirectory $INSTDIR ; NSIS's optional /D=, kept last on the command line.
    ${GetParameters} $parameters
    ClearErrors
    ${GetOptionsS} $parameters "/Log=" $logPath
    ${If} ${Errors}
        StrCpy $logPath "$TEMP\FileSpacer-install.log"
    ${EndIf}
    ClearErrors
    ${GetOptionsS} $parameters "/MachineWorker" $0
    ${IfNot} ${Errors}
        StrCpy $machineWorker 1
        SetSilent silent
        ClearErrors
        ${GetOptionsS} $parameters "/Log=" $logPath
        ${If} ${Errors}
            StrCpy $logPath ""
        ${EndIf}
        ClearErrors
        !insertmacro WORKER_LOG "Elevated worker started with: $parameters"
        ${GetTime} "" "L" $R0 $R1 $R2 $R3 $R4 $R5 $R6
        !insertmacro WORKER_LOG "Worker local time: $R2-$R1-$R0 $R4:$R5:$R6"
        UserInfo::GetAccountType
        Pop $0
        !insertmacro WORKER_LOG "Machine worker token account type: $0"
        ${If} $0 != "Admin"
        ${OrIf} $INSTDIR == ""
            Goto worker_invalid
        ${EndIf}
        StrCpy $installMode "AllUsers"
        SetShellVarContext all
        ClearErrors
        ${GetOptionsS} $parameters "/AllUsers" $0
        IfErrors worker_invalid
        !insertmacro WORKER_COMPONENT ${SecStart} "StartMenu"
        !insertmacro WORKER_COMPONENT ${SecContext} "ContextMenu"
        !insertmacro WORKER_COMPONENT ${SecDefault} "DefaultFileManager"
        ClearErrors
        ${GetOptionsS} $parameters "/Language=" $0
        IfErrors worker_invalid
        ${If} $0 != ${LANG_ENGLISH}
        ${AndIf} $0 != ${LANG_FRENCH}
        ${AndIf} $0 != ${LANG_GERMAN}
        ${AndIf} $0 != ${LANG_ITALIAN}
        ${AndIf} $0 != ${LANG_SPANISH}
        ${AndIf} $0 != ${LANG_PORTUGUESE}
        ${AndIf} $0 != ${LANG_GREEK}
        ${AndIf} $0 != ${LANG_POLISH}
        ${AndIf} $0 != ${LANG_DUTCH}
        ${AndIf} $0 != ${LANG_UKRAINIAN}
            Goto worker_invalid
        ${EndIf}
        StrCpy $LANGUAGE $0
        Call .onSelChange
        Return
    ${EndIf}
    ClearErrors
    FileOpen $R9 "$logPath" w
    ${IfNot} ${Errors}
        FileWriteUTF16LE /BOM $R9 ""
        FileClose $R9
    ${EndIf}
    ClearErrors
    !insertmacro WORKER_LOG "Setup started: $EXEPATH; parameters=$parameters"
    ${GetTime} "" "L" $R0 $R1 $R2 $R3 $R4 $R5 $R6
    !insertmacro WORKER_LOG "Setup local time: $R2-$R1-$R0 $R4:$R5:$R6"
    ${GetOptionsS} $parameters "/UpdateResult=" $updateResult
    ${If} ${Errors}
        StrCpy $updateResult ""
    ${EndIf}
    ClearErrors
    StrCpy $installMode "CurrentUser"
    ReadRegStr $0 HKCU "Software\FileSpacer" "Install_Dir"
    ${If} $0 == ""
        ReadRegStr $0 HKLM "Software\FileSpacer" "Install_Dir"
        ${If} $0 != ""
            StrCpy $installMode "AllUsers"
        ${EndIf}
    ${EndIf}
    ClearErrors
    ${GetOptionsS} $parameters "/CurrentUser" $0
    ${IfNot} ${Errors}
        StrCpy $installMode "CurrentUser"
    ${EndIf}
    ClearErrors
    ${GetOptionsS} $parameters "/AllUsers" $0
    ${IfNot} ${Errors}
        StrCpy $installMode "AllUsers"
    ${EndIf}
    Call SetInstallScope
    ${If} $requestedDirectory != ""
        StrCpy $INSTDIR $requestedDirectory
        StrCpy $choicesScope ""
        Call RestoreInstallChoices
    ${EndIf}
    Call RestoreInstallLanguage
    Return
worker_invalid:
    !insertmacro WORKER_LOG "ERROR: invalid machine-worker options or unelevated token; directory=$INSTDIR; parameters=$parameters"
    SetErrorLevel 2
    Quit
FunctionEnd

Function InstallForAllUsers
    SectionGetFlags ${SecStart} $0
    IntOp $0 $0 & ${SF_SELECTED}
    SectionGetFlags ${SecContext} $1
    IntOp $1 $1 & ${SF_SELECTED}
    SectionGetFlags ${SecDefault} $2
    IntOp $2 $2 & ${SF_SELECTED}
    ; The worker is silent: it logs into a file the parent replays afterwards.
    StrCpy $logPath "$TEMP\FileSpacer-install-machine.log"
    ClearErrors
    FileOpen $R9 "$logPath" w
    ${IfNot} ${Errors}
        FileWriteUTF16LE /BOM $R9 ""
        FileClose $R9
    ${EndIf}
    ClearErrors
    DetailPrint $(MACHINE_WAIT)
    FindWindow $R8 "#32770" "" $HWNDPARENT
    GetDlgItem $R8 $R8 1006
    SendMessage $R8 ${WM_SETTEXT} 0 "STR:$(MACHINE_WAIT)"
    StrCpy $elevatedParameters "/S /AllUsers /MachineWorker /StartMenu=$0 /ContextMenu=$1 /DefaultFileManager=$2 /Language=$LANGUAGE /Log=$\"$logPath$\" /D=$INSTDIR"
    Call RunElevated
    !insertmacro WORKER_LOG "Machine worker launch/wait result: $elevatedResult"
    Call ReplayWorkerLog
FunctionEnd

Function ReplayWorkerLog
    ${If} $logPath == ""
        Return
    ${EndIf}
    ClearErrors
    FileOpen $R9 "$logPath" r
    ${If} ${Errors}
        ClearErrors
        Return
    ${EndIf}
    ${Do}
        FileReadUTF16LE $R9 $R8
        ${If} ${Errors}
            ${ExitDo}
        ${EndIf}
        StrCpy $R7 $R8 2 -2
        ${If} $R7 == "$\r$\n"
            StrCpy $R8 $R8 -2
        ${EndIf}
        ${If} $R8 != ""
            DetailPrint $R8
        ${EndIf}
    ${Loop}
    FileClose $R9
    ClearErrors
FunctionEnd

; Names the cause reported by the worker's exit code, then offers its log.
Function ExplainWorkerFailure
    ${Switch} $elevatedResult
        ${Case} ${EXIT_CLOSED}
            StrCpy $R8 $(ERROR_MACHINE_CLOSED)
            ${Break}
        ${Case} ${EXIT_SCOPE}
            StrCpy $R8 $(ERROR_SCOPE)
            ${Break}
        ${Case} ${EXIT_FILES}
            StrCpy $R8 $(ERROR_MACHINE_FILES)
            ${Break}
        ${Case} ${EXIT_REGISTRY}
            StrCpy $R8 $(ERROR_MACHINE_REGISTRY)
            ${Break}
        ${Case} ${EXIT_SHORTCUT}
            StrCpy $R8 $(ERROR_MACHINE_SHORTCUT)
            ${Break}
        ${Case} ${EXIT_CONTEXT}
            StrCpy $R8 $(ERROR_MACHINE_CONTEXT)
            ${Break}
        ${Case} ${EXIT_OPTIONS}
            StrCpy $R8 $(ERROR_MACHINE_OPTIONS)
            ${Break}
        ${Default}
            StrCpy $R8 "$(ERROR_MACHINE) ($elevatedResult)"
    ${EndSwitch}
    MessageBox MB_YESNO|MB_ICONSTOP "$R8$\r$\n$\r$\n$(OPEN_LOG)" /SD IDNO IDNO explain_done
    ExecShell "open" "$logPath"
explain_done:
FunctionEnd

!macro SAVE_COMPONENT SECTION KEY
    SectionGetFlags ${SECTION} $0
    IntOp $0 $0 & ${SF_SELECTED}
    !insertmacro WORKER_LOG "Saving component ${KEY}=$0 in $INSTDIR\install-info.ini"
    WriteINIStr "$INSTDIR\install-info.ini" "Components" "${KEY}" $0
    ${If} ${Errors}
        !insertmacro WORKER_LOG "ERROR: saving component ${KEY}=$0 in $INSTDIR\install-info.ini"
    ${EndIf}
!macroend

Function WriteUpdateResult
    ; Only the initiating parent writes the result, under its original identity.
    ; An elevated worker must finish all machine changes before this is called.
    ${If} $machineWorker == 1
    ${OrIf} $updateResult == ""
        Return
    ${EndIf}
    ClearErrors
    FileOpen $R9 "$updateResult" w
    IfErrors result_failed
    FileWriteUTF16LE /BOM $R9 "[Installation]$\r$\nMode=$installMode$\r$\nExecutable=$INSTDIR\FileSpacer.exe$\r$\nComplete=1$\r$\n"
    ${If} ${Errors}
        FileClose $R9
        Delete "$updateResult"
        Goto result_failed
    ${EndIf}
    FileClose $R9
    ${IfNot} ${Errors}
        Return
    ${EndIf}
    Delete "$updateResult"
result_failed:
    !insertmacro WORKER_LOG "ERROR: writing installation result: $updateResult"
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
    SetErrorLevel 2
    Abort
FunctionEnd

Section -ApplyOptions
    ; An unchecked component also removes a component installed by an earlier version.
    ${If} $delegated != 1
        ${IfNot} ${SectionIsSelected} ${SecStart}
            Delete "$SMPROGRAMS\FileSpacer.lnk"
        ${EndIf}
        ${IfNot} ${SectionIsSelected} ${SecContext}
            !insertmacro REMOVE_VERBS
            !insertmacro CLEANUP_DEFAULTS ""
        ${EndIf}
    ${EndIf}
    ${If} $machineWorker != 1
    ${AndIf} ${SectionIsSelected} ${SecContext}
        ; Use the same per-user synchronization as Settings and normal startup.
        ; This also preserves and reflects a default selected before this upgrade.
        ClearErrors
        !insertmacro WORKER_LOG "Starting user context-menu synchronization: $INSTDIR\FileSpacer.exe /sync-context-menus"
        ExecWait '"$INSTDIR\FileSpacer.exe" /sync-context-menus' $0
        !insertmacro WORKER_LOG "User context-menu synchronization: exit=$0 (NSIS error flag preserved)."
        ${If} ${Errors}
        ${OrIf} $0 != 0
            MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
            SetErrorLevel 2
            Abort
        ${EndIf}
    ${EndIf}
    ${If} $installMode == "AllUsers"
    ${AndIf} $machineWorker != 1
        ; HKCU precedes HKLM in HKCR: a per-user registration left by an earlier
        ; per-user run or a portable copy would mask the worker's per-machine one.
        ; Only the unelevated parent reaches the initiating user's HKCU.
        !insertmacro WORKER_LOG "Removing the current user's residual mixed-sorting provider registration (HKCU)."
        DeleteRegKey HKCU "Software\Classes\CLSID\{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}"
    ${EndIf}
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
    ${If} $delegated == 1
        Goto options_done ; The elevated worker already persisted all checkboxes.
    ${EndIf}
    ClearErrors
    !insertmacro SAVE_COMPONENT ${SecStart} "StartMenu"
    !insertmacro SAVE_COMPONENT ${SecContext} "ContextMenu"
    !insertmacro SAVE_COMPONENT ${SecDefault} "DefaultFileManager"
    ${If} ${Errors}
        !insertmacro WORKER_LOG "Saving the installation options failed (exit code ${EXIT_OPTIONS})."
        MessageBox MB_OK|MB_ICONSTOP $(ERROR_INSTALL) /SD IDOK
        !insertmacro WORKER_EXIT ${EXIT_OPTIONS}
        Abort
    ${EndIf}
    !insertmacro WORKER_LOG "Elevated worker finished successfully."
options_done:
    Call WriteUpdateResult
SectionEnd

Section "Uninstall"
    Call un.CheckClosed
    ; Restore open while the executable and its saved values are still available.
    !insertmacro CLEANUP_DEFAULTS "un."
    ; Delete owned files only. No wildcards and no recursive installation-directory deletion.
    StrCpy $documentationCleanupFailed 0
    ClearErrors
    !insertmacro RemoveDocumentation
    IfFileExists "$INSTDIR\FileSpacer.exe" 0 exe_removed
    Delete "$INSTDIR\FileSpacer.exe"
    IfErrors uninstall_failed ; Keep the registration when the executable cannot be removed.
exe_removed:
    Call un.ClearRetiredProviders
    Call un.ReleaseProvider
    IfErrors uninstall_failed
    ReadRegStr $0 HKCU "Software\Classes\CLSID\{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}\InprocServer32" ""
    ${If} $0 == "$INSTDIR\FileSpacerFolder.dll"
        DeleteRegKey HKCU "Software\Classes\CLSID\{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}"
        RMDir "$LOCALAPPDATA\FileSpacer\ShellView.{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}"
    ${EndIf}
    ; The /test mode of the installed program registers its own class and junction.
    ReadRegStr $0 HKCU "Software\Classes\CLSID\{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}\InprocServer32" ""
    ${If} $0 == "$INSTDIR\FileSpacerFolder.dll"
        DeleteRegKey HKCU "Software\Classes\CLSID\{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}"
        RMDir "$LOCALAPPDATA\FileSpacer\TestShellView.{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}"
    ${EndIf}
    ; The per-machine registration written by DllRegisterServer for all users.
    ${If} $installMode == "AllUsers"
        ReadRegStr $0 HKLM "Software\Classes\CLSID\{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}\InprocServer32" ""
        ${If} $0 == "$INSTDIR\FileSpacerFolder.dll"
            DeleteRegKey HKLM "Software\Classes\CLSID\{4FDD0CE1-6FD0-441C-AD2D-6DD056610DE3}"
        ${EndIf}
    ${EndIf}
    Delete "$INSTDIR\LICENSE.txt"
    Delete "$INSTDIR\LockedList-LICENSE.txt"
    Delete "$INSTDIR\Lucide-LICENSE.txt"
    Delete "$INSTDIR\RadixIcons-LICENSE.txt"
    Delete "$INSTDIR\SQLite-NOTICE.txt"
    Delete "$INSTDIR\THIRD_PARTY_NOTICES.md"
    Delete "$INSTDIR\privacy-policy.md"
    Delete "$INSTDIR\ShortcutProperties-LICENSE.txt"
    Delete "$INSTDIR\install-info.ini"
    Delete "$INSTDIR\uninstall.exe"
    ${If} ${FileExists} "$INSTDIR\FileSpacerFolder.old?.dll"
        ; A provider still loaded by another program cannot be deleted now.
        ; An elevated uninstaller hands it and the directory to Windows for
        ; the next restart; nothing of the removal itself waits for one.
        ${For} $R1 0 9
            ${If} ${FileExists} "$INSTDIR\FileSpacerFolder.old$R1.dll"
                Delete /REBOOTOK "$INSTDIR\FileSpacerFolder.old$R1.dll"
            ${EndIf}
        ${Next}
        RMDir /REBOOTOK "$INSTDIR"
        SetRebootFlag false
        ClearErrors
    ${Else}
        RMDir "$INSTDIR"
    ${EndIf}
    Delete "$SMPROGRAMS\FileSpacer.lnk"
    DeleteRegKey SHCTX "${REG_UNINST_KEY}"
    DeleteRegKey SHCTX "${REG_APPPATH_KEY}"
    DeleteRegKey SHCTX "Software\Classes\CLSID\${EXECUTE_GUID}"
    !insertmacro REMOVE_VERBS
    DeleteRegValue SHCTX "Software\FileSpacer" "InstallMode"
    DeleteRegValue SHCTX "Software\FileSpacer" "Install_Dir"
    DeleteRegKey /ifempty SHCTX "Software\FileSpacer"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
    ${If} $documentationCleanupFailed == 1
        MessageBox MB_OK|MB_ICONEXCLAMATION $(WARNING_UNINSTALL_DOCUMENTATION) /SD IDOK
    ${EndIf}
    Goto uninstall_done
uninstall_failed:
    MessageBox MB_OK|MB_ICONSTOP $(ERROR_UNINSTALL) /SD IDOK
    SetErrorLevel 2
    Abort
uninstall_done:
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecBase} $(DESC_BASE)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecStart} $(DESC_START)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecContext} $(DESC_CONTEXT)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDefault} $(DESC_DEFAULT)
!insertmacro MUI_FUNCTION_DESCRIPTION_END
