Name "RemoteAudio"
OutFile "..\build\RemoteAudio-Setup.exe"
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES64\RemoteAudio"
Page components
Page instfiles
Section "Programs (receiver and sender)"
  SectionIn RO
  SetOutPath "$INSTDIR"
  File /r "..\build\package\*.*"
SectionEnd
Section /o "Sender setup (virtual audio driver + firewall)"
  nsExec::ExecToLog '"$WINDIR\sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$INSTDIR\setup.ps1" -Role sender'
  Pop $0
  StrCmp $0 "0" +2
  MessageBox MB_OK "Sender setup failed. See the log."
SectionEnd
