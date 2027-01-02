#pragma once
// One outstanding request at most. A stalled service must not stop the
// control loop or accumulate blocked threads. Both events auto-clear.
static Thread poll_thread;
static UEvent request,reply;
static Status result;
static bool available,started,outstanding;

static void poll_worker(void *arg){
    (void)arg;
    for(;;){
        if(R_FAILED(waitSingle(waiterForUEvent(&request),UINT64_MAX)))continue;
        result=(Status){0};
        available=fetch_status(&result);
        ueventSignal(&reply);
    }
}
static bool status(Status *out){
    if(!started){
        ueventCreate(&request,true);
        ueventCreate(&reply,true);
        if(R_FAILED(threadCreate(&poll_thread,poll_worker,NULL,NULL,0x4000,44,-2)))return false;
        if(R_FAILED(threadStart(&poll_thread))){
            threadClose(&poll_thread);
            return false;
        }
        started=true;
    }
    if(outstanding){
        // Discard late replies, including those from an earlier PID.
        if(R_FAILED(waitSingle(waiterForUEvent(&reply),0)))return false;
    }
    outstanding=true;
    ueventSignal(&request);
    if(R_FAILED(waitSingle(waiterForUEvent(&reply),100000000ULL)))return false;
    outstanding=false;
    if(available)*out=result;
    return available;
}
