Name "RemoteAudio"
OutFile "..\build\RemoteAudio-Setup.exe"
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES64\RemoteAudio"
Page instfiles
Section
  SetOutPath "$INSTDIR"
  File /r "..\build\package\*.*"
  nsExec::ExecToLog '"$WINDIR\sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$INSTDIR\setup.ps1"'
  Pop $0
  StrCmp $0 "0" done
  SetErrorLevel 2
  MessageBox MB_OK "Setup failed. See the log." /SD IDOK
  done:
SectionEnd
