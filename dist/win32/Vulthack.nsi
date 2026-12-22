Name "Vulthack"
OutFile "vulthack-a.b.c-eye_win32-d.exe"
InstallDir "$PROGRAMFILES\Vulthack"

;--------------------------------

Page directory
Page instfiles

;--------------------------------

Section ""
  SetOutPath $INSTDIR
  File ..\..\nethack\binary\*
  SetOutPath $INSTDIR\config
  File ..\..\nethack\binary\config\*
  SetOutPath $INSTDIR\graphics
  File ..\..\nethack\binary\graphics\*
  SetOutPath $INSTDIR\tiles
  File ..\..\nethack\binary\tiles\*
  SetOutPath $INSTDIR\manual
  File ..\..\nethack\binary\manual\*
  SetOutPath $INSTDIR\manual\img
  File ..\..\nethack\binary\manual\img\*
  SetOutPath $INSTDIR\sound
  File ..\..\nethack\binary\sound\*
  SetOutPath $INSTDIR\music
  File ..\..\nethack\binary\music\*
  SetOutPath $INSTDIR\fonts
  File ..\..\nethack\binary\fonts\*

  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Vulthack" "DisplayName" "Vulthack"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Vulthack" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Vulthack" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Vulthack" "NoRepair" 1
  WriteUninstaller "uninstall.exe"
SectionEnd

Section "Desktop icon" SecDesktop
  SetOutPath $INSTDIR
  CreateShortcut "$DESKTOP\Vulthack.lnk" "$INSTDIR\Vulthack.exe" "" "$INSTDIR\Vulthack.exe" 0
SectionEnd

Section "Start Menu Shortcuts"
  SetOutPath $INSTDIR
  CreateDirectory "$SMPROGRAMS\Vulthack"
  CreateShortCut "$SMPROGRAMS\Vulthack\Play Vulthack.lnk" "$INSTDIR\Vulthack.exe" "" "$INSTDIR\Vulthack.exe" 0
  CreateShortCut "$SMPROGRAMS\Vulthack\Manual.lnk" "$INSTDIR\manual\index.html" "" "$INSTDIR\manual\index.html" 0
  CreateShortCut "$SMPROGRAMS\Vulthack\Darkarts Studios.lnk" "http://www.darkarts.co.za" "" "http://www.darkarts.co.za" 0
  CreateShortCut "$SMPROGRAMS\Vulthack\Uninstall Vulthack.lnk" "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe" 0
SectionEnd

Section "Uninstall"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Vulthack"
  DeleteRegKey HKLM SOFTWARE\Vulthack
  Delete $INSTDIR\config\*
  Delete $INSTDIR\graphics\*
  Delete $INSTDIR\manual\img\*
  Delete $INSTDIR\manual\*
  Delete $INSTDIR\tiles\*
  Delete $INSTDIR\sound\*
  Delete $INSTDIR\music\*
  Delete $INSTDIR\fonts\*
  Delete $INSTDIR\*
  RMDir "$INSTDIR\config"
  RMDir "$INSTDIR\graphics"
  RMDir "$INSTDIR\manual\img"
  RMDir "$INSTDIR\manual"
  RMDir "$INSTDIR\tiles"
  RMDir "$INSTDIR\sound"
  RMDir "$INSTDIR\music"
  RMDir "$INSTDIR\fonts"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Vulthack\Play Vulthack.lnk"
  Delete "$SMPROGRAMS\Vulthack\Manual.lnk"
  Delete "$SMPROGRAMS\Vulthack\Darkarts Studios.lnk"
  Delete "$SMPROGRAMS\Vulthack\Uninstall Vulthack.lnk"
  RMDir "$SMPROGRAMS\Vulthack"
  Delete "$DESKTOP\Vulthack.lnk"
SectionEnd
