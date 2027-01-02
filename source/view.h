#pragma once
// Only the stream label and FPS cross the overlay boundary. A stale
// snapshot must never be shown as an active stream after sleep.
#define VIEW_SERVICE "adnx:v1"
#define VIEW_KIND 0x4144
typedef struct { uint64_t tick; int32_t stream,fps; } StreamView;
_Static_assert(sizeof(StreamView)==16,"overlay status ABI");
static inline StreamView make_view(const Status *s,uint64_t tick){
    StreamView v={tick,-1,-1};
    int target=sample_target(s);
    if(target==UNKNOWN)return v;
    v.fps=s->fps10<=2400?(int)s->fps10:-1;
    v.stream=target==WAITING?3:target==0 && (s->app_excluded || s->state==8)?2:target;
    return v;
}
static inline bool current_view(const StreamView *v,uint64_t now){
    return v->tick && now-v->tick<2ULL*19200000 && v->stream>=-1 &&
           v->stream<=3 && v->fps>=-1 && v->fps<=2400;
}
