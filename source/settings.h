#pragma once
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#ifndef FILEBASE
#define FILEBASE "sdmc:/config/AutoDock/config.ini"
#endif
typedef struct { bool enabled,notifications,logging; } Config;
enum ConfigResult { CFG_OK, CFG_MISSING, CFG_INVALID, CFG_IO };
static inline enum ConfigResult read_once(const char *path, Config *out) {
    FILE *fp=fopen(path,"r");
    if(!fp) return errno==ENOENT ? CFG_MISSING : CFG_IO;
    Config c={false,false,false};
    char line[96];
    unsigned seen=0;
    while(fgets(line,sizeof line,fp)) {
        line[strcspn(line,"\r\n")]=0;
        char *eq=strchr(line,'=');
        if(!eq) continue;
        *eq++=0;
        unsigned bit=!strcmp(line,"enabled")?1:!strcmp(line,"notifications")?2:!strcmp(line,"logging")?4:0;
        if(!bit) continue;
        if((seen&bit) || (strcmp(eq,"0") && strcmp(eq,"1"))) {seen=0;break;}
        seen|=bit;
        bool on=*eq=='1';
        if(bit==1)c.enabled=on;
        if(bit==2)c.notifications=on;
        if(bit==4)c.logging=on;
    }
    bool io=ferror(fp)!=0;
    if(fclose(fp)!=0 || io)return CFG_IO;
    if(seen!=7)return CFG_INVALID;
    *out=c;
    return CFG_OK;
}
// Require two matching negative results before considering the backup.
static inline enum ConfigResult inspect_config(const char *path,Config *out){
    enum ConfigResult first=read_once(path,out);
    if(first==CFG_OK)return first;
    enum ConfigResult second=read_once(path,out);
    if(second==CFG_OK)return second;
    return first==second ? second : CFG_IO;
}
static inline bool read_config_file(const char *path,Config *out){
    return inspect_config(path,out)==CFG_OK;
}
static inline bool load_config(Config *out) {
    enum ConfigResult r=inspect_config(FILEBASE,out);
    if(r==CFG_OK)return true;
    if(r==CFG_IO)return false;
    Config backup;
    if(!read_config_file(FILEBASE ".bak",&backup))return false;
    r=inspect_config(FILEBASE,out);
    if(r==CFG_OK)return true;
    if(r==CFG_IO)return false;
    *out=backup;
    return true;
}
