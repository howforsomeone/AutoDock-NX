#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint32_t version,state,active,reserved[2],fps10,game_fps10,pad[7],app_excluded,flags;
} Status;
_Static_assert(sizeof(Status)==64,"sftap ABI");
typedef struct { int candidate,count,lost; bool managed; uint64_t first_live; } Filter;
enum { UNKNOWN=-1, WAITING=-3 };
static inline int sample_target(const Status *s) {
    if(!s || s->version<3 || s->state>8 || s->active>1)return UNKNOWN;
    // app_excluded describes capture eligibility, not the live stream.
    if(!s->active)return 0;
    if(s->state==4)return s->fps10>0 && s->fps10<=2400;
    if(s->state==3 || (s->state==2 && (s->flags&4)))return WAITING;
    return 0;
}
static inline int decide(Filter *f,const Status *s,uint64_t now) {
    int target=sample_target(s);
    // Bound mixed idle/unknown runs too, including before the first write.
    if(target==1)f->lost=0;
    else if(f->lost<6)++f->lost;
    if(target<0){
        f->count=0;
        return f->lost>=6?0:-1;
    }
    if(f->candidate!=target)f->count=0;
    f->candidate=target;
    // The first positive sample starts the clock. Three observations
    // spaced a second apart span only two seconds.
    if(target && !f->count)f->first_live=now;
    const int threshold=3;
    if(f->count<threshold)++f->count;
    if(target && now-f->first_live<3ULL*19200000)return -1;
    return f->count==threshold || f->lost>=6 ? target : -1;
}
#define MAGIC 0x5452584eu
static inline uint32_t readword(uint32_t *p) {
    return __atomic_load_n(p,__ATOMIC_ACQUIRE);
}
// Accept only one well-formed ReverseNX-RT entry in the shared page.
static inline int locate(uint32_t *page) {
    int found=-1;
    for(int i=0;i<1024;i++) {
        if(readword(page+i)!=MAGIC) continue;
        if(found>=0 || i>=1022 || (readword(page+i+1)&0x88fffefeu)!=0x10000) return -1;
        found=i;
    }
    return found;
}
// Caller has scanned the page and checked the PID. Only 8-byte aligned entries permit a paired CAS.
typedef struct { bool owned; uint32_t previous, written; } Override;
static inline bool update_mode(uint32_t *p,int i,int mode,Override *saved,bool restore) {
    if(i<0 || i>=1022 || (unsigned)mode>1)return false;
    uint32_t old=readword(p+i+1), low=old&0xffffu;
    if((old&0x88fffefeu)!=0x10000 || readword(p+i)!=MAGIC)return false;
    if(saved->owned && low!=saved->written)*saved=(Override){0};
    if(restore && !saved->owned)return true;
    uint32_t next=(old&0xffff0000u)|(restore?saved->previous:(uint32_t)mode);
    if(old==next)return true;
    if(((uintptr_t)(p+i)&7)==0){
        typedef uint64_t Pair __attribute__((may_alias));
        Pair expected=((Pair)old<<32)|MAGIC, value=((Pair)next<<32)|MAGIC;
        if(!__atomic_compare_exchange_n((Pair*)(p+i),&expected,value,false,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return false;
    }else{
        // SaltyNX allocates in 4-byte units (e.g. offset 316). Never issue
        // an unaligned 64-bit access. Check the header inside the exclusive
        // sequence on every attempt, keeping the original expected value.
#ifdef __aarch64__
        uint32_t seen,header,failed;
        for(unsigned attempt=0;attempt<8;attempt++){
            __asm__ volatile(
                "ldaxr %w0, [%3]\n"
                "ldr %w1, [%4]\n"
                "cmp %w0, %w5\n"
                "ccmp %w1, %w6, #0, eq\n"
                "b.ne 1f\n"
                "stlxr %w2, %w7, [%3]\n"
                "b 2f\n"
                "1: clrex\n"
                "mov %w2, #2\n"
                "2:"
                : "=&r"(seen),"=&r"(header),"=&r"(failed)
                : "r"(p+i+1),"r"(p+i),"r"(old),"r"(MAGIC),"r"(next)
                : "memory","cc");
            // STLXR returns 1 for a lost reservation. A value/header
            // mismatch (2) must abort without overwriting another writer.
            if(failed!=1)break;
        }
        if(failed)return false;
#else
        if(readword(p+i)!=MAGIC || !__atomic_compare_exchange_n(p+i+1,&old,next,false,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return false;
#endif
    }
    if(readword(p+i)!=MAGIC || readword(p+i+1)!=next)return false;
    if(restore)*saved=(Override){0};
    else {
        if(!saved->owned)saved->previous=low;
        saved->written=mode;
        saved->owned=saved->previous!=saved->written;
    }
    return true;
}

typedef struct { int last,pending,tries; } Notice;
static inline void queue_mode(Notice *n,int mode,bool enabled) {
    int value=mode+1;
    if (!enabled) n->tries=0;
    else if (value!=n->last && (n->last || mode==1)) {
        n->pending=mode;
        n->tries=3;
    }
    n->last=value;
}
static inline void sent(Notice *n,bool ok) {
    if(ok) n->tries=0;
    else if(n->tries) n->tries--;
}

typedef struct { int width,height; } Screen;
static inline bool changed(Screen *screen,int w,int h) {
    if(w<=0 || h<=0 || (screen->width==w && screen->height==h)) return false;
    *screen=(Screen){w,h};
    return true;
}
static inline void observe_idle(Notice *n,int target,bool enabled) {
    // Establish a baseline before reporting stream changes outside games.
    if(!n->last) n->last=target+1;
    queue_mode(n,target,enabled);
}

static inline void resume_filter(Filter *f, Notice *n, bool same_game) {
    int last=same_game && f->managed ? n->last : 0;
    *f=(Filter){.managed=last==2};
    *n=(Notice){.last=last};
}
