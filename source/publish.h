#pragma once
#include "view.h"

// Delivery is independent of the control loop. The receiver owns a
// one-session service only for the lifetime of the overlay.
static Thread sender;
static UEvent changed_view;
static Mutex view_lock;
static StreamView latest;
static bool listening,sender_ready;
static void send_views(void *arg){
    (void)arg;
    SmServiceName name=smEncodeName(VIEW_SERVICE);
    for(;;){
        if(R_FAILED(waitSingle(waiterForUEvent(&changed_view),UINT64_MAX)))continue;
        u8 exists=0;
        bool present=R_SUCCEEDED(tipcDispatchInOut(smGetServiceSessionTipc(),65100,name,exists)) && exists;
        __atomic_store_n(&listening,present,__ATOMIC_RELEASE);
        if(!present)continue;
        Handle client=INVALID_HANDLE;
        if(R_FAILED(smGetServiceOriginal(&client,name)))continue;
        mutexLock(&view_lock);
        StreamView v=latest;
        mutexUnlock(&view_lock);
        HipcRequest req=hipcMakeRequestInline(armGetTls(),.type=VIEW_KIND,
            .num_data_words=sizeof(v)/4,.send_pid=true);
        memcpy(req.data_words,&v,sizeof v);
        // The receiver closes its one-shot session after consuming the packet.
        svcSendSyncRequest(client);
        svcCloseHandle(client);
    }
}
static void start_views(void){
    ueventCreate(&changed_view,true);
    mutexInit(&view_lock);
    if(R_FAILED(threadCreate(&sender,send_views,NULL,NULL,0x4000,45,-2)))return;
    sender_ready=R_SUCCEEDED(threadStart(&sender));
    if(!sender_ready)threadClose(&sender);
}
static bool sample_stream(Status *s,bool enabled){
    bool needed=enabled || __atomic_load_n(&listening,__ATOMIC_ACQUIRE);
    bool ok=needed && status(s);
    if(sender_ready){
        mutexLock(&view_lock);
        latest=make_view(ok?s:NULL,armGetSystemTick());
        mutexUnlock(&view_lock);
        ueventSignal(&changed_view);
    }
    return enabled && ok;
}
