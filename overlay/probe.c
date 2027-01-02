// SPDX-License-Identifier: GPL-2.0-or-later
#include <switch.h>
#include "../source/control.h"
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
    shmemLoadRemote(sh,handle,4096,Perm_R);
    if(R_SUCCEEDED(shmemMap(sh))) return true;
    // Some shared pages require an exact match to the owner's remote permissions.
    shmemLoadRemote(sh,handle,4096,Perm_Rw);
    if(R_SUCCEEDED(shmemMap(sh)))return true;
    shmemClose(sh);
    return false;
}
int autodock_running(void){
    u64 pid=0;
    return R_SUCCEEDED(pmdmntGetProcessId(&pid,0x4200000041444E58ULL)) && pid;
}
void probe(int *mode,int *stream,int *fps) {
    *mode=*stream=*fps=-1;
    Status s={0};
    int target=sample_target(status(&s)?&s:NULL);
    if(target!=UNKNOWN){
        *fps=s.fps10<=2400?(int)s.fps10:-1;
        *stream=target==EXCLUDED?2:target==WAITING?3:target;
    }
    u64 pid=0,current=0;
    Result rc=pmdmntGetApplicationProcessId(&pid);
    if(rc==0x20f){*mode=-2;return;}
    if(R_FAILED(rc)||!pid) return;
    SharedMemory sh={0};
    if(!attach(&sh)){*mode=-3;return;}
    uint32_t *p=shmemGetAddr(&sh);
    int i=locate(p);
    if(i<0)*mode=-5;
    if(i>=0 && (i&1)){*mode=-6;shmemClose(&sh);return;}
    if(i>=0 && R_SUCCEEDED(pmdmntGetApplicationProcessId(&current)) && current==pid){
        uint32_t v=readword(p+i+1);
        if(readword(p+i)==MAGIC && (v&0x88fffefeu)==0x10000)
            *mode=(v&256)?2:(int)(v&1);
    }
    shmemClose(&sh);
}
