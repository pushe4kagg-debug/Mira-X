Unicode true
RequestExecutionLevel user
ManifestDPIAware true
SetCompressor /SOLID lzma
CRCCheck force
Name "Mira X"
BrandingText "Mira X  6.4"
!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"
Var StartChoice
Var DeskChoice
Var StartBox
Var DeskBox
!include "WordFunc.nsh"
!include "FileFunc.nsh"
Var AutoUpdate
Var ProgramFile
Var Previous
Var PriorVersion
Var Upgrade
Var TitleText
Var WelcomeText
Var FinishTitle
Var Stage
!ifdef TEST_MODE
  OutFile "MiraX-TestSetup.exe"
  !define ARP "Software\MiraTest01A2951D906072A0\Remove"
  !define RUNKEY "Software\MiraTest01A2951D906072A0\Run"
  !define SHORTCUT "$INSTDIR\Mira-Check.lnk"
  !define DESK "$INSTDIR\Mira-Desktop.lnk"
  InstallDir "$EXEDIR\test-install"
!else
  OutFile "MiraX-Setup.exe"
  !define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\MiraCrosshair"
  !define RUNKEY "Software\Microsoft\Windows\CurrentVersion\Run"
  !define SHORTCUT "$SMPROGRAMS\Mira X — прицел.lnk"
  !define OLDSHORTCUT "$SMPROGRAMS\Mira — прицел.lnk"
  !define DESK "$DESKTOP\Mira X — прицел.lnk"
  !define OLDDESK "$DESKTOP\Mira — прицел.lnk"
  InstallDir "$LOCALAPPDATA\Programs\MiraCrosshair"
!endif
VIProductVersion "6.4.0.0"
VIAddVersionKey "ProductName" "Mira X"
VIAddVersionKey "ProductVersion" "6.4"
VIAddVersionKey "FileVersion" "6.4.0.0"
VIAddVersionKey "FileDescription" "Mira X — установка прицела для Windows"
VIAddVersionKey "LegalCopyright" "Mira X"
!define MUI_ICON "mira.ico"
!define MUI_UNICON "mira.ico"
!define MUI_WELCOMEPAGE_TITLE "$TitleText"
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW welcomeShow
!define MUI_WELCOMEPAGE_TITLE_3LINES
!insertmacro MUI_PAGE_WELCOME
!define MUI_DIRECTORYPAGE_TEXT_TOP "Оставьте предложенный путь или нажмите «Обзор», чтобы выбрать другую папку с правом записи. Для обновления выберите папку предыдущей версии."
!define MUI_PAGE_CUSTOMFUNCTION_PRE skipOnUpgrade
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE validateDir
!insertmacro MUI_PAGE_DIRECTORY
Page custom shortcuts readChoices
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$FinishTitle"
!define MUI_FINISHPAGE_TEXT "После закрытия окна Mira X остаётся в трее. Нажмите на значок, чтобы вернуть настройки.$\r$\n$\r$\nАвтозапуск можно включить в разделе «Настройки»."
!define MUI_FINISHPAGE_RUN "$INSTDIR\$ProgramFile"
!define MUI_FINISHPAGE_RUN_TEXT "Открыть Mira X"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\Mira.txt"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Прочитать инструкцию"
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "Russian"

Function welcomeShow
    ${If} $Upgrade == 1
        GetDlgItem $0 $HWNDPARENT 1
        SendMessage $0 0x000C 0 "STR:Обновить"
    ${EndIf}
FunctionEnd

Function skipOnUpgrade
    ${If} $Upgrade == 1
        Abort
    ${EndIf}
FunctionEnd

