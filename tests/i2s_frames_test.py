from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
audio=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
method=audio[audio.index('bool Audio::playChunk()'):audio.index('\n/*',audio.index('bool Audio::playChunk()'))]
stub=r'''
#include <cassert>
#include <vector>
#include <cstdint>
#include <cstring>
using std::size_t;
#define log_e(...)
enum{ESP_OK=0, LEFTCHANNEL=0, RIGHTCHANNEL=1};
using i2s_port_t=int;using esp_err_t=int;
std::vector<uint8_t> out;
uint32_t millis(){return 123;}
unsigned calls=0,limit=256;
int i2s_write(int,const uint8_t*p,size_t n,size_t*w,int){calls++;*w=std::min(n,size_t(limit));out.insert(out.end(),p,p+*w);return 0;}
struct Audio{
 uint32_t m_lastAudioOutput=0;
 int bits=16,channels=2,m_curSample=0,m_validSamples=0,m_i2s_num=0;
 bool m_f_running=true,m_f_forceMono=false;int16_t m_outBuff[514];
 int getBitsPerSample(){return bits;}int getChannels(){return channels;}void stopSong(){}
 uint32_t prepareSample(int16_t s[2]){return uint16_t(s[0])|(uint32_t(uint16_t(s[1]))<<16);}
 bool playChunk();
};
'''
test=r'''
int main(){for(int bits:{8,16})for(int ch:{1,2})for(bool mono:{false,true})for(unsigned maxWrite:{17,256}){
 Audio a; a.bits=bits;a.channels=ch;a.m_f_forceMono=mono;a.m_validSamples=257;
 limit=maxWrite;calls=0;out.clear();
 for(unsigned i=0;i<514;++i)a.m_outBuff[i]=int16_t(i*137);
 std::vector<uint32_t> expected;
 for(int i=0;i<257;i++){int packed=uint16_t(a.m_outBuff[i]);
 auto pair=[&](int l,int r){if(mono)l=r=(l+r)/2;expected.push_back(uint16_t(l)|(uint32_t(uint16_t(r))<<16));};
 if(bits==16)pair(a.m_outBuff[i*ch],a.m_outBuff[i*ch+ch-1]);
 else if(ch==2)pair(packed&255,packed>>8);
 else{pair(packed&255,packed&255);pair(packed>>8,packed>>8);}
 }
 assert(a.playChunk());assert(a.m_lastAudioOutput==123);assert(out.size()==expected.size()*4&&!memcmp(out.data(),expected.data(),out.size()));
 if(limit==256)assert(calls==(expected.size()+63)/64);
 a.m_f_running=false;a.m_lastAudioOutput=0;a.m_validSamples=1;assert(a.playChunk());assert(a.m_lastAudioOutput==0);
 }
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'t.cpp').write_text(stub+method+test)
 subprocess.run(['clang++','-std=c++17',str(p/'t.cpp'),'-o',str(p/'t')],check=True)
 subprocess.run([str(p/'t')],check=True)
print('PCM output byte-exact for 8/16-bit mono and stereo, forced mono, partial writes and final partial batch.')
