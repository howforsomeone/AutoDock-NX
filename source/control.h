#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint32_t version,state,active,reserved[2],fps10,game_fps10,pad[7],app_excluded,flags;
} Status;
_Static_assert(sizeof(Status)==64,"sftap ABI");
typedef struct { int candidate,count,lost; bool managed; } Filter;
static inline int decide(Filter *f, const Status *s) {
    int target=-1;
    if (s && s->app_excluded) { *f=(Filter){0}; return -1; }
    if (!s || s->state>=9 || s->version<3 || s->active>1 ) {
        f->count=0;
        if (f->managed && f->lost<6) ++f->lost;
        return f->lost>=6 ? 0 : -1;
    }
    f->lost=0;
    {
        switch(s->state) {
        case 0: case 5: case 6: case 7: target=0; break;
        case 1: if (!s->active) target=0; break;
        case 2: if (s->active && !(s->flags&4)) target=0; break;
        case 4: if (s->active) target=s->fps10>0 && s->fps10<=2400; break;
        }
    }
    if (target<0 || f->candidate!=target) f->count=0;
    f->candidate=target;
    if (target<0) return -1;
    int threshold=target?5:3;
    if (f->count<threshold) ++f->count;
    return f->count==threshold ? target : -1;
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
        if(found>=0 || i==1023 || (readword(page+i+1)&0x88fffefeu)!=0x10000) return -1;
        found=i;
    }
    return found;
}
static inline bool apply_mode(uint32_t *p,int i,int mode) {
    if (i<0 || i>=1023 || (unsigned)mode>1 || locate(p)!=i) return false;
    uint32_t old=readword(p+i+1), next=(old&0xffff0000u)|mode;
    if ((old&0x88fffefeu)!=0x10000 || readword(p+i)!=MAGIC) return false;
    if (old!=next && ((uintptr_t)(p+i)&7)==0) {
        // Check the header and update the mode as one unit when aligned.
        typedef uint64_t Pair __attribute__((may_alias));
        Pair expected=((Pair)old<<32)|MAGIC, value=((Pair)next<<32)|MAGIC;
        if (!__atomic_compare_exchange_n((Pair*)(p+i),&expected,value,false,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) return false;
    } else if (old!=next && !__atomic_compare_exchange_n(p+i+1,&old,next,false,
            __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) return false;
    return readword(p+i)==MAGIC && readword(p+i+1)==next;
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
