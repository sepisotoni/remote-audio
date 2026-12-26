#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <vector>
#include <algorithm>
static HWND win;
static HANDLE child=nullptr, job=nullptr, pipeRead=nullptr;
static std::wstring folder, configFolder, state=L"Stopped";
static std::string output;
static HICON icon;
static bool mic=false; static UINT taskbarCreated; static unsigned retries=0; static bool retryEnabled=true;
static constexpr UINT TRAY=WM_APP+1, SHOW=WM_APP+2;
enum { START=11, STOP, RECONNECT, MIXER, SETTINGS, EXIT };
static NOTIFYICONDATAW nid(){ NOTIFYICONDATAW n{}; n.cbSize=sizeof(n); n.hWnd=win; n.uID=1; return n; }
static bool setIcon(bool add=false){ auto n=nid(); n.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP; n.uCallbackMessage=TRAY; n.hIcon=icon; std::wstring s=std::wstring(mic?L"LAN Microphone - ":L"LAN Audio - ")+state; std::wcsncpy(n.szTip,s.c_str(),sizeof(n.szTip)/sizeof(wchar_t)-1); return Shell_NotifyIconW(add?NIM_ADD:NIM_MODIFY,&n)!=FALSE; }
static void log(const std::wstring& s){FILE* f=_wfopen((configFolder+(mic?L"\\mic-tray-status.log":L"\\tray-status.log")).c_str(),L"a, ccs=UTF-8");if(f){fwprintf(f,L"%ls\n",s.c_str());fclose(f);}}
static void status(const wchar_t* s){state=s;setIcon();log(state);}
static void notify(const std::wstring& s){log(s);auto n=nid();n.uFlags=NIF_INFO;n.dwInfoFlags=NIIF_INFO;std::wcsncpy(n.szInfoTitle,mic?L"LAN Microphone":L"LAN Audio",sizeof(n.szInfoTitle)/sizeof(wchar_t)-1);std::wcsncpy(n.szInfo,s.c_str(),sizeof(n.szInfo)/sizeof(wchar_t)-1);Shell_NotifyIconW(NIM_MODIFY,&n);}
static void closeHandles(){if(child){CloseHandle(child);child=nullptr;}if(job){CloseHandle(job);job=nullptr;}if(pipeRead){CloseHandle(pipeRead);pipeRead=nullptr;}KillTimer(win,1);}
static void stop(){if(child){TerminateProcess(child,0);WaitForSingleObject(child,2000);}closeHandles();status(L"Stopped");}
static void readPipe(){if(!pipeRead)return;DWORD avail=0,got=0;char buf[1024];while(PeekNamedPipe(pipeRead,nullptr,0,nullptr,&avail,nullptr)&&avail){if(!ReadFile(pipeRead,buf,(std::min)(avail,(DWORD)sizeof buf),&got,nullptr)||!got)break;output.append(buf,got);if(output.find("Connected. Ctrl+C")!=std::string::npos && state==L"Connecting")status(L"Connected; waiting for audio");if(output.find("Audio packet stream active.")!=std::string::npos && state!=L"Receiving PCM"){status(L"Receiving PCM");retries=0;}if(output.size()>8192)output.erase(0,output.size()-4096);}}
static std::wstring failure(){if(output.find("No local playback endpoint")!=std::string::npos || output.find("Playback endpoint changed")!=std::string::npos)return L"No local audio output. Check Windows/RDP audio routing.";if(output.find("Cannot connect")!=std::string::npos)return L"Server unavailable. Right-click the icon to reconnect.";if(output.find("Pairing")!=std::string::npos || output.find("pairing")!=std::string::npos)return L"Pairing needs attention. Check the existing LAN Audio configuration.";if(output.find("Playback device lost")!=std::string::npos)return L"Output device disconnected. Reconnect from the tray.";return L"Audio stopped. Right-click the tray icon to reconnect.";}
static void start(){if(child)return;output.clear();status(L"Connecting");
  std::wstring exe=folder+L"\\ra-receiver.exe";
    std::wstring cfg=configFolder+(mic?L"\\pairing-mic-client":L"\\pairing-client");SetEnvironmentVariableW(L"RA_CONFIG",cfg.c_str());
  std::wstring ini=configFolder+(mic?L"\\mic-receiver.ini":L"\\receiver.ini");const wchar_t* section=mic?L"mic-receiver":L"receiver";
  wchar_t address[256]{},device[512]{};
  GetPrivateProfileStringW(section,L"host",L"",address,256,ini.c_str());
  GetPrivateProfileStringW(section,L"device",L"",device,512,ini.c_str());
  unsigned port=mic?47900:47899;unsigned ready=GetPrivateProfileIntW(section,L"ready",mic?0:1,ini.c_str());
  std::wstring host=address, dev=device;std::wstring low=dev;std::transform(low.begin(),low.end(),low.begin(),[](wchar_t c){return towlower(c);});bool micUnsafe=mic&&low.find(L"virtual")==std::wstring::npos&&low.find(L"cable")==std::wstring::npos&&!GetPrivateProfileIntW(section,L"feedbackConsent",0,ini.c_str());
  if(micUnsafe||!ready||(mic&&dev.empty())||host.empty()||host.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=std::wstring::npos||host[0]==L'-'||port<1||port>65535||dev.find_first_of(L"\"\r\n")!=std::wstring::npos){
    status(L"Configure receiver");notify(L"Open RemoteAudio Settings from the Start menu.");return;
  }
  SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE}; HANDLE wr=nullptr;
  if(!CreatePipe(&pipeRead,&wr,&sa,0)){status(L"Error");notify(L"Unable to open receiver output.");return;}
  SetHandleInformation(pipeRead,HANDLE_FLAG_INHERIT,0);
  HANDLE in=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
  STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;si.hStdInput=in;si.hStdOutput=wr;si.hStdError=wr;
  PROCESS_INFORMATION pi{};
    std::wstring cmd=L"\""+exe+L"\" "+host+L" --port "+std::to_wstring(port)+L" --quality high --buffer 80 --safe-local";
  if(!dev.empty())cmd+=L" --device \""+dev+L"\"";
  job=CreateJobObjectW(nullptr,nullptr);JOBOBJECT_EXTENDED_LIMIT_INFORMATION j{};j.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  bool configured=job&&SetInformationJobObject(job,JobObjectExtendedLimitInformation,&j,sizeof j);
  BOOL ok=configured&&CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,nullptr,folder.c_str(),&si,&pi);
  if(in!=INVALID_HANDLE_VALUE)CloseHandle(in);CloseHandle(wr);
  if(!ok){log(L"Launch error "+std::to_wstring(GetLastError()));closeHandles();status(L"Error");notify(L"Unable to launch the receiver.");return;}
  child=pi.hProcess;
  if(!AssignProcessToJobObject(job,child)){log(L"Job assignment error "+std::to_wstring(GetLastError()));TerminateProcess(child,1);CloseHandle(pi.hThread);closeHandles();status(L"Error");notify(L"Unable to supervise the receiver.");return;}
  ResumeThread(pi.hThread);CloseHandle(pi.hThread);SetTimer(win,1,250,nullptr);
}
static void menu(){HMENU m=CreatePopupMenu();std::wstring label=std::wstring(mic?L"LAN Microphone: ":L"LAN Audio: ")+state;AppendMenuW(m,MF_STRING|MF_GRAYED,0,label.c_str());AppendMenuW(m,MF_SEPARATOR,0,nullptr);AppendMenuW(m,MF_STRING|(child?MF_GRAYED:0),START,L"Start audio");AppendMenuW(m,MF_STRING|(child?0:MF_GRAYED),STOP,L"Stop audio");AppendMenuW(m,MF_STRING,RECONNECT,L"Reconnect / switch output");AppendMenuW(m,MF_STRING,MIXER,L"Open local volume mixer");AppendMenuW(m,MF_STRING,SETTINGS,L"Settings");AppendMenuW(m,MF_SEPARATOR,0,nullptr);AppendMenuW(m,MF_STRING,EXIT,L"Exit LAN Audio");POINT pt{};GetCursorPos(&pt);SetForegroundWindow(win);UINT id=TrackPopupMenu(m,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr);DestroyMenu(m);PostMessageW(win,WM_NULL,0,0);if(id)PostMessageW(win,WM_COMMAND,id,0);}
static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==taskbarCreated){setIcon(true);return 0;}
 switch(msg){
 case TRAY: if(l==WM_RBUTTONUP||l==WM_LBUTTONUP)menu();return 0;
 case SHOW: if(!child)start();menu();return 0;
 case WM_COMMAND: switch(LOWORD(w)){case START:KillTimer(win,2);retryEnabled=true;retries=0;start();break;case STOP:retryEnabled=false;KillTimer(win,2);stop();break;case RECONNECT:KillTimer(win,2);retryEnabled=true;retries=0;stop();start();break;case MIXER:ShellExecuteW(h,L"open",L"sndvol.exe",nullptr,nullptr,SW_SHOWNORMAL);break;case SETTINGS:ShellExecuteW(h,L"open",(folder+L"\\RemoteAudioSettings.exe").c_str(),nullptr,folder.c_str(),SW_SHOWNORMAL);break;case EXIT:DestroyWindow(h);break;}return 0;
 case WM_TIMER:if(w==2){KillTimer(win,2);if(retryEnabled)start();return 0;}readPipe();if(child&&WaitForSingleObject(child,0)==WAIT_OBJECT_0){readPipe();auto s=failure();log(std::wstring(output.begin(),output.end()));closeHandles();if(retryEnabled&&retries<6){unsigned delay=(std::min)(30u,2u<<retries++); status(L"Retrying");SetTimer(win,2,delay*1000,nullptr);}else{status(L"Stopped");notify(s);}}return 0;
 case WM_QUERYENDSESSION:return TRUE;
 case WM_ENDSESSION:if(w)DestroyWindow(h);return 0;
 case WM_DESTROY:retryEnabled=false;KillTimer(win,2);stop();{auto n=nid();Shell_NotifyIconW(NIM_DELETE,&n);}PostQuitMessage(0);return 0;
 default:return DefWindowProcW(h,msg,w,l);}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 int argc=0;auto args=CommandLineToArgvW(GetCommandLineW(),&argc);mic=argc>1&&!wcscmp(args[1],L"--mic");if(args)LocalFree(args);const wchar_t* cls=mic?L"RemoteAudioMicTray":L"RemoteAudioTray";HANDLE single=CreateMutexW(nullptr,TRUE,mic?L"Local\\RemoteAudio-MicTray-v1":L"Local\\RemoteAudio-Tray-v1");if(!single)return 1;
 if(GetLastError()==ERROR_ALREADY_EXISTS){HWND other=FindWindowW(cls,nullptr);if(other)PostMessageW(other,SHOW,0,0);CloseHandle(single);return 0;}
 wchar_t path[MAX_PATH];GetModuleFileNameW(nullptr,path,MAX_PATH);folder=path;folder.resize(folder.find_last_of(L'\\'));
 wchar_t data[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,data))){CloseHandle(single);return 1;}
 configFolder=std::wstring(data)+L"\\RemoteAudio";CreateDirectoryW(configFolder.c_str(),nullptr);
 icon=(HICON)LoadImageW(inst,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);bool ownedIcon=!!icon;if(!icon)icon=LoadIconW(nullptr,IDI_APPLICATION);
 taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=cls;wc.hIcon=icon;RegisterClassW(&wc);win=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"LAN Audio",WS_POPUP,0,0,0,0,nullptr,nullptr,inst,nullptr);
 if(!win){CloseHandle(single);return 1;}if(!setIcon(true)){MessageBoxW(nullptr,L"Windows notification area is unavailable. LAN Audio was not started.",L"LAN Audio",MB_OK|MB_ICONWARNING);DestroyWindow(win);CloseHandle(single);return 1;}
 start();MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}if(ownedIcon)DestroyIcon(icon);CloseHandle(single);return 0;
}
