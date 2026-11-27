from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/core/classic.cpp').read_text()
read=s[s.index('bool readEpisode('):s.index('bool episodesFor(')]
latest=s[s.index('bool latestPodcast('):s.index('// Keep the normal reader timeout')].replace('.isEmpty()', '.empty()')
include=base/'libraries/ArduinoJson/src'
if not include.exists():include=Path(__file__).resolve().parents[1]/'libraries/ArduinoJson/src'
stub=r'''#include <ArduinoJson.h>
#include <fstream>
#include <memory>
#include <cassert>
#include <string>
#include "rfid_helpers.h"
using String=std::string;
String fixture,message,played;bool refreshOK=true,resumed=false;int refreshed=0;
constexpr int CONNECTED=1;struct {int status=CONNECTED;}network;
void delay(int){}
struct File{std::shared_ptr<std::ifstream> f;File(const String&p):f(std::make_shared<std::ifstream>(p)){}operator bool()const{return f->is_open();}int available(){return f->peek()!=EOF;}int peek(){return f->peek();}int read(){return f->get();}size_t readBytes(char*b,size_t n){f->read(b,n);return f->gcount();}void close(){f->close();}};
struct {File open(const String&){return File(fixture);}}sdman;
bool refreshFeed(const String&){++refreshed;return refreshOK;}
bool playEpisode(const String&,const String& id,bool resume){played=id;resumed=resume;return true;}
'''
test=r'''
int main(int argc,char**argv){fixture=argv[1];
 {std::ofstream f(fixture);f<<R"({"id":"old","date":"01 Oct 2026 12:00:00 +0000"})"<<"\n"<<R"({"id":"new","date":"02 Nov 2026 00:00:00 +0200"})"<<"\n"<<R"({"id":"newest","date":"01 Nov 2026 23:00:00 +0000"})"<<"\n";}
 assert(latestPodcast("p",true)&&played=="newest"&&resumed&&refreshed==1);
 assert(latestPodcast("p",false)&&!resumed&&refreshed==2);
 refreshOK=false;played="";assert(!latestPodcast("p",true)&&played.empty());refreshOK=true;
 network.status=0;int n=refreshed;assert(!latestPodcast("p",true)&&refreshed==n);network.status=CONNECTED;
 {std::ofstream f(fixture);f<<R"({"id":"first","date":""})"<<"\n"<<R"({"id":"second","date":"invalid"})"<<"\n";}assert(latestPodcast("p",true)&&played=="first");
 {std::ofstream f(fixture);}assert(!latestPodcast("p",true));
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+read+latest+test)
 subprocess.run(['clang++','-std=c++17','-I'+str(include),'-I'+str(base/'yoRadio/src/core'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test'),str(p/'index.jsonl')],check=True)
print('Actual latestPodcast flow (String adapted for host): unsorted dates/timezones, refresh each start, resume flag, offline/failure/empty index and undated fallback passed.')
