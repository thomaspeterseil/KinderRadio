from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
a=s.index('uint16_t Audio::readMetadata');code=s[a:s.index('\n}',a)+2]
a=s.index('bool Audio::latinToUTF8');code+='\n'+s[a:s.index('\n}',a)+2]
stub=r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
using std::min;
#define log_i(...)
#define AUDIO_INFO(...)
struct Client{std::deque<uint8_t> bytes;int read(){if(bytes.empty())return -1;int b=bytes.front();bytes.pop_front();return b;}
 int read(uint8_t*p,size_t n){int done=0;while(n--&&!bytes.empty())p[done++]=read();return done;}};
struct Audio{Client client;Client*_client=&client;uint32_t m_metacount=0,m_metaint=128;char chbuf[640];bool m_f_Log=false;
 std::string title;bool latinToUTF8(char*,size_t);int indexOf(char*,const char*,int){return -1;}void showstreamtitle(const char*s){title=s;}
 uint16_t readMetadata(uint16_t,bool=false);};
'''
test=r'''
int main(){Audio conv;char full[3]={char(0xe4),120,0};assert(!conv.latinToUTF8(full,3));
for(int units:{0,1,32,40,255}){
 Audio a;a.readMetadata(0,true);auto &wire=a.client.bytes;
 wire.push_back(units);for(int i=0;i<units*16;i++)wire.push_back('a');
 wire.push_back(0xff);
 for(unsigned i=0;!a.m_metacount;i++){
  assert(i<5000);assert(a.readMetadata(i%3+1)>0);
 }
 assert(wire.size()==1&&wire.front()==0xff);
 assert(a.title.size()==std::min(units*16,639));
}}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'t.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-funsigned-char','-std=c++17','-fsanitize=address,undefined',str(p/'t.cpp'),'-o',str(p/'t')],check=True)
 subprocess.run([str(p/'t')],check=True)
print('ICY metadata consumed byte-exact through 4080 bytes in 1–3-byte fragments. Next audio byte preserved.')
