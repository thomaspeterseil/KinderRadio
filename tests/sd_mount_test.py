from pathlib import Path
import subprocess,tempfile
source=(Path(__file__).resolve().parents[1]/'yoRadio/src/core/sdmanager.cpp').read_text()
method=source[source.index('bool SDManager::start(){'):source.index('\nvoid SDManager::stop()')]
stub=r'''
#include <cassert>
#include <cstdint>
#include <vector>
#include <cstring>
#define SDSPISPEED 20000000UL
#define SD_SPIPINS 3,4,2
#define SDC_CS 1
#define OUTPUT 1
#define HIGH 1
void pinMode(int,int){} void digitalWrite(int,int){} void delay(int){}
struct {template<typename... T> void printf(const char*,T...) {}} Serial;
struct {int resets=0;void end(){++resets;}void begin(int s,int i,int o,int c){assert(s==3&&i==4&&o==2&&c==1);}} SDREALSPI;
struct File {bool ok;operator bool()const{return ok;}bool isDirectory(){return ok;}void close(){}};
struct SDManager {
 bool ready=false;uint32_t mountFrequency=0;uint8_t mountAttempts=0;const char* mountError="not_attempted";
 int successOn=1;bool rootOK=true;int ends=0;std::vector<uint32_t> speeds;
 void end(){++ends;}
 bool begin(int cs,decltype(SDREALSPI)&,uint32_t speed,const char* path,int files,bool format){assert(cs==1&&strcmp(path,"/sd")==0&&files==5&&!format);speeds.push_back(speed);return (int)speeds.size()>=successOn;}
 File open(const char*){return {rootOK};}bool start();
};
'''
tests=r'''
int main(){
 SDManager a;assert(a.start()&&a.mountFrequency==20000000&&a.mountAttempts==1);auto n=a.speeds.size();assert(a.start()&&a.speeds.size()==n);
 SDManager b;b.successOn=2;assert(b.start()&&b.mountFrequency==4000000&&b.mountAttempts==2);
 SDManager c;c.successOn=3;assert(c.start()&&c.mountFrequency==1000000&&c.mountAttempts==3);
 SDManager d;d.successOn=10;assert(!d.start()&&!d.ready&&d.mountAttempts==3&&d.ends==4&&strcmp(d.mountError,"mount_failed")==0);
 SDManager e;e.rootOK=false;assert(!e.start()&&e.ends==4&&strcmp(e.mountError,"root_unreadable")==0);
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+method+tests)
 subprocess.run(['clang++','-std=c++17',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('SD mount control-flow tests passed: primary mount, both fallbacks, total failure, unreadable root, already mounted; no format requested.')
