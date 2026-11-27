#pragma once
#include <stddef.h>
#include <string.h>

// Most recently configured network first; updating moves an entry to the front.
struct WizardWifiEntry { char ssid[30]; char password[40]; };
inline int wizardWifiUpsert(WizardWifiEntry (&entries)[5], size_t &count,
                           const char *ssid, const char *password) {
  if(count>5 || !ssid || !password || !ssid[0] || strlen(ssid)>29 || strlen(password)>39) return -1;
  size_t index=0;
  while(index<count && strcmp(entries[index].ssid,ssid)!=0) ++index;
  if(index==count && count<5) ++count;
  if(index>=5) index=4;
  for(size_t i=index;i>0;--i) entries[i]=entries[i-1];
  strcpy(entries[0].ssid,ssid); strcpy(entries[0].password,password);
  return 0;
}

// Read persisted priority order without promoting every row during parsing.
inline bool wizardWifiAppend(WizardWifiEntry (&entries)[5],size_t& count,const char* ssid,const char* password){
 if(count>5||!ssid||!password||!ssid[0]||strlen(ssid)>29||strlen(password)>39)return false;
 size_t i=0;while(i<count&&strcmp(entries[i].ssid,ssid))++i;
 if(i==count){if(count==5)return false;++count;}
 strcpy(entries[i].ssid,ssid);strcpy(entries[i].password,password);return true;
}
