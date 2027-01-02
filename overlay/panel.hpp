// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
static Result mountRC;
static FsFileSystem sd;
static WriteResult readSettings(Settings &v){
    if(mountRC)return {"SD",mountRC};
    auto r=read_native(&sd,&v);
    if(r.code)r=read_native(&sd,&v);
    if(r.code && (r.code==0x202 || !strncmp(r.step,"INI ",4)) && v.load())
        r=read_native(&sd,&v);
    return r;
}
struct SaveJob {
    Thread worker{};
    bool threaded=false,active=false,done=false,value=false,checking=false;
    bool Config::*key=nullptr;
    Settings result;
    WriteResult error{};
};
static SaveJob job;
static void saveWorker(void*){
    job.error=readSettings(job.result);
    if(!job.error.code)job.error=store_toggle(&sd,job.key,job.value);
    if(!job.error.code){
        job.result.*(job.key)=job.value;
        job.checking=read_native(&sd,&job.result).code!=0;
    }
    __atomic_store_n(&job.done,true,__ATOMIC_RELEASE);
}
static void finishWrite(){
    if(!job.active)return;
    if(job.threaded){
        threadWaitForExit(&job.worker);
        threadClose(&job.worker);
    }
    job.active=false;
}
extern "C" int autodock_running(void);
extern "C" void pump_view(void);
extern "C" void probe(int*,int*,int*);
using namespace tsl::elm;
class Panel : public tsl::Gui {
    ListItem *mode,*stream,*fps,*tap,*nx,*feedback,*module;
    u64 last=0;
    Settings settings;
    bool pending=false;
    ToggleListItem *automation,*notifications;
    void sync(const Config &cfg){
        static_cast<Config&>(settings)=cfg;
        automation->setState(cfg.enabled);
        notifications->setState(cfg.notifications);
    }
    ToggleListItem *toggle(List *list,const char *label,bool Config::*key){
        auto item=new ToggleListItem(label,settings.*key);
        list->addItem(item);
        item->setStateChangedListener([this,item,key](bool value){
            if(job.active){item->setState(settings.*key);return;}
            job.key=key;
            job.value=value;
            job.done=false;
            Result rc=threadCreate(&job.worker,saveWorker,nullptr,nullptr,0x8000,0x2c,-2);
            if(!rc){
                rc=threadStart(&job.worker);
                if(rc)threadClose(&job.worker);
            }
            job.threaded=rc==0;
            // Preserve settings control on loaders with tight thread budgets.
            if(rc)saveWorker(nullptr);
            job.active=true;
            feedback->setValue("Saving...");
        });
        return item;
    }
public:
    ~Panel(){finishWrite();}
    Element* createUI() override {
        auto frame=new OverlayFrame("AutoDock NX","v0.5.10");
        auto list=new List();
        auto init=readSettings(settings);
        char state[48]="Loaded";
        if(init.code)snprintf(state,sizeof state,"%s %X",init.step,init.code);
        pending=init.code!=0;
        automation=toggle(list,"Automation",&Settings::enabled);
        notifications=toggle(list,"Notifications",&Settings::notifications);
        list->addItem(feedback=new ListItem("Settings",state));
        list->addItem(new CategoryHeader("Live status"));
        list->addItem(mode=new ListItem("Current mode"));
        list->addItem(stream=new ListItem("Streaming"));
        list->addItem(fps=new ListItem("Stream FPS"));
        list->addItem(tap=new ListItem("Frame Tap"));
        list->addItem(nx=new ListItem("ReverseNX-RT"));
        list->addItem(module=new ListItem("Sysmodule"));
        frame->setContent(list);
        return frame;
    }
    void update() override {
        pump_view();
        if(job.active){
            if(!__atomic_load_n(&job.done,__ATOMIC_ACQUIRE))return;
            finishWrite();
            if(job.error.code){
                char msg[48];
                snprintf(msg,sizeof msg,"%s %X",job.error.step,job.error.code);
                sync(settings);
                feedback->setValue(msg);
            }else{
                pending=job.checking;
                sync(job.result);
                feedback->setValue(pending?"Checking...":
                    settings.*(job.key)==job.value?"Saved":"Not saved");
            }
            return;
        }
        u64 now=armGetSystemTick();
        if(last && now-last<19200000)return;
        last=now;
        Settings fresh;
        if(!mountRC && !read_native(&sd,&fresh).code &&
           (pending || fresh.enabled!=settings.enabled || fresh.notifications!=settings.notifications)){
            sync(fresh);
            pending=false;
            feedback->setValue("Synced");
        }
        int m=-1,s=-1,f=-1;
        probe(&m,&s,&f);
        bool running=autodock_running();
        module->setValue(running?"Running":"Not detected",!running);
        mode->setValue(m==0?"Handheld":m==1?"Docked":m==2?"System":m==-2?"No game":"—",m<0);
        stream->setValue(s==3?"Waiting":s==2?"Excluded":s==1?"Active":s==0?"Idle":"—",s<1);
        char buf[24];
        snprintf(buf,sizeof buf,"%d.%d",f/10,f%10);
        fps->setValue(f<0?"—":buf,f<0);
        tap->setValue(s<0?"Unavailable":"Connected",s<0);
        nx->setValue(m==-2?"No game":m==-3?"Attach failed":m==-4?"Map failed":m==-5?"No NXRT":m<0?"Unavailable":"Connected",m<0);
    }
};
