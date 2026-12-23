// ra-driver: creates or removes the root-enumerated device for the signed Virtual Audio Driver.
#include <windows.h>
#include <setupapi.h>
#include <newdev.h>
#include <cstdio>
#include <cwchar>
static const wchar_t HWID[]=L"ROOT\\VirtualAudioDriver\0";   // REG_MULTI_SZ
static int fail(const char* what){ printf("%s failed (error 0x%08lx)\n",what,GetLastError()); return 1; }
// Returns true if a device with our hardware ID exists; removes it when asked.
static bool find(bool remove){
  HDEVINFO s=SetupDiGetClassDevsW(nullptr,nullptr,nullptr,DIGCF_ALLCLASSES); if(s==INVALID_HANDLE_VALUE) return false;
  SP_DEVINFO_DATA d{}; d.cbSize=sizeof d; bool hit=false;
  for(DWORD i=0;SetupDiEnumDeviceInfo(s,i,&d);i++){ wchar_t id[512]={0};
    if(SetupDiGetDeviceRegistryPropertyW(s,&d,SPDRP_HARDWAREID,nullptr,(BYTE*)id,sizeof(id)-4,nullptr) && !_wcsicmp(id,HWID)){ hit=true; if(remove) SetupDiCallClassInstaller(DIF_REMOVE,s,&d); } }
  SetupDiDestroyDeviceInfoList(s); return hit;
}
int wmain(int argc,wchar_t** argv){
  if(argc==2&&!wcscmp(argv[1],L"remove")){ puts(find(true)?"Device removed.":"Device not found."); return 0; }
  if(argc!=3||wcscmp(argv[1],L"install")){ puts("ra-driver install <path-to-inf> | remove"); return 1; }
  wchar_t inf[MAX_PATH]; if(!GetFullPathNameW(argv[2],MAX_PATH,inf,nullptr)) return fail("Path");
  if(!find(false)){
    GUID g; wchar_t cls[64]; if(!SetupDiGetINFClassW(inf,&g,cls,64,nullptr)) return fail("Reading INF");
    HDEVINFO s=SetupDiCreateDeviceInfoList(&g,nullptr); SP_DEVINFO_DATA d{}; d.cbSize=sizeof d;
    if(!SetupDiCreateDeviceInfoW(s,cls,&g,nullptr,nullptr,DICD_GENERATE_ID,&d)) return fail("Creating device");
    if(!SetupDiSetDeviceRegistryPropertyW(s,&d,SPDRP_HARDWAREID,(const BYTE*)HWID,sizeof HWID)) return fail("Setting hardware ID");
    if(!SetupDiCallClassInstaller(DIF_REGISTERDEVICE,s,&d)) return fail("Registering device");
    SetupDiDestroyDeviceInfoList(s);
  }
  BOOL reboot=FALSE; if(!UpdateDriverForPlugAndPlayDevicesW(nullptr,HWID,inf,INSTALLFLAG_FORCE,&reboot)) return fail("Installing driver");
  puts(reboot?"Driver installed. Reboot required.":"Driver installed."); return 0;
}
