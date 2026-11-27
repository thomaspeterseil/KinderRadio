#include <initializer_list>

#include "../yoRadio/src/core/wifiwizardlist.h"
#include "../yoRadio/src/core/classic_paths.h"
#include <cassert>
#include <cstdio>
int main(){
 WizardWifiEntry e[5]{};size_t n=0;
 for(const char* name:{"A","B","C","D","E","F"})assert(wizardWifiUpsert(e,n,name,"pass")==0);
 assert(n==5&&!strcmp(e[0].ssid,"F")&&!strcmp(e[4].ssid,"B"));
 wizardWifiUpsert(e,n,"D","new");assert(n==5&&!strcmp(e[0].ssid,"D")&&!strcmp(e[0].password,"new")&&!strcmp(e[1].ssid,"F")&&!strcmp(e[4].ssid,"B"));
 WizardWifiEntry loaded[5]{};size_t count=0;for(size_t i=0;i<n;i++)assert(wizardWifiAppend(loaded,count,e[i].ssid,e[i].password));for(size_t i=0;i<n;i++)assert(!strcmp(loaded[i].ssid,e[i].ssid));wizardWifiUpsert(loaded,count,"G","pass");assert(!strcmp(loaded[0].ssid,"G")&&!strcmp(loaded[1].ssid,"D")&&!strcmp(loaded[4].ssid,"C"));
 assert(wizardWifiUpsert(e,n,"","")==-1);assert(!strcmp(e[0].ssid,"D"));
 for(const char* p:{"/../a","/a/../b","/a/./b","/.","/..","//a","/data","/data/a","/.kinderradio","/.kinderradio/secret","/a\\b","/bad?file","/a/"})assert(!classicPathValid(p));
 assert(!classicPathValid("/"));assert(classicPathValid("/",true));assert(classicPathValid("/Musik/Grüße.mp3"));assert(classicPathValid("/Hoerspiele"));
 puts("PASS: WLAN priority/update/eviction; path traversal and internal-directory protection");
}
