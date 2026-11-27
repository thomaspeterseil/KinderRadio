from pathlib import Path
import tempfile,subprocess
s=(Path(__file__).resolve().parents[1]/'yoRadio/src/core/classic.cpp').read_text()
a=s.index(' if(active&&!player.isRunning()&&player.status()==STOPPED)');b=s.index(' unsigned previousPlayback=',a)
code=r'''
#include <string>
#include <vector>
#include <cassert>
#include <cstdint>
struct String:std::string{using std::string::string;String(std::string s):std::string(s){}bool isEmpty(){return empty();}};
constexpr int STOPPED=0;struct{bool running=false;bool isRunning(){return running;}int status(){return STOPPED;}String lastConnectionError(){return "connection lost";}}player;
struct{struct{const char*title="Stopped";}station;void setTitle(const char*){}}config;
struct Entry{bool local=false;};std::vector<Entry> queue{{false}};size_t current=0;bool active=true,startOK=true;
String message;unsigned streamRetryCount=0,retryView=0,attempts=0;uint32_t now=100,streamRetryAt=0;uint32_t millis(){return now;}
bool startEntry(size_t,bool){++attempts;active=startOK;player.running=startOK;return startOK;}
void tick(){
'''+s[a:b]+r'''
}
int main(){tick();assert(streamRetryCount==1&&attempts==0);now+=999;tick();assert(attempts==0);now++;tick();assert(attempts==1&&active);
player.running=false;tick();assert(streamRetryCount==2);now+=2000;tick();assert(attempts==2);
player.running=false;tick();assert(streamRetryCount==3);now+=3000;tick();assert(attempts==3);
player.running=false;tick();assert(!active&&!streamRetryAt);now+=60000;tick();assert(attempts==3);
// Immediate start failures also exhaust the same budget, never a tight loop.
active=true;streamRetryCount=0;attempts=0;startOK=false;tick();for(int i=0;i<20;i++){now+=1000;tick();}assert(attempts==3&&!streamRetryAt);
// Local-file errors are handled in the SD reader, never restarted as a stream.
queue[0].local=true;active=true;streamRetryCount=0;attempts=0;tick();assert(!streamRetryAt&&attempts==0);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'t.cpp'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Actual stream recovery: 1/2/3-second backoff, at most three retries including immediate failures; no accidental local-file restart.')
