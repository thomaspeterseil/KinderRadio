from pathlib import Path
import subprocess,tempfile
s=(Path(__file__).resolve().parents[1]/'yoRadio/src/core/classic.cpp').read_text()
def method(name):
 a=s.index(name);b=s.index('{',a);i=b+1;depth=1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
code=method('bool flushUpload()')+method('void writeUpload(')+method('void finishUpload(')
stub=r'''
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cstring>
#include <cassert>
struct String:std::string{using std::string::string;bool isEmpty(){return empty();}};
constexpr size_t UPLOAD_BLOCK_SIZE=16384;
std::unique_ptr<uint8_t[]> uploadBuffer;
size_t uploadBuffered=0;unsigned uploadExpected=0,uploadReceived=0,uploadStarted=0,uploadDuration=0;
bool uploadInProgress=false,uploadCancel=false,uploadDone=false;
String uploadError,uploadTarget,uploadTemp;
struct File{std::vector<uint8_t> data;bool fails=false,closed=false;int writes=0;
 size_t write(uint8_t*p,size_t n){writes++;if(fails)return 0;data.insert(data.end(),p,p+n);return n;}void close(){closed=true;}}upload;
struct FS{bool renamed=false;bool exists(String){return false;}bool rename(String,String){renamed=true;return true;}}sdman;
void abortUpload(){upload.close();uploadInProgress=false;uploadBuffer.reset();uploadBuffered=0;}
void loopControls(){}unsigned millis(){return 100;}
void setup(unsigned n){upload={};sdman={};uploadBuffer.reset(new uint8_t[UPLOAD_BLOCK_SIZE]);uploadExpected=n;uploadReceived=0;uploadBuffered=0;uploadInProgress=true;uploadCancel=false;uploadDone=false;uploadError.clear();}
'''
test=r'''
int main(){for(unsigned n:{0,1,1436,16384,32773,1048576}){
 setup(n);std::vector<uint8_t> source(n);for(unsigned i=0;i<n;++i)source[i]=i%251;
 for(unsigned at=0;at<n;){unsigned count=std::min(1436U,n-at);writeUpload(source.data()+at,count);at+=count;}
 finishUpload(n);assert(uploadDone && sdman.renamed && upload.data==source);
 assert(upload.writes==int((n+16383)/16384));
 }
 uint8_t bytes[16384]={};
 setup(16384);upload.fails=true;writeUpload(bytes,sizeof(bytes));finishUpload(16384);assert(!uploadDone&&!sdman.renamed&&!uploadInProgress);
 setup(100);writeUpload(bytes,50);finishUpload(50);assert(!uploadDone&&!sdman.renamed);
 setup(100);uploadCancel=true;writeUpload(bytes,10);assert(!uploadInProgress&&!uploadDone);
 setup(100);writeUpload(bytes,101);assert(!uploadInProgress&&!uploadDone);
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Upload: byte-exact through 1 MiB, 16 KiB writes, empty/final partial block, disk failure, cancellation, truncation and excess data.')