Function validateDir
    StrLen $1 $INSTDIR
    ${If} $1 > 220
        MessageBox MB_OK|MB_ICONEXCLAMATION "Укажите более короткий путь к папке." /SD IDOK
        Abort
    ${EndIf}
    ${If} $INSTDIR != $Previous
        IfFileExists "$INSTDIR\$ProgramFile" taken
        IfFileExists "$INSTDIR\Uninstall.exe" taken
        IfFileExists "$INSTDIR\Mira.txt" taken
    ${EndIf}
    Return
    taken:
    MessageBox MB_OK|MB_ICONEXCLAMATION "В папке уже есть файлы с совпадающими именами. Выберите отдельную папку для Mira X." /SD IDOK
    Abort
FunctionEnd

Function shortcuts
    Call skipOnUpgrade
    !insertmacro MUI_HEADER_TEXT "Ярлыки Mira X" "Выберите, откуда будет удобно открывать программу."
    nsDialogs::Create 1018
    Pop $0
    ${If} $0 == error
        Abort
    ${EndIf}
    ${NSD_CreateLabel} 0 6u 100% 25u "Если не выбирать ярлыки, Mira X можно будет открыть через MiraX.exe в папке установки."
    Pop $0
    ${NSD_CreateCheckbox} 8u 40u 95% 16u "Создать ярлык в меню «Пуск»"
    Pop $StartBox
    ${NSD_SetState} $StartBox $StartChoice
    ${NSD_CreateCheckbox} 8u 64u 95% 16u "Создать ярлык на рабочем столе"
    Pop $DeskBox
    ${NSD_SetState} $DeskBox $DeskChoice
    ${NSD_CreateLabel} 0 96u 100% 36u "Папка установки$\r$\n$INSTDIR"
    Pop $0
    nsDialogs::Show
FunctionEnd

Function readChoices
    ${NSD_GetState} $StartBox $StartChoice
    ${NSD_GetState} $DeskBox $DeskChoice
FunctionEnd

!macro CheckRunning
    !ifndef TEST_MODE
    FindWindow $0 "MiraSettings_v1" ""
    ${If} $0 != 0
        MessageBox MB_OK|MB_ICONEXCLAMATION "Сначала закройте Mira X через значок в трее → «Выход», затем повторите попытку." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}
    !endif
!macroend

