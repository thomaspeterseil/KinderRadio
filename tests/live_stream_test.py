from pathlib import Path
import tempfile, subprocess
base=Path(__file__).resolve().parents[1]
source=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
start=source.index('void Audio::processWebStream()')
code=source[start:source.index('\n}',start)+2]
stub=r'''
#include <string>
#include <algorithm>
#include <cassert>
#include <cstdint>
using std::min; using std::max;using std::size_t;
uint32_t now;uint32_t millis(){return now;}
#define AUDIO_INFO(...)
struct Client{std::string header;int read(){if(!pending||header.empty())return -1;--pending;int c=header[0];header.erase(0,1);return c;}uint32_t pending=0;size_t packetLimit=UINT32_MAX;uint32_t available(){return pending;}int read(uint8_t*,size_t n){assert(n<=pending);n=min(n,packetLimit);pending-=n;return n;}};
struct Audio{
    Client client;Client* _client=&client;
    struct Buffer{size_t cap=12000,filled=0;size_t bufferFilled(){return filled;}size_t freeSpace(){return cap-filled;}size_t writeSpace(){return cap-filled;}
    size_t getMaxBlockSize(){return 1600;}uint8_t* getWritePtr(){return nullptr;}void bytesWritten(size_t n){filled+=n;assert(filled<=cap);}}InBuff;
    unsigned liveUnderruns=0,liveTargetBytes=0,streamCapacity=0,streamBuffered=0,streamTarget=0;bool m_f_firstCall=true,m_f_chunked=false,m_f_metadata=false;
    uint32_t m_metacount=0,m_metaint=0;int AUDIO_DATA=1,m_lastHost=0,played=0,reconnects=0;
    int getDatamode(){return AUDIO_DATA;}int readMetadata(uint32_t,bool=false){return 0;}uint32_t chunkedDataTransfer(uint8_t*){return 4096;}
    void playAudioData(){assert(InBuff.filled>=1600);InBuff.filled-=800;played++;}
    void setConnectionError(const char*){} void stopSong(){reconnects++;m_f_firstCall=true;}
    void processWebStream();
    void tick(int bytes){client.pending+=bytes;processWebStream();}
};
'''
test=r'''
int main(){Audio a;a.tick(2000);assert(a.played==0);a.tick(7000);assert(a.played==1);
while(a.InBuff.filled>=1600)a.tick(0);
a.tick(0);int before=a.played;a.tick(2600);assert(a.played==before);
a.tick(6500);assert(a.played==before+1);
while(a.InBuff.filled>=1600)a.tick(0);
for(int i=0;i<200005;i++)a.tick(0);assert(a.reconnects==0);
now=14999;a.tick(0);assert(a.reconnects==0);now=15000;a.tick(0);assert(a.reconnects==1);
assert(a.liveUnderruns==2);
Audio frag;frag.m_f_chunked=true;
frag.client.header="2";frag.tick(1);assert(frag.InBuff.filled==0 && frag.reconnects==0);
frag.client.header="0;ext\r\n";frag.tick(7+32);assert(frag.InBuff.filled==32 && frag.reconnects==0);
Audio small;small.InBuff.cap=2100;small.tick(1600);assert(small.played==1);
Audio big;big.InBuff.cap=100000;big.tick(65535);assert(big.played==0);big.tick(1);assert(big.played==1);
for(int i=0;i<80;i++)big.tick(0);
big.tick(0);assert(big.liveUnderruns==1 && big.streamTarget==75000);
big.tick(65000);assert(big.InBuff.filled>=65000 && big.liveUnderruns==1);
int resumed=big.played;big.tick(10000);assert(big.played==resumed+1);
// 800 bytes per 25 ms = 256 kbit/s. A sender delivers 1.5 seconds in a burst.
Audio jitter;jitter.InBuff.cap=280000;jitter.client.packetLimit=1400;
for(int i=0;i<600;i++){now+=25;jitter.tick(i%60==0?48000:0);}
assert(jitter.played>530 && jitter.liveUnderruns==0);

}
'''
with tempfile.TemporaryDirectory() as td:
    d=Path(td);(d/'main.cpp').write_text(stub+code+test)
    subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(d/'main.cpp'),'-o',str(d/'check')],check=True)
    subprocess.run([str(d/'check')],check=True)
print('Actual processWebStream with simulated transport and decoder: startup reserve, starvation/refill, bounded thresholds, stalls handed to the bounded controller (no internal reconnect) passed.')
