from pathlib import Path
import subprocess,tempfile
s=(Path(__file__).resolve().parents[1]/'yoRadio/src/core/classic.cpp').read_text()
code=s[s.index('bool removeTree('):s.index('\nvoid updateRefs')]
stub=r'''
#include <map>
#include <memory>
#include <string>
#include <cassert>
using String=std::string;
std::map<String,bool> entries;int opened=0,peak=0;
struct Handle{String path;Handle(String p):path(p){++opened;peak=std::max(peak,opened);}~Handle(){--opened;}};
struct File{std::shared_ptr<Handle> h;
 File(){}File(String p){if(entries.count(p)&&opened<5)h=std::make_shared<Handle>(p);}
 operator bool(){return bool(h);}bool isDirectory(){return entries[h->path];}void close(){h.reset();}
 String name(){return h->path.substr(h->path.rfind('/')+1);}
 File openNextFile(){String prefix=h->path+"/";for(auto item:entries){if(item.first.find(prefix)==0 && item.first.find('/',prefix.size())==String::npos)return File(item.first);}return File();}
};
struct FS{File open(String p){return File(p);}bool remove(String p){return entries.erase(p);}bool rmdir(String p){for(auto item:entries)if(item.first.find(p+"/")==0)return false;return entries.erase(p);}}sdman;
void delay(int){}
'''
test=r'''
int main(){String p="/books";entries[p]=true;for(int n=0;n<9;n++){entries[p+"/track.mp3"]=false;p+="/folder";entries[p]=true;}
 assert(removeTree("/books"));assert(entries.empty()&&opened==0&&peak<=2);
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Nested folder removal: nine levels with a five-handle filesystem limit, peak two handles, no leaks.')
