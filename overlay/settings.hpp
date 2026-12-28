// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../source/settings.h"
struct Settings : Config {
    Settings():Config{false,false,false}{}
    bool load(){
        ConfigResult r=inspect_config(FILEBASE,this);
        if(r==CFG_OK)return true;
        if(r==CFG_IO)return false;
        if(!read_config_file(FILEBASE ".bak",this))return false;
        // Repair the primary from a validated copy. Keep .bak intact.
        commit(true);
        return true;
    }
    bool save() const { return commit(false); }
private:
    bool commit(bool repair) const {
        Config old,check;
        ConfigResult state=inspect_config(FILEBASE,&old);
        if(state==CFG_IO)return false;
        bool primary=state==CFG_OK;
        if(repair && primary)return false;
        if(!primary && !read_config_file(FILEBASE ".bak",&old))return false;
        FILE *fp=fopen(FILEBASE ".tmp","w");
        if(!fp)return false;
        bool ok=fprintf(fp,"[AutoDock]\nenabled=%d\nlogging=%d\nnotifications=%d\n",enabled,logging,notifications)>0;
        if(fclose(fp)||!ok || !read_config_file(FILEBASE ".tmp",&check)
           || check.enabled!=enabled || check.logging!=logging || check.notifications!=notifications)return false;
        if(inspect_config(FILEBASE,&check)!=state)return false;
        if(primary){
            remove(FILEBASE ".bak");
            if(rename(FILEBASE,FILEBASE ".bak"))return false;
        } else {
            remove(FILEBASE ".invalid");
            rename(FILEBASE,FILEBASE ".invalid");
        }
        if(!rename(FILEBASE ".tmp",FILEBASE))return true;
        if(primary)rename(FILEBASE ".bak",FILEBASE);
        return false;
    }
};
