// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
static Handle port_handle,peer;
static StreamView last_view;
static u64 accepted;
void open_view(void){
    Handle port=INVALID_HANDLE;
    if(R_SUCCEEDED(smRegisterService(&port,smEncodeName(VIEW_SERVICE),false,1)))
        port_handle=port;
}
void close_view(void){
    if(!port_handle)return;
    smUnregisterService(smEncodeName(VIEW_SERVICE));
    if(peer)svcCloseHandle(peer);
    svcCloseHandle(port_handle);
    peer=port_handle=INVALID_HANDLE;
    last_view=(StreamView){0};
}
// Called once per UI frame. No waits for Frame Tap or the publishing process.
void pump_view(void){
    if(!port_handle)return;
    u64 now=armGetSystemTick();
    if(!peer){
        if(R_FAILED(waitSingleHandle(port_handle,0)))return;
        Handle incoming=INVALID_HANDLE;
        if(R_FAILED(svcAcceptSession(&incoming,port_handle)))return;
        peer=incoming;
        accepted=now;
    }
    if(R_SUCCEEDED(waitSingleHandle(peer,0))){
        s32 idx=-1;
        void *tls=armGetTls();
        memset(tls,0,sizeof(HipcHeader));
        if(R_SUCCEEDED(svcReplyAndReceive(&idx,&peer,1,INVALID_HANDLE,0))){
            HipcParsedRequest req=hipcParseRequest(tls);
            svcCloseHandle(peer);
            peer=INVALID_HANDLE;
            for(u32 i=0;i<req.meta.num_copy_handles;i++)svcCloseHandle(req.data.copy_handles[i]);
            for(u32 i=0;i<req.meta.num_move_handles;i++)svcCloseHandle(req.data.move_handles[i]);
            if(req.meta.type!=VIEW_KIND || req.meta.num_data_words!=sizeof(StreamView)/4 ||
               !req.meta.send_pid || req.meta.num_copy_handles || req.meta.num_move_handles ||
               req.meta.num_send_statics || req.meta.num_send_buffers ||
               req.meta.num_recv_buffers || req.meta.num_exch_buffers)return;
            StreamView v;
            memcpy(&v,req.data.data_words,sizeof v);
            u64 pid=0;
            if(current_view(&v,armGetSystemTick()) &&
               R_SUCCEEDED(pmdmntGetProcessId(&pid,0x4200000041444E58ULL)) && pid && pid==req.pid)
                last_view=v;
            return;
        }
    }else if(now-accepted<1920000ULL)return;
    svcCloseHandle(peer);
    peer=INVALID_HANDLE;
}
