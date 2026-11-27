from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/core/classic.cpp').read_text()
a=s.index('void pollProgressive(){');b=s.index('\nString text(',a);code=s[a:b]
stub=r'''
#include <vector>
#include <string>
#include <memory>
#include <atomic>
#include <cassert>
#include <algorithm>
#include "progressive_policy.h"
struct String:std::string{using std::string::string;String(std::string s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){};};uint32_t now=0;uint32_t millis(){return now;}
struct Stream{std::vector<uint8_t> data;size_t at=0,visible=0;int available(){return visible-at;}int read(uint8_t*b,size_t n){n=std::min(n,visible-at);std::copy_n(data.data()+at,n,b);at+=n;return n;}};
struct HTTP{Stream stream;bool online=true;Stream*getStreamPtr(){return &stream;}bool connected(){return online;}void end(){online=false;}};
struct Output{explicit operator bool()const{return true;}std::vector<uint8_t> data;bool fail=false;size_t write(const uint8_t*p,size_t n){if(fail)return 0;data.insert(data.end(),p,p+n);return n;}void close(){}void flush(){}};
struct Entry{String title,path;bool local;String resumePath;};std::vector<Entry> queue;size_t current=0;
struct ProgressiveJob{uint8_t sdFailures=0,networkRetries=0;uint32_t sdRetryAt=0,networkRetryAt=0;Output output;HTTP http;HTTP& transport(){return http;}String temp="part",finalPath="final",title="Podcast";uint32_t received=0,published=0,total=200000,resumeAt=0,lastData=0;bool resume=false,started=false;};
bool reconnectOK=false;int pendingPolls=0;int reconnects=0;int reconnectPodcast(ProgressiveJob&j){if(pendingPolls){--pendingPolls;return 0;}++reconnects;if(reconnectOK){j.http.online=true;j.http.stream.visible=j.total;j.lastData=millis();}return reconnectOK?1:-1;}
unsigned sdRefreshRetries=0;std::unique_ptr<ProgressiveJob> progressive;bool downloadCancel=false,downloadBusy=true,progressivePlaying=false,progressiveWaiting=false,active=false,menuOpen=true;uint32_t downloadBytes=0;int downloadPhase=2,stage=0,starts=0;String message;
struct{bool failRename=false;bool rename(const String&,const String&){return !failRename;}}sdman;
struct{bool growing=false,failPublish=false,failFinish=false;uint32_t published=0;bool growingFileActive(){return growing;}bool publishGrowingFile(uint32_t n){published=n;return !failPublish;}bool finishGrowingFile(const char*){if(!failFinish)growing=false;return !failFinish;}bool beginGrowingFile(decltype(sdman)&,const char*,uint32_t n,uint32_t){growing=true;published=n;return true;}bool growingFileWaiting(){return false;}}player;
struct{void putRequest(int,int){}}display;const int NEWMODE=0,PLAYER=0;
void setMediaStage(int n){stage=n;}void halt(){progressive.reset();active=false;downloadBusy=false;progressivePlaying=false;queue.clear();player.growing=false;}
void failProgressive(const String&e){halt();message=e;stage=8;}
bool startEntry(int,bool){active=true;++starts;return true;}
'''
test=r'''
void setup(uint32_t n=200000){reconnectOK=false;pendingPolls=0;reconnects=0;sdRefreshRetries=0;progressive.reset(new ProgressiveJob);auto&j=*progressive;j.total=n;j.http.stream.data.resize(n);for(size_t i=0;i<n;i++)j.http.stream.data[i]=i%251;j.http.stream.visible=n;downloadCancel=false;downloadBusy=true;active=false;player.growing=false;player.failPublish=false;player.failFinish=false;now=0;stage=0;starts=0;queue.clear();}
void tick(){now+=1000;pollProgressive();}
int main(){
 setup();for(int i=0;i<31;i++)tick();assert(progressive&&!progressive->started&&starts==0);tick();assert(progressive->started&&progressivePlaying&&starts==1&&downloadBytes<200000);
 while(progressive)tick();assert(!downloadBusy&&queue[0].path=="final"&&active&&starts==1);
 setup(10000);while(progressive)tick();assert(starts==1&&queue[0].path=="final");
 setup();progressive->resumeAt=100000;for(int i=0;i<64;i++)tick();assert(!progressive->started);while(progressive&&!progressive->started)tick();assert(progressive&&progressive->received>=165536);
 setup();downloadCancel=true;tick();assert(!progressive&&stage==9&&!active);
 setup();progressive->output.fail=true;tick();assert(!progressive&&stage==8);
 setup();progressive->http.stream.visible=1000;progressive->http.online=false;tick();assert(progressive&&progressive->networkRetries==1);while(progressive)tick();assert(stage==8&&reconnects==3);
 setup();progressive->http.stream.visible=0;now=30001;tick();assert(progressive&&progressive->networkRetries==1);while(progressive)tick();assert(stage==8&&reconnects==3);
 setup();for(int i=0;i<32;i++)tick();player.failPublish=true;for(int i=0;i<40&&progressive;i++)tick();assert(!progressive&&stage==8);
 setup();for(int i=0;i<32;i++)tick();player.failFinish=true;while(progressive)tick();assert(stage==8&&!active&&sdRefreshRetries==3);
 setup();progressive->http.stream.visible=1000;progressive->http.online=false;tick();reconnectOK=true;pendingPolls=10;for(int i=0;i<10;i++)tick();assert(progressive&&reconnects==0);while(progressive)tick();assert(active&&starts==1&&reconnects==1);
 setup();for(int i=0;i<32;i++)tick();player.failPublish=true;for(int i=0;i<16;i++)tick();assert(progressive&&sdRefreshRetries==1);player.failPublish=false;while(progressive)tick();assert(active&&starts==1);

}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'check.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-I'+str(base/'yoRadio/src/core'),str(p/'check.cpp'),'-o',str(p/'check')],check=True)
 subprocess.run([str(p/'check')],check=True)
print('Actual download poll: early start, one start, completed handover, short files, resume threshold, cancel, disconnect, timeout, disk/read/finalization failure passed (host mocks; ASan/UBSan).')
