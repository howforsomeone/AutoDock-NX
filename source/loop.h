#pragma once
// Platform operations are provided by the sysmodule or the host simulation.
// Never retain a pointer across remaps. Require the same NXRT position
// and application on a freshly obtained SaltyNX handle.
static bool refresh_record(SharedMemory *sh,bool *mapped,int *slot,int index,u64 owner){
    shmemClose(sh);
    *mapped=attach(sh);
    if(!*mapped){*slot=-1;return false;}
    *slot=locate(shmemGetAddr(sh));
    u64 current=0;
    return *slot==index && !R_FAILED(pmdmntGetApplicationProcessId(&current)) && current==owner;
}

static void run_loop(void){
    Filter f={0};
    Notice note={0};
    Override saved={0};
    u64 owner=0,last=0,queued_at=0;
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
        if(note.tries && now-queued_at>=96000000ULL)note.tries=0;
        Status s={0};
        if(skip){--skip;(void)sample_stream(&s,false);continue;}
        // Continue sampling during read failures, but never act on stale settings.
        Config fresh={0};
        bool readable=load_config(&fresh);
        if(readable)c=fresh;
        const Status *sample=sample_stream(&s,c.enabled)?&s:NULL;
        if(!readable && !c.enabled)continue;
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
        if(readable && idle && c.logging)observe_screen(&screen,true);
        bool restore=!c.enabled,prepare=false;
        int target=0;
        if(restore){
            f=(Filter){0};
            note=(Notice){0};
            if(!saved.owned)continue;
        }else{
            target=decide(&f,sample,armGetSystemTick());
            if(!readable)continue;
            // A dropped sample delays retries. Only send after re-confirmation.
            if(!c.notifications)note.tries=0;
            if(target<0){
                // Confirm the record on the penultimate poll. Never write early.
                if(idle || (f.count!=(f.candidate?3:2) && f.lost!=5))continue;
                target=f.lost==5?0:f.candidate;
                prepare=true;
            }
        }
        int previous=note.last;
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
            uint32_t low=readword(page+index+1)&0xffffu;
            bool transition=restore || low!=(uint32_t)target || previous!=target+1;
            if(transition){
                if(!refresh_record(&sh,&mapped,&slot,index,owner))continue;
                page=shmemGetAddr(&sh);
                low=readword(page+index+1)&0xffffu;
                age=0;
            }
            Override next=saved;
            uint32_t expected=restore?(low==saved.written?saved.previous:low):(uint32_t)target;
            if(transition && !update_mode(page,index,target,&next,restore)){
                if(++misses==5)log_change(c.logging,"nxrt-write-skipped",pid);
                continue;
            }
            if(transition){
                // Keep the original restore information until a new handle
                // confirms the result. Never announce a write to an old page.
                if(!restore && next.owned)saved=next;
                if(!refresh_record(&sh,&mapped,&slot,index,owner))continue;
                page=shmemGetAddr(&sh);
                if((readword(page+index+1)&0xffffu)!=expected)continue;
            }
            saved=next;
            misses=0;
            if(restore){
                log_change(c.logging,"released",pid);
                continue;
            }
            f.managed=true;
            if(note.last!=target+1)log_change(c.logging,target?"docked":"handheld",pid);
            queue_mode(&note,target,c.notifications);
        }
        if(note.tries && previous!=note.last)queued_at=armGetSystemTick();
        if(note.tries && armGetSystemTick()-queued_at>=96000000ULL)note.tries=0;
        if(note.tries && note.pending==target)sent(&note,notify(target));
    }
}
