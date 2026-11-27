from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/core/classic.cpp').read_text();methods=s[s.index('bool readEpisode('):s.index('bool playEpisode(')]
include=base/'libraries/ArduinoJson/src'
if not include.exists():include=Path(__file__).resolve().parents[1]/'libraries/ArduinoJson/src'
stub=r'''
#include <ArduinoJson.h>
#include <cassert>
#include <fstream>
#include <memory>
#include <string>
using String=std::string;
std::string fixture;
struct File {
 std::shared_ptr<std::ifstream> f;
 explicit File(const std::string&p):f(std::make_shared<std::ifstream>(p)){}
 operator bool()const{return f->is_open();}
 int available(){return f->peek()!=EOF;}int peek(){return f->peek();}int read(){return f->get();}
 size_t readBytes(char*b,size_t n){f->read(b,n);return f->gcount();}
};
struct {File open(const String&){return File(fixture);}}sdman;
bool sdReady(){return true;}
'''
test=r'''
int main(int argc,char**argv){fixture=argv[1];{std::ofstream f(fixture);for(int i=0;i<314;i++)f<<"{\"id\":\""<<i<<"\",\"title\":\"Episode "<<i<<"\"}\n";}
 JsonDocument d;bool more=false;
 assert(episodesFor("feed",d,0,&more)&&d.size()==25&&more&&d[0]["id"]=="0");
 assert(episodesFor("feed",d,25,&more)&&d.size()==25&&more&&d[0]["id"]=="25");
 assert(episodesFor("feed",d,300,&more)&&d.size()==14&&!more&&d[13]["id"]=="313");
 assert(findEpisode("feed","313",d)&&d["title"]=="Episode 313");assert(!findEpisode("feed","missing",d));
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+methods+test)
 subprocess.run(['clang++','-std=c++17','-I'+str(include),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test'),str(p/'index.jsonl')],check=True)
print('Actual episode paging/lookup functions: 314 records, pages 0/25/300, lookup of final episode passed.')
