from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/audioI2S/stream_connection.h').read_text()
s=s[s.index('// The worker'):]
stub=r'''
#include <string>
#include <memory>
#include <atomic>
#include <cassert>
#include <cstring>
using String=std::string;
// Adapt numeric formatting only; the worker and ownership code are unchanged.
int attempts=0,alive=0;bool connectResult=true,shortWrite=false,taskFailure=false;
struct WiFiClient{WiFiClient(){++alive;}virtual ~WiFiClient(){--alive;}
 void setTimeout(int){}void stop(){}bool connect(const char*,int,int){attempts++;return connectResult;}
 size_t print(String s){return shortWrite?0:s.size();}};
struct WiFiClientSecure:WiFiClient{void setInsecure(){}void setHandshakeTimeout(int){}int lastError(char*b,size_t){strcpy(b,"handshake failed");return -1;}};
using TaskFn=void(*)(void*);TaskFn queued=nullptr;void* argument=nullptr;
const int pdPASS=1;
int xTaskCreate(TaskFn fn,const char*,int,void* arg,int,void*){if(taskFailure)return 0;assert(!queued);queued=fn;argument=arg;return 1;}
void vTaskDelete(void*){}
void complete(){auto fn=queued;auto arg=argument;queued=nullptr;argument=nullptr;fn(arg);}
'''
s=s.replace('+job->port','+std::to_string(job->port)').replace('String(code)','std::to_string(code)')
test=r'''
std::atomic<bool> StreamConnection::workerBusy{false};
int main(){
 auto first=std::make_shared<StreamConnection>();first->request="GET";
 StreamConnection::launch(first);assert(first->started && !first->done);
 auto second=std::make_shared<StreamConnection>();second->request="GET";
 first->cancelled=true;first.reset(); // worker must retain the connection
 StreamConnection::launch(second);assert(!second->started);
 complete();assert(attempts==0 && alive==2);
 StreamConnection::launch(second);complete();assert(second->done && second->success && attempts==1);
 second.reset();assert(alive==0);
 auto failed=std::make_shared<StreamConnection>();failed->secure=true;connectResult=false;
 StreamConnection::launch(failed);complete();assert(failed->done && !failed->success && failed->error.find("handshake failed")!=String::npos);
 failed.reset();assert(alive==0);
 auto resource=std::make_shared<StreamConnection>();taskFailure=true;
 StreamConnection::launch(resource);assert(resource->done && !StreamConnection::workerBusy && !queued);
 resource.reset();assert(alive==0);
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(stub+s+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Connection worker: cancellation retains socket lifetime, latest request waits for previous handshake, success/error/task-allocation failure cleaned up.')