Function .onInit
    ${IfNot} ${RunningX64}
    ${OrIfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP "Для Mira X нужна 64-разрядная Windows 10 или 11." /SD IDOK
        SetErrorLevel 1
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext current
    StrCpy $ProgramFile "MiraX.exe"
    StrCpy $Upgrade 0
    StrCpy $AutoUpdate 0
    ${GetParameters} $R0
    ${If} $R0 == "/S /MIRAUPDATE"
        StrCpy $AutoUpdate 1
        SetSilent silent
    ${EndIf}
    StrCpy $TitleText "Установка Mira X 6.4"
    StrCpy $WelcomeText "Mira X показывает настраиваемый прицел в выбранных играх.$\r$\n$\r$\nВы сможете выбрать папку установки и нужные ярлыки. Для нового пользователя кнопки не назначены.$\r$\n$\r$\nВ разделе «Игры» добавьте файл EXE игры."
    StrCpy $FinishTitle "Mira X установлена"
    StrCpy $StartChoice 0
    StrCpy $DeskChoice 0
    ReadRegStr $Previous HKCU "${ARP}" "InstallLocation"
    ; Keep the existing executable name when updating so pinned links and startup survive.
    ${If} $Previous != ""
        ReadRegStr $1 HKCU "${ARP}" "DisplayIcon"
        ${If} $1 == "$Previous\Mira.exe"
        ${OrIfNot} ${FileExists} "$Previous\MiraX.exe"
            ${If} ${FileExists} "$Previous\Mira.exe"
                StrCpy $ProgramFile "Mira.exe"
            ${EndIf}
        ${EndIf}
    ${EndIf}
    ${If} $Previous != ""
    ${AndIf} ${FileExists} "$Previous\$ProgramFile"
        StrCpy $Upgrade 1
        StrCpy $INSTDIR "$Previous"
        ReadRegStr $PriorVersion HKCU "${ARP}" "DisplayVersion"
        ${VersionCompare} "$PriorVersion" "6.4" $3
        ${If} $3 == 1
            MessageBox MB_OK|MB_ICONEXCLAMATION "У вас установлена более новая версия Mira X." /SD IDOK
            SetErrorLevel 4
            Abort
        ${EndIf}
        ReadRegDWORD $StartChoice HKCU "${ARP}" "StartLink"
        IfErrors 0 +2
        StrCpy $StartChoice 1
        ReadRegDWORD $DeskChoice HKCU "${ARP}" "DesktopLink"
        IfErrors 0 +2
        StrCpy $DeskChoice 0
        StrCpy $TitleText "Обновление до Mira X 6.4"
        StrCpy $WelcomeText "Обнаружена Mira $PriorVersion.$\r$\n$\r$\nПрограмма обновится в текущей папке. Ваши рисунки, профили игр, кнопки, ярлыки и автозапуск сохранятся.$\r$\n$\r$\nЕсли программа открыта, установщик автоматически закроет её перед заменой файлов.$\r$\n$\r$\n$INSTDIR"
        StrCpy $FinishTitle "Mira X обновлена"
    ${EndIf}
    ${If} $AutoUpdate == 1
        ${If} $Upgrade != 1
        ${OrIf} $3 != 2
            SetErrorLevel 5
            Abort
        ${EndIf}
    ${EndIf}
    !ifdef TEST_MODE
        !ifdef CHECK_START
            StrCpy $StartChoice 1
        !endif
        !ifdef CHECK_DESK
            StrCpy $DeskChoice 1
        !endif
    !endif
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext current
    StrCpy $ProgramFile "MiraX.exe"
    ReadRegStr $0 HKCU "${ARP}" "DisplayIcon"
    ${If} $0 == "$INSTDIR\Mira.exe"
        StrCpy $ProgramFile "Mira.exe"
    ${EndIf}
    !insertmacro CheckRunning
FunctionEnd

!ifdef TEST_MODE
    !define MIRACLASS "MiraAutoClose_QA5"
!else
    !define MIRACLASS "MiraSettings_v1"
!endif

Function closeForUpdate
    ${If} $Upgrade != 1
        Return
    ${EndIf}
    retryClose:
    FindWindow $0 "${MIRACLASS}" ""
    ${If} $0 == 0
        Return
    ${EndIf}
    System::Call 'user32::GetWindowThreadProcessId(p r0, *i .r1) i .r2'
    IntCmp $2 0 closeError
    System::Call 'kernel32::OpenProcess(i 0x101000, i 0, i r1) p .r3'
    StrCmp $3 0 closeError
    System::Call 'kernel32::QueryFullProcessImageNameW(p r3, i 0, w .r4, *i ${NSIS_MAX_STRLEN}) i .r5'
    StrCmp $5 0 failedQuery
    StrCmp $4 "$INSTDIR\$ProgramFile" 0 differentPath
    ; The tray Exit command saves current settings. WM_CLOSE only hides the window.
    SendMessage $0 0x0111 3 0 /TIMEOUT=4000
    System::Call 'kernel32::WaitForSingleObject(p r3, i 6000) i .r6'
    System::Call 'kernel32::CloseHandle(p r3)'
    StrCmp $6 0 doneClose closeError
    differentPath:
    System::Call 'kernel32::CloseHandle(p r3)'
    Return
    failedQuery:
    System::Call 'kernel32::CloseHandle(p r3)'
    closeError:
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "Mira X не удалось закрыть автоматически. Проверьте, сохранились ли настройки, выберите «Выход» в трее и повторите попытку." /SD IDCANCEL IDRETRY retryClose
    SetErrorLevel 2
    Abort
    doneClose:
FunctionEnd

Section "Mira X"
    Call validateDir
    Call closeForUpdate
    SetOutPath "$INSTDIR"
    ClearErrors
    GetTempFileName $Stage "$INSTDIR"
    IfErrors failed
    SetOverwrite on
    File "/oname=$Stage" "MiraX.exe"
    IfErrors failed
    System::Call 'kernel32::MoveFileExW(w "$Stage", w "$INSTDIR\$ProgramFile", i 9) i .r4'
    ${If} $4 == 0
        Delete "$Stage"
        Goto failed
    ${EndIf}
    File "/oname=Mira.txt" "MiraX.txt"
    ClearErrors
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    IfErrors failed
    ${If} $Upgrade == 0
    ${If} $StartChoice == 1
        CreateShortcut "${SHORTCUT}" "$INSTDIR\$ProgramFile" "" "$INSTDIR\$ProgramFile" 0
        IfErrors failed
    ${EndIf}
    ${If} $DeskChoice == 1
        CreateShortcut "${DESK}" "$INSTDIR\$ProgramFile" "" "$INSTDIR\$ProgramFile" 0
        IfErrors failed
    ${EndIf}
    ${EndIf}
    ClearErrors
    !ifndef TEST_MODE
    ${If} $Upgrade == 1
    ${AndIf} $ProgramFile == "Mira.exe"
        ${If} $StartChoice == 1
        ${AndIf} ${FileExists} "${OLDSHORTCUT}"
        ${AndIfNot} ${FileExists} "${SHORTCUT}"
            Rename "${OLDSHORTCUT}" "${SHORTCUT}"
        ${EndIf}
        ${If} $DeskChoice == 1
        ${AndIf} ${FileExists} "${OLDDESK}"
        ${AndIfNot} ${FileExists} "${DESK}"
            Rename "${OLDDESK}" "${DESK}"
        ${EndIf}
    ${EndIf}
    !endif
    ClearErrors
    WriteRegDWORD HKCU "${ARP}" "StartLink" $StartChoice
    WriteRegDWORD HKCU "${ARP}" "DesktopLink" $DeskChoice
    WriteRegStr HKCU "${ARP}" "DisplayName" "Mira X"
    WriteRegStr HKCU "${ARP}" "DisplayVersion" "6.4"
    WriteRegStr HKCU "${ARP}" "DisplayIcon" "$INSTDIR\$ProgramFile"
    WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "${ARP}" "NoModify" 1
    WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
    IfErrors failed
    Goto done
    failed:
    MessageBox MB_ICONSTOP|MB_OK "Не удалось завершить установку. Проверьте доступ к папке $INSTDIR." /SD IDOK
    SetErrorLevel 3
    Abort
    done:
SectionEnd

Function .onInstSuccess
    ${If} $AutoUpdate == 1
        !ifdef TEST_MODE
            FileOpen $1 "$INSTDIR\restart.ok" w
            FileClose $1
        !else
            Exec '"$INSTDIR\$ProgramFile" --updated $EXEFILE'
        !endif
    ${EndIf}
FunctionEnd

Section "Uninstall"
    ReadRegStr $0 HKCU "${RUNKEY}" "MiraCrosshair"
    ${If} $0 == '"$INSTDIR\$ProgramFile" --tray'
        DeleteRegValue HKCU "${RUNKEY}" "MiraCrosshair"
    ${EndIf}
    Delete "$INSTDIR\$ProgramFile"
    Delete "$INSTDIR\Mira.txt"
    ReadRegStr $0 HKCU "${ARP}" "InstallLocation"
    ${If} $0 == $INSTDIR
        ReadRegDWORD $0 HKCU "${ARP}" "StartLink"
        ${If} $0 == 1
            Delete "${SHORTCUT}"
        ${EndIf}
        ReadRegDWORD $0 HKCU "${ARP}" "DesktopLink"
        ${If} $0 == 1
            Delete "${DESK}"
        ${EndIf}
        DeleteRegKey HKCU "${ARP}"
    ${EndIf}
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
SectionEnd
