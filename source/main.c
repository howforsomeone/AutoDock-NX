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
static Config config(void) {
    Config c={0};
    load_config(&c);
    return c;
}
static bool notify(int mode) {
    char message[64]={0};
    int n=snprintf(message,sizeof message,"{\"text\":\"AutoDock NX   %s\",\"duration\":2200}",mode?"Docked":"Handheld");
    if(n<=0 || n>=64) return false;
    memset(message+n,' ',64-n);
    FILE *fp=fopen(NOTES "AutoDock-1.notify","wb");
    if(!fp) return false;
    size_t size=fwrite(message,1,64,fp);
    return fclose(fp)==0 && size==64;
}
static bool status(Status *s) {
    SmServiceName name=smEncodeName("sftap");
    u8 exists=0;
    if(R_FAILED(tipcDispatchInOut(smGetServiceSessionTipc(),65100,name,exists)) || !exists) return false;
    Service svc;
    if(R_FAILED(smGetService(&svc,"sftap"))) return false;
    Result rc=serviceDispatchOut(&svc,0,*s);
    serviceClose(&svc);
    return R_SUCCEEDED(rc);
}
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
int main(void) {
    if(!ready) return 1;
    svcSleepThread(12000000000LL);
    while(R_FAILED(fsdevMountSdmc())) svcSleepThread(5000000000LL);
    while(R_FAILED(pmdmntInitialize())) svcSleepThread(5000000000LL);
    mkdir("sdmc:/config/ultrahand",0777);
    mkdir(NOTES,0777);
    Filter f={0};
    Notice note={0};
    u64 owner=0,last=0;
    SharedMemory sh={0};
    bool mapped=false;
    int slot=-1,cooldown=0;
    Screen screen={0};
    for(;;) {
        svcSleepThread(1000000000LL);
        u64 now=armGetSystemTick(),pid=0;
        Config c=config();
        Result rc=c.enabled?pmdmntGetApplicationProcessId(&pid):1;
        bool idle=c.enabled && rc==0x20f;
        if(idle) pid=0;
        bool live=idle || (R_SUCCEEDED(rc) && pid!=0);
        if(!live || owner!=pid) {
            if(mapped) shmemClose(&sh);
            mapped=false;
            screen=(Screen){0};
            slot=-1;
            cooldown=0;
            f=(Filter){0};
            note=(Notice){0};
            owner=live?pid:0;
            last=now;
            continue;
        }
        // A polling gap can span sleep. Keep the confirmed mode only
        // for the same application. Drop stale samples and pending messages.
        if(now-last>=76800000ULL) {
            resume_filter(&f,&note,!idle);
            cooldown=0;
            screen=(Screen){0};
        }
        last=now;
        if(!c.notifications) note.tries=0;
        if(note.tries) sent(&note,notify(note.pending));
        if(idle) observe_screen(&screen,c.logging);
        Status s={0};
        int target=decide(&f,status(&s)?&s:NULL);
        if(target<0) continue;
        if(idle) {
            // Never touch game memory on the HOME screen.
            observe_idle(&note,target,c.notifications);
            f.managed=true;
            continue;
        }
        if(!mapped) {
            if(cooldown>0) { cooldown--; continue; }
            mapped=attach(&sh);
            if(!mapped) {
                log_change(c.logging,"attach-error",pid);
                cooldown=9;
                continue;
            }
        }
        uint32_t *page=shmemGetAddr(&sh);
        int index=locate(page);
        if(index<0 || index!=slot) { slot=index; continue; }
        u64 current=0;
        if(R_FAILED(pmdmntGetApplicationProcessId(&current)) || current!=owner) continue;
        if(!apply_mode(page,index,target)) continue;
        f.managed=true;
        if(note.last!=target+1) log_change(c.logging,target?"docked":"handheld",pid);
        queue_mode(&note,target,c.notifications);
    }
}
