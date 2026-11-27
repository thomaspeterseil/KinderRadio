from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/core/podcast_reconnect.h').read_text();s=s[s.index('// The worker'):]
c=(base/'yoRadio/src/core/classic.cpp').read_text();a=c.index('int reconnectPodcast(');b=c.index('void pollProgressive()',a);adopt=c[a:b]
stub=r'''
#include <string>
#include <map>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <atomic>
#include <new>
struct String:std::string{using std::string::string;String(std::string s):std::string(s){}String(uint32_t n):std::string(std::to_string(n)){}bool startsWith(const char*s)const{return find(s)==0;}bool isEmpty()const{return empty();}void toLowerCase(){for(auto&c:*this)c=tolower(c);}};
int alive=0,getCalls=0;struct NetworkClient{NetworkClient(){++alive;}~NetworkClient(){--alive;}void setHandshakeTimeout(int){}bool cert=false;void setCACertBundle(const unsigned char*,size_t){cert=true;}};
using WiFiClient=NetworkClient;using WiFiClientSecure=NetworkClient;
struct HTTPClient{void setConnectTimeout(int){}void setTimeout(int){}void setReuse(bool){}void setUserAgent(const char*){}void collectHeaders(const char**,int){}NetworkClient*client=nullptr;bool beginOK=true;int response=206,size=900;std::map<std::string,String> headers{{"Content-Range","bytes 100-999/1000"}},sent;
 void end(){if(client)client->cert=false;}bool begin(NetworkClient&c,String){client=&c;client->cert=false;return beginOK;}void addHeader(const char*k,String v){sent[k]=v;}int GET(){++getCalls;assert(client->cert);return response;}String header(const char*k){return headers[k];}int getSize(){return size;}};
using TaskFn=void(*)(void*);TaskFn queued=nullptr;void*argument=nullptr;bool taskFailure=false;constexpr int pdPASS=1;
int xTaskCreate(TaskFn fn,const char*,int,void*arg,int,void*){if(taskFailure)return 0;assert(!queued);queued=fn;argument=arg;return pdPASS;}
void vTaskDelete(void*){}void complete(){auto f=queued;auto a=argument;queued=nullptr;argument=nullptr;f(a);}
unsigned char roots[2];auto rootStart=roots;auto rootEnd=roots+2;uint32_t millis(){return 42;}
'''
adoptStub=r'''
struct ProgressiveJob{std::shared_ptr<PodcastReconnect> reconnect,resumed;HTTPClient http;HTTPClient&transport(){return resumed?resumed->http:http;}String sourceURL="https://example.test/p",validator="\"v1\"";uint32_t received=100,total=1000,lastData=0;~ProgressiveJob(){if(reconnect)reconnect->cancelled=true;}};
'''
test=r'''
void init(PodcastReconnect&j){j.sourceURL="https://example.test/p";j.validator="\"v1\"";j.received=100;j.total=1000;j.roots=roots;j.rootsLength=2;}
int main(){
 assert(validPodcastRange("bytes 100-999/1000",100,1000));
 for(auto r:{"bytes 0-999/1000","bytes 100-998/1000","bytes 100-999/2000","bytes 100-999/*","bytes 100-999/1000extra",""})assert(!validPodcastRange(r,100,1000));
 {PodcastReconnect j;init(j);assert(j.connect());assert(j.http.sent["Range"]=="bytes=100-"&&j.http.sent["If-Range"]=="\"v1\"");
 for(int status:{200,301,404,416,-1}){j.http.response=status;assert(!j.connect());}
 j.http.response=206;j.http.size=1000;assert(!j.connect());j.http.size=900;j.http.headers["Content-Encoding"]="gzip";assert(!j.connect());j.http.headers["Content-Encoding"]="identity";assert(j.connect());j.http.headers["Transfer-Encoding"]="chunked";assert(!j.connect());j.http.headers["Transfer-Encoding"]="";j.cancelled=true;assert(!j.connect());}
 assert(alive==0);getCalls=0;
 auto first=std::make_shared<PodcastReconnect>();init(*first);PodcastReconnect::launch(first);assert(first->started&&!first->done&&getCalls==0);
 auto second=std::make_shared<PodcastReconnect>();init(*second);first->cancelled=true;first.reset();PodcastReconnect::launch(second);assert(!second->started);
 complete();assert(getCalls==0&&alive==2);PodcastReconnect::launch(second);complete();assert(second->done&&second->success&&getCalls==1);second.reset();assert(alive==0);
 auto failed=std::make_shared<PodcastReconnect>();init(*failed);taskFailure=true;PodcastReconnect::launch(failed);assert(failed->done&&!failed->success&&!PodcastReconnect::busy);failed.reset();assert(alive==0);taskFailure=false;
 {ProgressiveJob j;int before=getCalls;assert(reconnectPodcast(j)==0);assert(getCalls==before);assert(reconnectPodcast(j)==0);complete();assert(reconnectPodcast(j)==1&&j.resumed&&!j.reconnect&&j.lastData==42);assert(&j.transport()==&j.resumed->http);}
 assert(alive==0);
 {ProgressiveJob j;assert(reconnectPodcast(j)==0);} // cancellation destroys neither worker nor its socket
 assert(alive==2);complete();assert(alive==0&&!PodcastReconnect::busy);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.cpp').write_text(stub+s+adoptStub+adopt+test);subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'t.cpp'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Actual asynchronous podcast reconnect: validated ranges/TLS headers; no GET in caller; safe adoption/cancellation, single worker, task failure cleanup (ASan/UBSan).')
