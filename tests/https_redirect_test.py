from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/core/classic.cpp').read_text()
code=s[s.index('int beginProgressive('):s.index('// 0 = worker pending',s.index('int beginProgressive('))]
stub=r'''
#include <string>
#include <memory>
#include <vector>
#include <cassert>
#include <algorithm>
#include <cctype>
struct String:std::string{using std::string::string;String(std::string s):std::string(s){}String(int n):std::string(std::to_string(n)){}bool startsWith(const char*s)const{return find(s)==0;}bool isEmpty()const{return empty();}int indexOf(const char*s,int pos=0)const{auto n=find(s,pos);return n==npos?-1:n;}int indexOf(char c,int pos=0)const{auto n=find(c,pos);return n==npos?-1:n;}int lastIndexOf(char c)const{auto n=rfind(c);return n==npos?-1:n;}String substring(int a,int b=-1)const{return substr(a,b<0?npos:b-a);}void toLowerCase(){for(char&c:*this)c=tolower(c);}};
struct NetworkClient {bool bundle=false;virtual ~NetworkClient()=default;virtual bool secure(){return false;}void stop(){bundle=false;}};
struct WiFiClient:NetworkClient{};struct WiFiClientSecure:NetworkClient{bool secure(){return true;}void setCACertBundle(const unsigned char*,size_t){bundle=true;}void setHandshakeTimeout(int){}};
struct Reply{int status;String location;};std::vector<Reply> replies;int request=0;bool invalidCertificate=false;std::vector<String> visited;
struct HTTPClient{NetworkClient*c=nullptr;String url;Reply last;void setConnectTimeout(int){}void setTimeout(int){}void setReuse(bool){}void collectHeaders(const char**,int){}bool begin(NetworkClient&n,String u){c=&n;url=u;return true;}void setUserAgent(const char*){}void addHeader(const char*,const char*){}int GET(){visited.push_back(url);if(c->secure()&&(!c->bundle||invalidCertificate))return -1;assert(request<(int)replies.size());last=replies[request++];return last.status;}void end(){if(c)c->stop();}String header(const char*k){return std::string(k)=="Location"?last.location:String("");}int getSize(){return 200000;}static String errorToString(int){return "connection failed";}};
struct File{operator bool()const{return true;}int parseInt(){return 0;}};struct{File open(String,const char*="r"){return {};}}sdman;
struct ProgressiveJob{String finalPath,temp,title,sourceURL,validator;bool resume=false;WiFiClient plain;WiFiClientSecure tls;HTTPClient http;File output;int total=0,resumeAt=0,lastData=0;};
struct DownloadSession{bool detached=false;};unsigned char roots[2];auto rootStart=roots;auto rootEnd=roots+2;
std::unique_ptr<ProgressiveJob> progressive;String message,playingKey;bool downloadCancel=false,downloadBusy=false,menuOpen=true;int downloadBytes=0,downloadTotal=0,downloadPhase=0;std::vector<int>queue;
void serviceDownload(){}void setMediaStage(int){}int millis(){return 0;}String mediaHash(String s){return s;}bool urlOK(String s){return s.startsWith("http://")||s.startsWith("https://");}
'''.replace('const char*="r"','const char* mode="r"')
tests=r'''
void setup(std::vector<Reply> r){progressive.reset();replies=r;request=0;visited.clear();invalidCertificate=false;}
int main(){
 setup({{200,""}});assert(beginProgressive("https://a/episode.mp3","/p","t",false)==1);
 setup({{302,"https://b/file"},{307,"https://c/file"},{200,""}});assert(beginProgressive("https://a/file","/p","t",false)==1);assert(request==3);
 setup({{301,"https://b/file"},{200,""}});assert(beginProgressive("http://a/file","/p","t",false)==1);
 setup({{302,"/next"},{302,"//b/last"},{200,""}});assert(beginProgressive("https://a/start","/p","t",false)==1);assert(visited[1]=="https://a/next"&&visited[2]=="https://b/last");
 setup({{302,"https://b/file"},{302,"http://c/file"},{302,"https://d/file"},{200,""}});assert(beginProgressive("https://a/file","/p","t",false)==1);
 setup({{404,""}});assert(beginProgressive("https://a/file","/p","t",false)==-1);
 setup({{200,""}});invalidCertificate=true;assert(beginProgressive("https://a/file","/p","t",false)==-1);assert(!progressive);
 setup(std::vector<Reply>(6,{302,"https://a/file"}));assert(beginProgressive("https://a/file","/p","t",false)==-1);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 def run(source,name):
  f=p/(name+'.cpp');f.write_text(stub+source+tests)
  subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(f),'-o',str(p/name)],check=True)
  return subprocess.run([str(p/name)],capture_output=True).returncode
 assert run(code,'fixed')==0
 # A regression test must fail when the per-request reattachment is removed.
 old=code.replace('  job->tls.setCACertBundle(rootStart,rootEnd-rootStart);','')
 old=old.replace(' job->tls.setHandshakeTimeout(15);',' job->tls.setCACertBundle(rootStart,rootEnd-rootStart);job->tls.setHandshakeTimeout(15);')
 assert run(old,'regression')!=0
print('Actual beginProgressive: direct HTTPS, multi-host redirects, HTTP/HTTPS transitions, relative locations, 404, rejected certificate and redirect limit passed. Old one-time TLS setup reproduces failure. TLS transport simulated with Core 3.1.1 reset behavior.')
