#pragma once
#include <string.h>
// Shared by firmware and native regression tests; paths are already URL-decoded.
inline bool classicPathValid(const char* p,bool root=false){
 if(!p)return false;size_t n=strlen(p);
 if(!n||n>220||p[0]!='/'||(!root&&n==1)||(n>1&&p[n-1]=='/'))return false;
 if(!strcmp(p,"/.kinderradio")||!strncmp(p,"/.kinderradio/",14)||!strcmp(p,"/data")||!strncmp(p,"/data/",6))return false;
 int depth=0;
 const char* start=p+1;
 for(const char* q=p;*q;q++){
  unsigned char c=*q;if(c<32||strchr("\\<>:\"|?*",c))return false;
  if(q>p&&*q=='/'){if(++depth>10)return false;size_t len=q-start;if(!len||(len==1&&start[0]=='.')||(len==2&&start[0]=='.'&&start[1]=='.'))return false;start=q+1;}
 }
 return strcmp(start,".")&&strcmp(start,"..");
}
