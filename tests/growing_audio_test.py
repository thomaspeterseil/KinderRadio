from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
def extract(signature):
 a=s.index(signature);b=s.index('{',a);n=1;i=b+1
 while n:n+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
methods='\n'.join(extract(x) for x in ['bool Audio::beginGrowingFile(', 'bool Audio::publishGrowingFile(', 'bool Audio::finishGrowingFile(', 'void Audio::processLocalFile()', 'uint32_t Audio::getFileSize()'])
stub=r'''
#include <vector>
#include <map>
#include <memory>
#include <string>
#include <atomic>
#include <cassert>
#include <cstring>
#include <algorithm>
#include <cstdint>
#include "progressive_policy.h"
using String=std::string;
int failReads=0;uint32_t now=1;uint32_t millis(){return now;}
#define AUDIO_INFO(...) ((void)0)
#define log_i(...) ((void)0)
#define CODEC_MP3 1
#define CODEC_AAC 2
#define CODEC_M4A 3
#define CODEC_FLAC 4
#define AUDIO_LOCALFILE 1
#define ST_NONE 0
int eof=0;void ended(const char*){++eof;}auto audio_eof_mp3=&ended;
void MP3Decoder_FreeBuffers(){}void AACDecoder_FreeBuffers(){}void FLACDecoder_FreeBuffers(){}void FLACDecoderReset(){}
struct File{std::shared_ptr<std::vector<uint8_t>> data;size_t at=0,limit=0;bool opened=false;
 explicit operator bool()const{return opened;}void close(){opened=false;}size_t position(){return at;}size_t size(){return limit;}
 bool seek(size_t p){if(p>limit)return false;at=p;return true;}const char*name(){return "episode.mp3";}
 int read(uint8_t*b,size_t n){assert(opened);if(failReads){--failReads;return 0;}n=std::min(n,limit-at);std::copy_n(data->data()+at,n,b);at+=n;return n;}
};
namespace fs{struct FS{std::map<String,std::shared_ptr<std::vector<uint8_t>>> files;bool failRename=false;int failOpen=0;
 File open(const char*p){if(failOpen){--failOpen;return {};}if(!files.count(p))return {};auto d=files[p];return {d,0,d->size(),true};}
 bool rename(const char*a,const char*b){if(failRename||!files.count(a)||files.count(b))return false;files[b]=files[a];files.erase(a);return true;}
};}
struct Buffer{uint8_t data[1600];size_t filled=0;uint8_t*getWritePtr(){return data+filled;}uint8_t*getReadPtr(){return data;}size_t writeSpace(){return sizeof(data)-filled;}size_t bufferFilled(){return filled;}size_t getMaxBlockSize(){return sizeof(data);}void bytesWritten(size_t n){filled+=n;}void bytesWasRead(size_t n){assert(n<=filled);memmove(data,data+n,filled-n);filled-=n;}void resetBuffer(){filled=0;}};
struct Audio{uint8_t m_readFailures=0;uint32_t m_readRetryAt=0,sdReadRetries=0;void setConnectionError(const char*){}File audiofile;fs::FS*m_growingFS=nullptr;String m_growingPath;uint32_t m_growingPublished=0,m_growingExpected=0,m_file_size=0,m_resumeFilePos=0,m_audioDataStart=0,m_avr_bitrate=128000,m_contentlength=0,m_bytesNotDecoded=0;float m_audioCurrentTime=0;
 std::atomic<bool> m_growingWaiting{false};bool m_f_running=true,m_f_firstCall=true,m_f_Log=false,m_f_loop=false;int m_codec=CODEC_MP3,m_controlCounter=100,m_streamType=0;Buffer InBuff;std::vector<uint8_t> decoded;
 int getDatamode(){return AUDIO_LOCALFILE;}uint32_t getFilePos(){return audiofile.position();}uint32_t getFileSize();bool setFilePos(uint32_t p){return audiofile.seek(p);}int readAudioHeader(int){return 0;}int sendBytes(uint8_t*p,size_t n){decoded.insert(decoded.end(),p,p+n);return n;}void playI2Sremains(){}void stopSong(){m_f_running=false;audiofile.close();}
 bool growingFileActive(){return m_growingFS!=nullptr;}bool beginGrowingFile(fs::FS&,const char*,uint32_t,uint32_t);bool publishGrowingFile(uint32_t);bool finishGrowingFile(const char*);void processLocalFile();
};
'''
test=r'''
int main(){
 assert(KinderProgressive::readable(100,50,1600)==0);
 assert(!KinderProgressive::ready(65535,200000,0)&&KinderProgressive::ready(65536,200000,0));
 assert(!KinderProgressive::ready(131072,200000,100000));
 assert(KinderProgressive::ready(200000,200000,100000));
 fs::FS fs;auto data=std::make_shared<std::vector<uint8_t>>(64000);for(size_t i=0;i<data->size();++i)(*data)[i]=i%251;fs.files["part.mp3"]=data;
 Audio a;a.audiofile=fs.open("part.mp3");a.m_contentlength=128000;assert(a.beginGrowingFile(fs,"part.mp3",64000,128000));assert(a.getFileSize()==128000);
 for(int i=0;i<100;++i)a.processLocalFile();assert(a.m_f_running&&eof==0&&a.m_growingWaiting&&a.decoded.size()==64000);
 // Reopen the cached-size reader only after data was published; a small refill is not enough.
 data->resize(65000);for(size_t i=64000;i<data->size();++i)(*data)[i]=i%251;fs.failOpen=1;auto oldPos=a.audiofile.position();assert(!a.publishGrowingFile(65000));assert(a.audiofile&&a.audiofile.position()==oldPos&&a.m_growingPublished==64000);assert(a.publishGrowingFile(65000));a.processLocalFile();assert(a.decoded.size()==64000);
 data->resize(96000);for(size_t i=65000;i<data->size();++i)(*data)[i]=i%251;assert(a.publishGrowingFile(96000));for(int i=0;i<100;++i)a.processLocalFile();assert(a.decoded.size()==96000&&a.m_f_running&&eof==0);
 assert(!a.finishGrowingFile("final.mp3"));assert(!a.publishGrowingFile(90000));assert(!a.publishGrowingFile(128001));
 data->resize(128000);for(size_t i=96000;i<data->size();++i)(*data)[i]=i%251;assert(a.publishGrowingFile(128000));fs.failRename=true;assert(!a.finishGrowingFile("final.mp3"));assert(a.audiofile);for(int i=0;i<150;i++)a.processLocalFile();assert(a.m_f_running&&eof==0&&a.growingFileActive());fs.failRename=false;fs.failOpen=1;assert(!a.finishGrowingFile("final.mp3"));assert(a.audiofile&&a.m_growingPath=="final.mp3");assert(a.finishGrowingFile("final.mp3"));assert(!fs.files.count("part.mp3")&&fs.files.count("final.mp3"));
 for(int i=0;i<100;++i)a.processLocalFile();assert(!a.m_f_running&&eof==1&&a.decoded==*data);
 // Resume from a nonzero offset survives repeated handle refreshes.
 eof=0;Audio b;fs.files["resume.mp3"]=data;b.audiofile=fs.open("resume.mp3");b.m_resumeFilePos=32000;b.m_contentlength=128000;assert(b.beginGrowingFile(fs,"resume.mp3",64000,128000));for(int i=0;i<100;++i)b.processLocalFile();assert(b.decoded.size()==32000&&eof==0);assert(b.publishGrowingFile(128000));assert(b.finishGrowingFile("resumed.mp3"));for(int i=0;i<100;++i)b.processLocalFile();assert(b.decoded==std::vector<uint8_t>(data->begin()+32000,data->end())&&eof==1);
 eof=0;Audio c;c.audiofile=fs.open("resumed.mp3");c.m_contentlength=128000;c.processLocalFile();failReads=2;
 c.processLocalFile();assert(c.m_f_running&&c.sdReadRetries==1&&eof==0);now+=1000;c.processLocalFile();assert(c.sdReadRetries==2);now+=1000;
 for(int i=0;i<200;++i)c.processLocalFile();assert(eof==1&&c.decoded==*data);
 eof=0;Audio d;d.audiofile=fs.open("resumed.mp3");d.m_contentlength=128000;d.processLocalFile();failReads=4;
 for(int i=0;i<4;++i){now+=1000;d.processLocalFile();}assert(!d.m_f_running&&eof==0&&d.sdReadRetries==3);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'check.cpp').write_text(stub+methods+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-I'+str(base/'yoRadio/src/core'),str(p/'check.cpp'),'-o',str(p/'check')],check=True)
 subprocess.run([str(p/'check')],check=True)
print('Actual growing-file reader: cached sizes, underflow/refill, no premature EOF, byte-exact handover and resume passed (ASan/UBSan; decoder/FS simulated).')
