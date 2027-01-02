#pragma once
// Platform operations are provided by the sysmodule or the host simulation.
static void run_loop(void){
    Filter f={0};
    Notice note={0};
    Override saved={0};
    u64 owner=0,last=0;
    SharedMemory sh={0};
    bool mapped=false,releasing=false;
    int mapped_target=-1,slot=-1,cooldown=0,misses=0,age=0;
    Screen screen={0};
    Config c={0};
    int skip=0;
    for(;;) {
        svcSleepThread(1000000000LL);
        u64 now=armGetSystemTick(),pid=0;
        bool gap=last && now-last>=76800000ULL;
        last=now;
        if(gap){
            resume_filter(&f,&note,owner!=0);
            screen=(Screen){0};
            skip=cooldown=0;
        }
        if(mapped && (gap || misses>=5 || ++age>=60)){
            shmemClose(&sh);
            mapped=false;
            slot=-1;
        }
        if(skip){--skip;continue;}
        // Pause on I/O failure without losing ownership of the previous mode.
        if(!load_config(&c)){
            resume_filter(&f,&note,owner!=0);
            continue;
        }
        // Never release through a cached page, even if its header still looks valid.
        if(!c.enabled && saved.owned && !releasing){
            if(mapped)shmemClose(&sh);
            mapped=false;
            slot=-1;
            cooldown=0;
            releasing=true;
        }
        if(c.enabled || !saved.owned)releasing=false;
        if(!c.enabled && !saved.owned){
            if(mapped)shmemClose(&sh);
            mapped=false;
            owner=0;
            slot=-1;
            cooldown=0;
            f=(Filter){0};
            note=(Notice){0};
            screen=(Screen){0};
            skip=2;
            continue;
        }
        Result rc=pmdmntGetApplicationProcessId(&pid);
        bool idle=rc==0x20f;
        if(idle)pid=0;
        else if(R_FAILED(rc) || !pid){
            resume_filter(&f,&note,owner!=0);
            continue;
        }
        if(owner!=pid){
            if(mapped)shmemClose(&sh);
            mapped=false;
            screen=(Screen){0};
            slot=-1;
            cooldown=0;
            f=(Filter){0};
            note=(Notice){0};
            saved=(Override){0};
            owner=pid;
            if(!c.enabled)continue;
        }
        if(idle && c.logging)observe_screen(&screen,true);
        Status s={0};
        const Status *sample=c.enabled && status(&s)?&s:NULL;
        bool restore=!c.enabled,prepare=false;
        int target=0;
        if(restore){
            f=(Filter){0};
            note=(Notice){0};
            if(!saved.owned)continue;
        }else{
            target=decide(&f,sample,armGetSystemTick());
            // A dropped sample delays retries. Only send after re-confirmation.
            if(!c.notifications)note.tries=0;
            if(target<0){
                // Confirm the record on the penultimate poll. Never write early.
                if(idle || (f.count!=(f.candidate?3:2) && f.lost!=5))continue;
                target=f.lost==5?0:f.candidate;
                prepare=true;
            }
        }
        if(idle){
            observe_idle(&note,target,c.notifications);
            f.managed=true;
        }else{
            if(mapped && !restore && mapped_target!=target){
                shmemClose(&sh);
                mapped=false;
                slot=-1;
            }
            if(!mapped){
                if(cooldown>0){--cooldown;continue;}
                mapped=attach(&sh);
                if(!mapped){
                    log_change(c.logging,"attach-error",pid);
                    cooldown=9;
                    continue;
                }
                mapped_target=restore?-1:target;
                age=misses=0;
            }
            uint32_t *page=shmemGetAddr(&sh);
            int index=locate(page);
            if(index<0 || index!=slot){
                slot=index;
                if(++misses==5)log_change(c.logging,"nxrt-unstable",pid);
                continue;
            }
            if(prepare)continue;
            u64 current=0;
            if(R_FAILED(pmdmntGetApplicationProcessId(&current)) || current!=owner)continue;
            if(!update_mode(page,index,target,&saved,restore)){
                if(++misses==5)log_change(c.logging,"nxrt-write-skipped",pid);
                continue;
            }
            misses=0;
            if(restore){
                log_change(c.logging,"released",pid);
                continue;
            }
            f.managed=true;
            if(note.last!=target+1)log_change(c.logging,target?"docked":"handheld",pid);
            queue_mode(&note,target,c.notifications);
        }
        if(note.tries && note.pending==target)sent(&note,notify(target));
    }
}
