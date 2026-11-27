from pathlib import Path
import tempfile,subprocess
s=(Path(__file__).resolve().parents[1]/'yoRadio/src/audioI2S/Audio.cpp').read_text()
a=s.index('bool Audio::parseHttpResponseHeader()');b=s.index('        if(m_f_Log)',a)
# Exercise the actual incremental line reader with simple header consumers.
code=s[a:b]+r'''
 if(std::string(rhl)=="Content-Type: audio/mpeg")ct_seen=true;
 ++linesSeen;
 }
 return false;
 exit:failed=true;return false;
 lastToDo:finished=true;return true;
}
'''
stub=r'''
#include <string>
#include <cstdint>
#include <cassert>
#define AUDIO_ERROR(...)
unsigned now=0;unsigned millis(){return now;}
constexpr unsigned HEADER_TIMEOUT=5000,HTTP_RESPONSE_HEADER=1;
struct Client{std::string data;int available(){return data.size();}int read(){if(data.empty())return -1;int c=data[0];data.erase(0,1);return c;}};
struct Audio{Client client;Client*_client=&client;char m_headerLine[1536];size_t m_headerLength=0;unsigned m_headerStarted=0;bool m_headerContentType=false,m_headerRedirect=false,failed=false,finished=false;int linesSeen=0;
 int getDatamode(){return HTTP_RESPONSE_HEADER;}bool parseHttpResponseHeader();};
'''
test=r'''
int main(){
 Audio a;std::string header="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-Metaint: 8192\r\n\r\n";
 for(char c:header){a.client.data+=c;now+=2;a.parseHttpResponseHeader();assert(!a.failed);}
 assert(a.finished&&a.linesSeen==3);
 Audio stalled;stalled.client.data="HTTP/1.1 200";stalled.parseHttpResponseHeader();assert(!stalled.failed);now=5001;stalled.parseHttpResponseHeader();assert(stalled.failed);
 now=0;Audio empty;empty.parseHttpResponseHeader();assert(!empty.finished&&!empty.failed);
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('HTTP header reader: byte-wise fragmentation, multiple lines, empty poll and deadline; no busy waiting.')
