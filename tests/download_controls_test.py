from pathlib import Path
import subprocess,tempfile
s=(Path(__file__).resolve().parents[1]/'yoRadio/src/core/classic.cpp').read_text()
def method(name):
 a=s.index(name); b=s.index('{',a); depth=1;i=b+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
code=r'''
bool uploadInProgress=false,uploadCancel=false;
#include <atomic>
bool progressivePlaying=false;
#include <vector>
#include <cassert>
std::atomic<bool> downloadBusy{false},downloadCancel{false},menuOpen{true};
std::atomic<bool> playbackClickPending{false};int streamRetryAt=0;bool active=false,menuClickPending=false;int guard=1,locks=0,actions=0,current=0;std::atomic<unsigned> encoderClicks{0};
const int portMAX_DELAY=0;std::vector<int> queue;
void xSemaphoreTake(int,int){++locks;}void xSemaphoreGive(int){--locks;}
bool closeAdminQR(){return false;}
void halt(){++actions;}void startEntry(int,bool){++actions;}
'''+method('bool classicClick()')+r'''
int main(){assert(classicClick());assert(menuClickPending&&actions==0&&locks==0);
menuClickPending=false;downloadBusy=true;assert(classicClick());assert(downloadCancel&&!menuClickPending&&locks==0&&actions==0);
downloadBusy=false;menuOpen=false;active=true;assert(classicClick());assert(actions==0&&playbackClickPending);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Actual encoder click: menu action deferred; download cancel avoids locked guard; playback toggle deferred to the owning loop.')
