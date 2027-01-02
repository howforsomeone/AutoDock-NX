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
extern "C" int autodock_running(void);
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
            WriteResult error={"Read INI",1};
            Settings next;
            error=readSettings(next);
            if(!error.code){
                error=store_toggle(&sd,key,value);
                if(!error.code){
                    Settings check;
                    pending=read_native(&sd,&check).code!=0;
                    if(pending){
                        // The byte was verified. Retry the full read without restoring a backup.
                        next.*key=value;
                        sync(next);
                        feedback->setValue("Checking...");
                    }else{
                        sync(check);
                        feedback->setValue(check.*key==value?"Saved":"Not saved");
                    }
                    return;
                }
            }
            char msg[48];
            snprintf(msg,sizeof msg,"%s %X",error.step,error.code);
            item->setState(settings.*key);
            feedback->setValue(msg);
        });
        return item;
    }
public:
    Element* createUI() override {
        auto frame=new OverlayFrame("AutoDock NX","v0.5.7");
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
        tsl::hlp::doWithSmSession([&]{probe(&m,&s,&f);});
        bool running=autodock_running();
        module->setValue(running?"Running":"Not detected",!running);
        mode->setValue(m==0?"Handheld":m==1?"Docked":m==2?"System":m==-2?"No game":"—",m<0);
        stream->setValue(s==3?"Waiting":s==2?"Excluded":s==1?"Active":s==0?"Idle":"—",s<1);
        char buf[24];
        snprintf(buf,sizeof buf,"%d.%d",f/10,f%10);
        fps->setValue(f<0?"—":buf,f<0);
        tap->setValue(s<0?"Unavailable":"Connected",s<0);
        nx->setValue(m==-2?"No game":m==-3?"Attach failed":m==-4?"Map failed":m==-6?"Unaligned":m==-5?"No NXRT":m<0?"Unavailable":"Connected",m<0);
    }
};
