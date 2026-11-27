from pathlib import Path
import subprocess, tempfile
base = Path(__file__).resolve().parents[1]
audio = (base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
parser = audio[audio.index('struct StreamEndpoint'):audio.index('bool Audio::connecttohost')]
shim = r'''
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <cassert>
struct String:std::string {
 using std::string::string; String(std::string s):std::string(s){}
 String substring(int a,int b)const{return substr(a,b-a);}
 int indexOf(char c)const{return int(find(c));}
 void remove(int a){erase(a);}
 bool isEmpty()const{return empty();}
 void replace(const char*a,const char*b){size_t i=0;while((i=find(a,i))!=npos){std::string::replace(i,strlen(a),b);i+=strlen(b);}}
};
'''
main = r'''
int main(){
 StreamEndpoint e;
 assert(e.parse("example.org:8012/a:1?token=x:y z",false));
 assert(e.hostname=="example.org" && e.authority=="example.org:8012" && e.port==8012 && e.path=="/a:1?token=x:y%20z");
 assert(e.parse("example.org?key=1#fragment",true) && e.port==443 && e.path=="/?key=1");
 assert(e.parse("example.org:80",true) && e.port==80 && e.path=="/");
 assert(!e.parse("example.org:65536/a",false) && !e.parse("example.org:abc",false));
 assert(!e.parse("example.org/x\r\nheader",false));
}
'''
with tempfile.TemporaryDirectory() as folder:
 path = Path(folder)
 (path/'test.cpp').write_text(shim+parser+main)
 subprocess.run(['clang++','-std=c++17',str(path/'test.cpp'),'-o',str(path/'test')],check=True)
 subprocess.run([str(path/'test')],check=True)
print('Stream endpoint regression cases passed.')
