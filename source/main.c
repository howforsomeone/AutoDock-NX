#include <switch.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "control.h"

u32 __nx_applet_type=AppletType_None;
u32 __nx_fs_num_sessions=1;
static bool ready;
void __libnx_initheap(void) {
    static u8 heap[0x80000] __attribute__((aligned(16)));
    extern void *fake_heap_start,*fake_heap_end;
    fake_heap_start=heap;
    fake_heap_end=heap+sizeof heap;
}
void __appInit(void) {
    if(R_FAILED(smInitialize())) return;
    if(R_FAILED(setsysInitialize())) return;
    SetSysFirmwareVersion v;
    Result rc=setsysGetFirmwareVersion(&v);
    setsysExit();
    if(R_FAILED(rc)) return;
    hosversionSet(MAKEHOSVERSION(v.major,v.minor,v.micro));
    if(R_FAILED(fsInitialize())) return;
    ready=true;
}
void __appExit(void) {}

#define DIR "sdmc:/config/AutoDock/"
#define NOTES "sdmc:/config/ultrahand/notifications/"
#include "settings.h"
static bool notify(int mode) {
    char message[64]={0};
    int n=snprintf(message,sizeof message,"{\"text\":\"AutoDock NX   %s\",\"duration\":2200}",mode?"Docked":"Handheld");
    if(n<=0 || n>=64) return false;
    memset(message+n,' ',64-n);
    const char *path=mode?NOTES "AutoDock-1.notify":NOTES "AutoDock-2.notify";
    struct stat st;
    if(stat(path,&st)==0 || errno!=ENOENT)return false;
    const char *tmp=DIR "notice.tmp";
    FILE *fp=fopen(tmp,"wb");
    if(!fp) return false;
    size_t size=fwrite(message,1,64,fp);
    return fclose(fp)==0 && size==64 && rename(tmp,path)==0;
}
static bool fetch_status(Status *s) {
    SmServiceName name=smEncodeName("sftap");
    u8 exists=0;
    if(R_FAILED(tipcDispatchInOut(smGetServiceSessionTipc(),65100,name,exists)) || !exists) return false;
    Service svc;
    if(R_FAILED(smGetService(&svc,"sftap"))) return false;
    Result rc=serviceDispatchOut(&svc,0,*s);
    serviceClose(&svc);
    return R_SUCCEEDED(rc);
}
#include "poll.h"
#include "publish.h"
static bool attach(SharedMemory *sh) {
    Handle port,handle=INVALID_HANDLE;
    if(R_FAILED(svcConnectToNamedPort(&port,"SaltySD"))) return false;
    Service srv;
    serviceCreate(&srv,port);
    Result rc=serviceDispatch(&srv,7,.in_send_pid=true,
        .out_handle_attrs={SfOutHandleAttr_HipcCopy},.out_handles=&handle);
    svcCloseHandle(port);
    if(R_FAILED(rc) || handle==INVALID_HANDLE) return false;
    shmemLoadRemote(sh,handle,4096,Perm_Rw);
    if(R_SUCCEEDED(shmemMap(sh))) return true;
    shmemClose(sh);
    return false;
}
static void log_change(bool on,const char *event,u64 pid) {
    if(!on) return;
    struct stat st;
    bool full=stat(DIR "events.log",&st)==0 && st.st_size>=131072;
    FILE *fp=fopen(DIR "events.log",full?"w":"a");
    if(fp) {
        fprintf(fp,"%llu %s pid=%llu\n",(unsigned long long)armGetSystemTick(),event,(unsigned long long)pid);
        fclose(fp);
    }
}
static void observe_screen(Screen *screen,bool logging) {
    ViDisplay display={0};
    if(R_FAILED(viInitialize(ViServiceType_Manager))) return;
    if(R_SUCCEEDED(viOpenDefaultDisplay(&display))) {
        s32 w=0,h=0;
        Result rc=viGetDisplayResolution(&display,&w,&h);
        viCloseDisplay(&display);
        if(R_SUCCEEDED(rc) && changed(screen,w,h)) {
            char event[64];
            snprintf(event,sizeof event,"display %dx%d",(int)w,(int)h);
            log_change(logging,event,0);
        }
    }
    viExit();
}
#include "loop.h"
int main(void) {
    if(!ready) return 1;
    svcSleepThread(12000000000LL);
    while(R_FAILED(fsdevMountSdmc())) svcSleepThread(5000000000LL);
    while(R_FAILED(pmdmntInitialize())) svcSleepThread(5000000000LL);
    mkdir("sdmc:/config/ultrahand",0777);
    mkdir(NOTES,0777);
    start_views();
    run_loop();
    return 0;
}
