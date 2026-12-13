; Установщик OrcaAudit для Windows x64.
; Собирается NSIS 3: makensis OrcaAudit.nsi
; Программа — один самодостаточный exe, поэтому установщик кладёт только его.
;
; Переопределяемые параметры (передаются как /DИМЯ=значение):
;   BIN      путь к собранному OrcaAudit.exe (по умолчанию ..\bin\OrcaAudit.exe)
;   OUTFILE  путь к готовому установщику

Unicode true
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"

!define APP_NAME        "OrcaAudit"
!define APP_VERSION     "1.0.0"
!define APP_PUBLISHER   "OrcaAudit Project"
!define APP_EXE         "OrcaAudit.exe"
!define APP_REGKEY      "Software\OrcaAudit"
!define UNINST_KEY      "Software\Microsoft\Windows\CurrentVersion\Uninstall\OrcaAudit"

!ifndef BIN
  !define BIN "..\bin\OrcaAudit.exe"
!endif
!ifndef OUTFILE
  !define OUTFILE "..\dist\OrcaAudit-Setup-${APP_VERSION}.exe"
!endif

Name "${APP_NAME} ${APP_VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${APP_NAME}"
InstallDirRegKey HKLM "${APP_REGKEY}" "InstallDir"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "${APP_NAME} ${APP_VERSION}"
XPStyle on

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1049 "ProductName"     "${APP_NAME}"
VIAddVersionKey /LANG=1049 "FileDescription" "Установщик ${APP_NAME}"
VIAddVersionKey /LANG=1049 "FileVersion"     "${APP_VERSION}"
VIAddVersionKey /LANG=1049 "ProductVersion"  "${APP_VERSION}"
VIAddVersionKey /LANG=1049 "CompanyName"     "${APP_PUBLISHER}"
VIAddVersionKey /LANG=1049 "LegalCopyright"  "${APP_PUBLISHER}"

!define MUI_ICON   "..\resources\app.ico"
!define MUI_UNICON "..\resources\app.ico"
!define MUI_ABORTWARNING

; --- Страницы ---
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "English"

; --- Тексты ---
LangString STR_DESC        ${LANG_RUSSIAN} "Инструмент проверки сетей и веб-приложений"
LangString STR_DESC        ${LANG_ENGLISH} "Network and web application security audit tool"
LangString STR_SMDESC      ${LANG_RUSSIAN} "Запуск OrcaAudit"
LangString STR_SMDESC      ${LANG_ENGLISH} "Launch OrcaAudit"
LangString STR_RUN         ${LANG_RUSSIAN} "Запустить OrcaAudit"
LangString STR_RUN         ${LANG_ENGLISH} "Run OrcaAudit"
LangString STR_SEC_APP     ${LANG_RUSSIAN} "Программа"
LangString STR_SEC_APP     ${LANG_ENGLISH} "Application"
LangString STR_SEC_DESKTOP ${LANG_RUSSIAN} "Ярлык на рабочем столе"
LangString STR_SEC_DESKTOP ${LANG_ENGLISH} "Desktop shortcut"
LangString STR_ASK_DATA    ${LANG_RUSSIAN} "Удалить также историю проверок, настройки и журналы OrcaAudit?$\r$\n$\r$\nОни хранятся в папке профиля пользователя и не мешают системе.$\r$\nНажмите «Да», чтобы удалить их, или «Нет», чтобы оставить."
LangString STR_ASK_DATA    ${LANG_ENGLISH} "Also delete OrcaAudit scan history, settings and logs?$\r$\n$\r$\nThey are stored in the user profile folder and do not affect the system.$\r$\nChoose Yes to delete them, or No to keep them."
LangString STR_RUNNING     ${LANG_RUSSIAN} "OrcaAudit сейчас запущен. Закройте программу и повторите установку."
LangString STR_RUNNING     ${LANG_ENGLISH} "OrcaAudit is running. Please close it and run the installer again."
LangString STR_UNINST_SM   ${LANG_RUSSIAN} "Удалить ${APP_NAME}"
LangString STR_UNINST_SM   ${LANG_ENGLISH} "Uninstall ${APP_NAME}"

; --- Установка ---
Section "$(STR_SEC_APP)" SecApp
  SectionIn RO

  ; Не ставим поверх запущенной программы.
  nsExec::ExecToStack 'cmd /C tasklist /FI "IMAGENAME eq ${APP_EXE}" /NH | find /I "${APP_EXE}"'
  Pop $0
  ${If} $0 == 0
    MessageBox MB_ICONSTOP|MB_OK "$(STR_RUNNING)"
    Abort
  ${EndIf}

  SetOutPath "$INSTDIR"
  File "${BIN}"
  File "..\LICENSE"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\${APP_NAME}"
  CreateShortCut "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "" 0 SW_SHOWNORMAL "" "$(STR_SMDESC)"
  CreateShortCut "$SMPROGRAMS\${APP_NAME}\$(STR_UNINST_SM).lnk" "$INSTDIR\Uninstall.exe"

  WriteRegStr HKLM "${APP_REGKEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${APP_REGKEY}" "Version" "${APP_VERSION}"

  WriteRegStr HKLM "${UNINST_KEY}" "DisplayName"     "${APP_NAME}"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayVersion"  "${APP_VERSION}"
  WriteRegStr HKLM "${UNINST_KEY}" "Publisher"       "${APP_PUBLISHER}"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayIcon"     "$INSTDIR\${APP_EXE}"
  WriteRegStr HKLM "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1

  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKLM "${UNINST_KEY}" "EstimatedSize" "$0"
SectionEnd

Section /o "$(STR_SEC_DESKTOP)" SecDesktop
  CreateShortCut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "" 0 SW_SHOWNORMAL "" "$(STR_SMDESC)"
SectionEnd

LangString DESC_SecApp     ${LANG_RUSSIAN} "Сама программа OrcaAudit — один файл, без внешних библиотек."
LangString DESC_SecApp     ${LANG_ENGLISH} "The OrcaAudit program itself — a single file with no external libraries."
LangString DESC_SecDesktop ${LANG_RUSSIAN} "Добавить значок OrcaAudit на рабочий стол."
LangString DESC_SecDesktop ${LANG_ENGLISH} "Add an OrcaAudit icon to the desktop."

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp}     $(DESC_SecApp)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} $(DESC_SecDesktop)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; --- Удаление ---
Section "Uninstall"
  Delete "$DESKTOP\${APP_NAME}.lnk"
  Delete "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk"
  Delete "$SMPROGRAMS\${APP_NAME}\$(STR_UNINST_SM).lnk"
  RMDir  "$SMPROGRAMS\${APP_NAME}"

  ; Журналы программа пишет рядом с exe, поэтому папку убираем целиком.
  RMDir /r "$INSTDIR"

  DeleteRegKey HKLM "${UNINST_KEY}"
  DeleteRegKey HKLM "${APP_REGKEY}"

  ; Личные данные (история проверок, настройки, журналы) — только по согласию.
  ; В тихом режиме ничего не спрашиваем и данные оставляем.
  ${IfNot} ${Silent}
    IfFileExists "$APPDATA\${APP_NAME}\*.*" 0 done
    MessageBox MB_YESNO|MB_ICONQUESTION "$(STR_ASK_DATA)" IDNO done
    RMDir /r "$APPDATA\${APP_NAME}"
  ${EndIf}
  done:
SectionEnd
