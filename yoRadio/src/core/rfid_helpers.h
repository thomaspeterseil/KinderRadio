#pragma once
#include <string>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
namespace KinderRFID {
inline std::string uid(const std::string& raw) {
 std::string out;
 for(char c:raw){if(c==':'||c=='-'||c==' ')continue;if(c>='a'&&c<='f')c-=32;if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')))return {};out+=c;}
 return out.size()==8||out.size()==14||out.size()==20?out:std::string();
}
// RFC 822/2822 pubDate. Convert independently of the configured Austrian TZ.
inline int64_t date(const char* raw) {
 std::string s(raw);auto comma=s.find(',');if(comma!=std::string::npos)s=s.substr(comma+1);
 int day=0,year=0,h=0,m=0,sec=0;char month[4]={},zone[8]={};
 if(sscanf(s.c_str()," %d %3s %d %d:%d:%d %7s",&day,month,&year,&h,&m,&sec,zone)!=7){sec=0;if(sscanf(s.c_str()," %d %3s %d %d:%d %7s",&day,month,&year,&h,&m,zone)!=6)return 0;}
 const char* names[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};int mon=0;for(int i=0;i<12;i++)if(std::string(month)==names[i])mon=i+1;
 if(year<100)year+=year<50?2000:1900;
 if(year<1970||year>2200||!mon||day<1||h<0||h>23||m<0||m>59||sec<0||sec>59)return 0;
 const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};int md=days[mon-1]+(mon==2&&year%4==0&&(year%100!=0||year%400==0));if(day>md)return 0;
 std::string z(zone);int offset=0;
 if(z.size()==5&&(z[0]=='+'||z[0]=='-')){for(int i=1;i<5;i++)if(z[i]<'0'||z[i]>'9')return 0;int zh=(z[1]-'0')*10+z[2]-'0',zm=(z[3]-'0')*10+z[4]-'0';if(zh>23||zm>59)return 0;offset=(zh*60+zm)*60*(z[0]=='-'?-1:1);}
 else if(z=="GMT"||z=="UTC"||z=="UT"||z=="Z")offset=0;
 else if(z=="EST")offset=-18000;else if(z=="EDT")offset=-14400;else if(z=="CST")offset=-21600;
 else if(z=="CDT"||z=="MST")offset=z=="CDT"?-18000:-25200;else if(z=="MDT"||z=="PST")offset=z=="MDT"?-21600:-28800;else if(z=="PDT")offset=-25200;else return 0;
 int y=year-(mon<=2);int era=y/400;unsigned yoe=y-era*400;unsigned doy=(153*(mon+(mon>2?-3:9))+2)/5+day-1;unsigned doe=yoe*365+yoe/4-yoe/100+doy;
 return ((int64_t)era*146097+doe-719468)*86400+h*3600+m*60+sec-offset;
}
struct Presence {
 std::string held;uint32_t lastSeen=0;
 bool seen(const std::string& value,uint32_t now){bool changed=held!=value;held=value;lastSeen=now;return changed;}
 void absent(uint32_t now){if((uint32_t)(now-lastSeen)>=600)held.clear();}
};
}
