#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propidl.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdint>
namespace ra {
using W=std::wstring;
inline W exe_dir(){wchar_t p[32768]{};GetModuleFileNameW(nullptr,p,32768);W s=p;return s.substr(0,s.find_last_of(L'\\'));}
inline W state_dir(){wchar_t p[MAX_PATH]{};if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,p)))return {}; W s=W(p)+L"\\RemoteAudio";CreateDirectoryW(s.c_str(),nullptr);return s;}
inline bool exists(const W&p){return GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES;}
inline W role(){wchar_t s[64]{};DWORD n=sizeof(s);if(RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\RemoteAudio",L"Role",RRF_RT_REG_SZ|RRF_SUBKEY_WOW6464KEY,nullptr,s,&n)==ERROR_SUCCESS)return s;return L"both";}
inline bool host_role(){return role()!=L"receiver";}
inline bool receiver_role(){return role()!=L"host";}
inline W ini(const wchar_t*name){return state_dir()+L"\\"+name+L".ini";}
inline W read(const wchar_t*section,const wchar_t*key,const wchar_t*def=L""){wchar_t b[1024]{};auto f=ini(section);GetPrivateProfileStringW(section,key,def,b,1024,f.c_str());return b;}
inline bool write(const wchar_t*section,const wchar_t*key,const W&v){auto f=ini(section);if(!exists(f)){FILE*p=_wfopen(f.c_str(),L"wb");if(!p)return false;const unsigned char bom[]={0xff,0xfe};fwrite(bom,1,2,p);fclose(p);}return WritePrivateProfileStringW(section,key,v.c_str(),f.c_str())!=FALSE;}
inline bool clean(const W&s){return s.find_first_of(L"\"\r\n")==W::npos;}
inline bool valid_host(const W&s){return !s.empty()&&s[0]!=L'-'&&s.size()<254&&s.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")==W::npos;}
inline bool valid_bind(const W&s){return s.empty()||(s.size()<16&&s.find_first_not_of(L"0123456789.")==W::npos);}
inline W quote(const W&s){W o=L"\"";size_t slashes=0;for(auto c:s){if(c==L'\\'){++slashes;continue;}if(c==L'"')o.append(slashes*2+1,L'\\');else o.append(slashes,L'\\');slashes=0;o+=c;}o.append(slashes*2,L'\\');return o+L"\"";}
inline HANDLE launch(const wchar_t*exe,const std::vector<W>&args,bool hidden=true){auto dir=exe_dir(),path=dir+L"\\"+exe;W cmd=quote(path);for(auto&a:args)cmd+=L" "+quote(a);STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=hidden?SW_HIDE:SW_SHOWNORMAL;PROCESS_INFORMATION pi{};if(!CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,FALSE,hidden?CREATE_NO_WINDOW:0,nullptr,dir.c_str(),&si,&pi))return nullptr;CloseHandle(pi.hThread);return pi.hProcess;}
inline bool spawn(const wchar_t*exe,const std::vector<W>&args){auto h=launch(exe,args);if(!h)return false;CloseHandle(h);return true;}
inline void stop(const wchar_t*exe){auto path=exe_dir()+L"\\"+exe;DWORD session=0;ProcessIdToSessionId(GetCurrentProcessId(),&session);HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return;PROCESSENTRY32W pe{};pe.dwSize=sizeof(pe);if(Process32FirstW(snap,&pe)){do{DWORD sid=0;if(_wcsicmp(pe.szExeFile,exe)||!ProcessIdToSessionId(pe.th32ProcessID,&sid)||sid!=session)continue;HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_TERMINATE|SYNCHRONIZE,FALSE,pe.th32ProcessID);if(!h)continue;wchar_t p[32768]{};DWORD n=32768;if(QueryFullProcessImageNameW(h,0,p,&n)&&!_wcsicmp(p,path.c_str())){TerminateProcess(h,0);WaitForSingleObject(h,2000);}CloseHandle(h);}while(Process32NextW(snap,&pe));}CloseHandle(snap);}
inline void stop_receiver(bool mic=false){HWND tray=FindWindowW(mic?L"RemoteAudioMicTray":L"RemoteAudioTray",nullptr);if(tray){DWORD pid=0;GetWindowThreadProcessId(tray,&pid);auto h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_TERMINATE|SYNCHRONIZE,FALSE,pid);if(h){wchar_t p[32768]{};DWORD n=32768;if(QueryFullProcessImageNameW(h,0,p,&n)&&!_wcsicmp(p,(exe_dir()+L"\\LANAudio.exe").c_str())){PostMessageW(tray,WM_CLOSE,0,0);if(WaitForSingleObject(h,2500)==WAIT_TIMEOUT)TerminateProcess(h,0);}CloseHandle(h);}}}
inline W pid_file(bool mic){return state_dir()+(mic?L"\\mic-host.pid":L"\\host.pid");}
inline void stop_host(bool mic=false){auto f=pid_file(mic);FILE*p=_wfopen(f.c_str(),L"r");if(!p)return;unsigned long pid=0;unsigned long long stamp=0;int got=fwscanf(p,L"%lu %llu",&pid,&stamp);fclose(p);if(got==2&&pid){DWORD sid=0,session=0;ProcessIdToSessionId(GetCurrentProcessId(),&session);if(ProcessIdToSessionId(pid,&sid)&&sid==session){auto h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_TERMINATE|SYNCHRONIZE,FALSE,pid);if(h){wchar_t path[32768]{};DWORD n=32768;FILETIME c{},e{},k{},u{};if(GetProcessTimes(h,&c,&e,&k,&u)&&((uint64_t(c.dwHighDateTime)<<32)|c.dwLowDateTime)==stamp&&QueryFullProcessImageNameW(h,0,path,&n)&&!_wcsicmp(path,(exe_dir()+L"\\ra-sender.exe").c_str())){TerminateProcess(h,0);WaitForSingleObject(h,2000);}CloseHandle(h);}}}DeleteFileW(f.c_str());}
inline bool startup(const wchar_t*name,const wchar_t*exe,const wchar_t*args,bool enabled){wchar_t dir[MAX_PATH]{};if(FAILED(SHGetFolderPathW(nullptr,CSIDL_STARTUP|CSIDL_FLAG_CREATE,nullptr,SHGFP_TYPE_CURRENT,dir)))return false;W path=W(dir)+L"\\"+name+L".lnk";if(!enabled){DeleteFileW(path.c_str());return true;}IShellLinkW*link=nullptr;auto hr=CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_IShellLinkW,(void**)&link);if(FAILED(hr))return false;W exePath=exe_dir()+L"\\"+exe;link->SetPath(exePath.c_str());link->SetArguments(args);link->SetIconLocation(exePath.c_str(),0);link->SetWorkingDirectory(exe_dir().c_str());IPersistFile*p=nullptr;hr=link->QueryInterface(IID_IPersistFile,(void**)&p);if(SUCCEEDED(hr)){hr=p->Save(path.c_str(),TRUE);p->Release();}link->Release();return SUCCEEDED(hr);}
inline const wchar_t* host_section(bool mic){return mic?L"mic-host":L"host";}
inline const wchar_t* receiver_section(bool mic){return mic?L"mic-receiver":L"receiver";}
inline bool host_ready(bool mic=false){auto sec=host_section(mic);return read(sec,L"ready")==L"1"&&(!mic||(!read(sec,L"input").empty()&&read(sec,L"capturePermission")==L"1"));}
inline bool receiver_ready(bool mic=false){auto sec=receiver_section(mic);return read(sec,L"ready",L"1")==L"1"&&valid_host(read(sec,L"host"))&&(!mic||!read(sec,L"device").empty());}
inline W pairing_dir(bool host,bool mic){return state_dir()+(host?(mic?L"\\pairing-mic-host":L"\\pairing-host"):(mic?L"\\pairing-mic-client":L"\\pairing-client"));}
inline bool launch_host(bool pair,bool mic=false){if(!host_role()||!host_ready(mic))return false;auto sec=host_section(mic);auto dev=read(sec,L"device"),input=read(sec,L"input"),bind=read(sec,L"bind");if(!clean(dev)||!clean(input)||!valid_bind(bind)||(!input.empty()&&read(sec,L"capturePermission")!=L"1"))return false;auto pairing=pairing_dir(true,mic);CreateDirectoryW(pairing.c_str(),nullptr);std::vector<W>a={L"--port",mic?L"47900":L"47899",L"--config",pairing,L"--log",state_dir()+(mic?L"\\mic-sender.log":L"\\sender.log")};if(!dev.empty())a.insert(a.end(),{L"--device",dev});if(!input.empty())a.insert(a.end(),{L"--input",input});if(!bind.empty())a.insert(a.end(),{L"--bind",bind});if(!mic&&read(sec,L"followVolume")==L"1")a.push_back(L"--follow-volume");if(pair)a.push_back(L"--pair");stop_host(mic);auto h=launch(L"ra-sender.exe",a);if(!h)return false;FILETIME c{},e{},k{},u{};FILE*p=_wfopen(pid_file(mic).c_str(),L"w");if(p&&GetProcessTimes(h,&c,&e,&k,&u)){fwprintf(p,L"%lu %llu",GetProcessId(h),(unsigned long long)((uint64_t(c.dwHighDateTime)<<32)|c.dwLowDateTime));fclose(p);CloseHandle(h);return true;}if(p)fclose(p);TerminateProcess(h,1);CloseHandle(h);return false;}
inline bool launch_receiver(bool mic=false){if(!receiver_role()||!receiver_ready(mic))return false;stop_receiver(mic);return spawn(L"LANAudio.exe",mic?std::vector<W>{L"--mic"}:std::vector<W>{});}
inline void sync_startup(bool launchApps){bool h=host_role()&&(host_ready()||host_ready(true)),r=receiver_role()&&receiver_ready(),m=receiver_role()&&receiver_ready(true);startup(L"RemoteAudio Host",L"RemoteAudioSettings.exe",L"--host-repair",h);startup(L"RemoteAudio Receiver",L"LANAudio.exe",L"",r);startup(L"RemoteAudio Microphone",L"LANAudio.exe",L"--mic",m);for(bool mic:{false,true}){if(!host_role()||!host_ready(mic))stop_host(mic);else if(launchApps)launch_host(false,mic);if(!receiver_role()||!receiver_ready(mic))stop_receiver(mic);else if(launchApps)launch_receiver(mic);}}
inline std::vector<W> devices(EDataFlow flow){std::vector<W> a;IMMDeviceEnumerator*e=nullptr;if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&e)))return a;IMMDeviceCollection*c=nullptr;if(SUCCEEDED(e->EnumAudioEndpoints(flow,DEVICE_STATE_ACTIVE,&c))&&c){UINT n=0;c->GetCount(&n);for(UINT i=0;i<n;i++){IMMDevice*d=nullptr;if(FAILED(c->Item(i,&d)))continue;IPropertyStore*p=nullptr;if(SUCCEEDED(d->OpenPropertyStore(STGM_READ,&p))){PROPVARIANT v;PropVariantInit(&v);if(SUCCEEDED(p->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR&&v.pwszVal)a.emplace_back(v.pwszVal);PropVariantClear(&v);p->Release();}d->Release();}c->Release();}e->Release();return a;}
}
