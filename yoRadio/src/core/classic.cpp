// KinderRadio Classic extensions; built on yoRadio (GPL-3.0).
#include "options.h"
#include "classic.h"
#include "classic_page.h"
#include "classic_paths.h"
#include "rss_items.h"
#include "network.h"
#include "controls.h"
#include "../MFRC522/MFRC522.h"
#include "rfid_helpers.h"
#include "config.h"
#include "player.h"
#include "sdmanager.h"
#include "display.h"
#include "../displays/dspcore.h"
#include "../displays/tools/utf8Rus.h"
#include "../tinyxml2/tinyxml2.h"
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <vector>
#include <algorithm>
#include <atomic>
#include <memory>
#include "progressive_policy.h"
#include "podcast_reconnect.h"
#include <mbedtls/sha256.h>
#include <esp_crt_bundle.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <qrcode.h>

extern const uint8_t rootStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t rootEnd[] asm("_binary_x509_crt_bundle_end");
namespace {
WebServer web(8080);
Preferences prefs;
MFRC522 rfid(CLASSIC_RFID_CS,CLASSIC_RFID_RST);
bool rfidEnabled=false,rfidInitialized=false,rfidReady=false;
uint32_t rfidPollAt=0,rfidLearnUntil=0,rfidSequence=0;
String rfidLastUID,rfidMessage="RFID deaktiviert";
KinderRFID::Presence rfidPresence;
JsonDocument db;
SemaphoreHandle_t guard;
struct Entry{String title,path; bool local;String resumePath;};
std::vector<Entry> queue, menu;
size_t current=0, selected=0;
bool active=false, endPending=false, batteryEnabled=false;
std::atomic<bool> playbackClickPending{false};
uint8_t streamRetryCount=0;
uint32_t streamRetryAt=0,streamHealthyAt=0;
std::atomic<unsigned> playbackView{0}; // idle, connecting, buffering, playing, paused, retry
std::atomic<unsigned> retryView{0};
std::atomic<uint32_t> playbackStartedAt{0};
uint32_t sdRefreshRetries=0;

bool autoplayEnabled=false,autoplayPending=false;String lastStationID;
std::atomic<bool> menuOpen{false};
std::atomic<bool> downloadBusy{false},downloadCancel{false};
std::atomic<uint32_t> downloadBytes{0},downloadTotal{0};
std::atomic<int> downloadPhase{0};
std::atomic<bool> progressivePlaying{false},progressiveWaiting{false};
struct ProgressiveJob {
 std::shared_ptr<PodcastReconnect> reconnect,resumed;
 ~ProgressiveJob(){if(reconnect)reconnect->cancelled.store(true);}
 HTTPClient& transport(){return resumed?resumed->http:http;}
 WiFiClient plain;WiFiClientSecure tls;HTTPClient http;File output;
 String temp,finalPath,title,sourceURL,validator;uint8_t networkRetries=0;uint32_t networkRetryAt=0;
 uint32_t received=0,published=0,total=0,resumeAt=0,lastData=0;
 bool resume=false,started=false;
 uint8_t sdFailures=0;uint32_t sdRetryAt=0;
};
std::unique_ptr<ProgressiveJob> progressive;
void cancelProgressive();
void pollProgressive();
bool menuClickPending=false;
std::atomic<unsigned> mediaStage{0},mediaStackFree{0};unsigned previousMediaStage=0;
const char* mediaStages[]={"idle","episode_lookup","stopping","connecting","downloading","cache_ready","decoder_start","playing","failed","cancelled","feed_index"};
void setMediaStage(unsigned stage){mediaStage=stage;mediaStackFree=uxTaskGetStackHighWaterMark(nullptr);prefs.putUInt("mediaStage",stage);Serial.printf("[KinderRadio Media] %s heap=%u stackFree=%u\n",mediaStages[stage],ESP.getFreeHeap(),mediaStackFree.load());}
void serviceDownload(){static uint32_t last=0;if(millis()-last>=20){last=millis();loopControls();delay(1);}}
struct DownloadSession {
 bool detached=false;
 DownloadSession(){downloadBytes=0;downloadTotal=0;downloadCancel=false;downloadPhase=1;downloadBusy=true;}
 ~DownloadSession(){if(!detached){downloadBusy=false;downloadPhase=0;}}
};
uint32_t savedAt=0, batteryAt=0;
float batteryV=0, batteryScale=2.0f;
int batteryPct=-1;
String message, menuTitle="KinderRadio", playingKey, csrf;
std::atomic<uint32_t> classicLoopCount{0},classicLoopAt{0},qrDrawCount{0},encoderClicks{0},encoderMenus{0};
std::atomic<int> qrEncodeResult{0};
std::atomic<bool> qrVisible{false};
String qrIP;
uint8_t qrModules[25*25]={};std::atomic<int> qrSize{0};
void captureQR(esp_qrcode_handle_t code){
 int size=esp_qrcode_get_size(code);qrSize=size<=25?size:0;
 if(qrSize)for(int y=0;y<size;y++)for(int x=0;x<size;x++)qrModules[y*25+x]=esp_qrcode_get_module(code,x,y);
}
String adminIP(){
 if(network.status!=CONNECTED||WiFi.status()!=WL_CONNECTED)return String();
 String ip=WiFi.localIP().toString();return ip=="0.0.0.0"?String():ip;
}
void showAdminQR(){
 qrIP=adminIP();if(qrIP.isEmpty()){qrVisible=false;message="QR-Code nur im verbundenen Heim-WLAN verfügbar";return;}
 qrSize=0;esp_qrcode_config_t cfg=ESP_QRCODE_CONFIG_DEFAULT();cfg.display_func=captureQR;cfg.max_qrcode_version=2;cfg.qrcode_ecc_level=ESP_QRCODE_ECC_LOW;
 String url="http://"+qrIP+":8080";qrEncodeResult=esp_qrcode_generate(&cfg,url.c_str());qrVisible=true;
}
bool closeAdminQR(){if(!qrVisible)return false;qrVisible=false;return true;}
void updateAdminQR(){
 // Never open automatically. Only maintain a view explicitly opened from the menu.
 if(!qrVisible)return;
 String ip=adminIP();if(ip.isEmpty()){qrVisible=false;return;}
 if(ip!=qrIP)showAdminQR();
}

File upload;
std::unique_ptr<uint8_t[]> uploadBuffer;
size_t uploadBuffered=0;
std::atomic<bool> uploadInProgress{false},uploadCancel{false};
uint32_t uploadStarted=0,uploadDuration=0;
constexpr size_t UPLOAD_BLOCK_SIZE=16384;
String uploadTarget,uploadTemp,uploadError;
uint32_t uploadExpected=0,uploadReceived=0;
bool uploadDone=false,uploadAuthorized=false;
constexpr size_t MAX_ITEMS=256; // bounded RAM on the non-PSRAM ESP32-S3 build
String mediaHash(const String& s){unsigned char out[32];mbedtls_sha256((const unsigned char*)s.c_str(),s.length(),out,0);char buf[33];for(int i=0;i<16;i++)sprintf(buf+i*2,"%02x",out[i]);return String(buf);}
bool pathOK(const String& p,bool root=false){return classicPathValid(p.c_str(),root);}
bool audioPath(String p){p.toLowerCase();return p.endsWith(".mp3")||p.endsWith(".aac")||p.endsWith(".m4a")||p.endsWith(".wav")||p.endsWith(".flac");}
bool urlOK(const String& s){return s.length()<1500&&(s.startsWith("https://")||s.startsWith("http://"))&&s.indexOf('\r')<0&&s.indexOf('\n')<0;}
String parent(const String& p){int n=p.lastIndexOf('/');return n>0?p.substring(0,n):"/";}
bool mkdirs(String p){if(p=="/"||sdman.exists(p))return true;return mkdirs(parent(p))&&sdman.mkdir(p);}
bool sdReady(){if(sdman.ready)return true;return sdman.start();}
bool saveDB(){
 File f=SPIFFS.open("/data/classic.tmp","w");if(!f)return false;
 size_t n=serializeJson(db,f);f.close();if(n!=measureJson(db)){SPIFFS.remove("/data/classic.tmp");return false;}
 SPIFFS.remove("/data/classic.bak");if(SPIFFS.exists("/data/classic.json")&&!SPIFFS.rename("/data/classic.json","/data/classic.bak")){SPIFFS.remove("/data/classic.tmp");return false;}
 if(!SPIFFS.rename("/data/classic.tmp","/data/classic.json")){SPIFFS.rename("/data/classic.bak","/data/classic.json");return false;}return true;
}
void respond(int code,const String& text){JsonDocument d;d["message"]=text;String s;serializeJson(d,s);web.send(code,"application/json; charset=utf-8",s);}
bool writeAllowed(){if(web.header("X-KinderRadio-Token")!=csrf){respond(403,"Bitte Seite neu laden.");return false;}return true;}
void checkpoint(bool reset=false){
 if(playingKey.isEmpty()||!active||current>=queue.size()||!queue[current].local||!sdman.ready)return;
 if(!reset&&!player.getFileSize())return;
 uint32_t pos=reset?0:player.getFilePos();
 if(!reset){uint32_t buffered=player.inBufferFilled();pos=pos>buffered?pos-buffered:0;}
 File f=sdman.open("/.kinderradio/"+playingKey+".pos","w");if(f){f.printf("%lu",(unsigned long)pos);f.close();}savedAt=millis();
}
void halt(){playbackClickPending=false;streamRetryAt=0;streamRetryCount=0;streamHealthyAt=0;playbackView=0;autoplayPending=false;checkpoint();active=false;endPending=false;player.resetQueue();player.haltMedia();cancelProgressive();}
void clearMedia(){halt();queue.clear();playingKey="";}
bool startEntry(size_t index,bool resume=true){
 if(index>=queue.size())return false;checkpoint();current=index;auto e=queue[index];
 uint32_t pos=0;playingKey=mediaHash(e.resumePath.isEmpty()?e.path:e.resumePath);
 if(e.local){if(!sdReady()){message="SD-Karte nicht verfügbar";return false;}mkdirs("/.kinderradio");if(resume){File f=sdman.open("/.kinderradio/"+playingKey+".pos");if(f)pos=f.parseInt();}}
 player.resetQueue();active=false;endPending=false;
 if(e.local)setMediaStage(6);
 bool ok=player.playMedia(e.path.c_str(),e.title.c_str(),e.local,pos);
 if(e.local)setMediaStage(ok?7:8);
 if(ok&&!e.local){for(JsonObject station:db["stations"].as<JsonArray>())if(station["url"].as<String>()==e.path){String id=station["id"].as<String>();if(id!=lastStationID){lastStationID=id;prefs.putString("lastStation",id);}break;}}
 active=ok;message=ok?(player.isConnecting()?String("Verbinde mit ")+e.title:e.title):String(config.station.title);savedAt=millis();return ok;
}
bool appendFolder(const String& path,int depth=0){
 if(depth>10){message="Ordner zu tief verschachtelt (maximal 10 Ebenen).";return false;}
 File dir=sdman.open(path);if(!dir||!dir.isDirectory())return false;
 std::vector<String> files,dirs;
 for(File f=dir.openNextFile();f;f=dir.openNextFile()){
  String name=f.name();if(name.startsWith("."))continue;String p=path=="/"?"/"+name:path+"/"+name;
  if(!pathOK(p))continue;if(f.isDirectory())dirs.push_back(p);else if(audioPath(p))files.push_back(p);
  if(files.size()+dirs.size()>MAX_ITEMS){message="Zu viele Einträge in einem Ordner (256).";return false;}
 }
 dir.close();
 std::sort(files.begin(),files.end());std::sort(dirs.begin(),dirs.end());
 for(auto& p:files){if(queue.size()>=MAX_ITEMS){message="Wiedergabeliste überschreitet 256 Titel.";return false;}queue.push_back({p.substring(p.lastIndexOf('/')+1),p,true});}
 for(auto& p:dirs)if(!appendFolder(p,depth+1))return false;return true;
}
bool removeTree(String path,int depth=0){
 if(depth>12)return false;
 File directory=sdman.open(path);
 if(!directory)return false;
 if(!directory.isDirectory()){directory.close();return sdman.remove(path);}
 while(true){
  File child=directory.openNextFile();
  if(!child)break;
  String childPath=path+"/"+child.name();
  child.close();directory.close();
  if(!removeTree(childPath,depth+1))return false;
  directory=sdman.open(path);
  if(!directory)return false;
  delay(1);
 }
 directory.close();return sdman.rmdir(path);
}
void updateRefs(const String& old,const String& replacement){
 for(JsonObject list:db["playlists"].as<JsonArray>()){
  JsonArray items=list["items"].as<JsonArray>();
  for(int i=(int)items.size()-1;i>=0;i--){String p=items[i].as<String>();if(p==old||p.startsWith(old+"/")){if(replacement.isEmpty())items.remove(i);else items[i]=replacement+p.substring(old.length());}}
 }
}
// Downloads and feed parsing execute only in the Arduino loop, never in async callbacks.
// The core's public root certificate bundle validates HTTPS peers.
bool fetch(const String& url,File& output,size_t maxBytes,String& error){
 DownloadSession progress;setMediaStage(3);
 String target=url;
 for(int redirect=0;redirect<=5;redirect++){
  serviceDownload();if(downloadCancel){error="Download abgebrochen";return false;}
  if(!urlOK(target)){error="Ungültige HTTP(S)-Adresse";return false;}
  WiFiClient plain;WiFiClientSecure tls;tls.setCACertBundle(rootStart,rootEnd-rootStart);tls.setHandshakeTimeout(15);
  HTTPClient http;http.setConnectTimeout(10000);http.setTimeout(12000);
  const char* wanted[]={"Location"};http.collectHeaders(wanted,1);
  if(!http.begin(target.startsWith("https:")?static_cast<NetworkClient&>(tls):static_cast<NetworkClient&>(plain),target)){error="Adresse konnte nicht geöffnet werden";return false;}
  tls.setCACertBundle(rootStart,rootEnd-rootStart);
  http.setUserAgent("KinderRadio/2.0");int status=http.GET();
  if(status==301||status==302||status==303||status==307||status==308){
   String next=http.header("Location");http.end();if(next.isEmpty()||redirect==5){error="Ungültige oder zu viele Weiterleitungen";return false;}
   int scheme=target.indexOf("://");int slash=target.indexOf('/',scheme+3);String origin=slash<0?target:target.substring(0,slash);
   if(next.startsWith("//"))next=target.substring(0,scheme+1)+next;
   else if(next.startsWith("/"))next=origin+next;
   else if(!urlOK(next)){int query=target.indexOf('?');String base=query>=0?target.substring(0,query):target;if(next.startsWith("?"))next=base+next;else next=(slash<0?origin+"/":base.substring(0,base.lastIndexOf('/')+1))+next;}
   target=next;continue;
  }
  if(status!=200){error="HTTP "+String(status)+": Download fehlgeschlagen";http.end();return false;}
  serviceDownload();if(downloadCancel){http.end();error="Download abgebrochen";return false;}
  int length=http.getSize();downloadTotal=length>0?(uint32_t)length:0;downloadPhase=2;setMediaStage(4);if(length>(int)maxBytes){error="Download größer als "+String(maxBytes/(1024*1024))+" MiB";http.end();return false;}
  class Limited:public Stream{public:File& f;size_t max,n=0;bool failed=false;Limited(File& a,size_t b):f(a),max(b){}int available(){return 0;}int read(){return -1;}int peek(){return -1;}void flush(){f.flush();}size_t write(uint8_t c){return write(&c,1);}size_t write(const uint8_t*b,size_t l){serviceDownload();if(downloadCancel){failed=true;return 0;}if(l>max-n){failed=true;return 0;}size_t k=f.write(b,l);n+=k;downloadBytes=(uint32_t)n;if(k!=l)failed=true;return k;}} sink(output,maxBytes);
  int bytes=http.writeToStream(&sink);http.end();output.flush();
  if(downloadCancel){error="Download abgebrochen";return false;}
  if(bytes<=0||sink.failed||(length>=0&&bytes!=length)){error="Download unvollständig oder SD-Karte voll";return false;}return true;
 }
 error="Zu viele Weiterleitungen";return false;
}
// All download writes and decoder reads run in the same Arduino loop.
// This avoids concurrent SPI/SD access and keeps controls/web requests responsive.
void cancelProgressive(){
 if(!progressive)return;
 if(current<queue.size()&&queue[current].path==progressive->temp){queue.clear();playingKey="";}
 progressive->output.close();progressive->transport().end();sdman.remove(progressive->temp);
 progressive.reset();progressivePlaying=false;progressiveWaiting=false;
 downloadBusy=false;downloadPhase=0;
}
void failProgressive(const String& error){
 halt();message=error;config.setTitle(error.c_str());setMediaStage(8);
}
// 1 = scheduled, 0 = full-download fallback, -1 = error.
int beginProgressive(const String& url,const String& path,const String& title,bool resume){
 DownloadSession connectionProgress;
 std::unique_ptr<ProgressiveJob> job(new ProgressiveJob());
 job->finalPath=path;job->temp=path+".part.mp3";job->title=title;job->resume=resume;
 job->tls.setHandshakeTimeout(15);
 job->http.setConnectTimeout(10000);job->http.setTimeout(12000);job->http.setReuse(false);
 const char* headers[]={"Location","Transfer-Encoding","Content-Encoding","ETag","Last-Modified","Content-Range"};job->http.collectHeaders(headers,6);
 String target=url;setMediaStage(3);
 for(int redirect=0;redirect<=5;++redirect){
  if(!urlOK(target)){message="Ungültige Podcast-Adresse";return -1;}
  if(!job->http.begin(target.startsWith("https:")?static_cast<NetworkClient&>(job->tls):static_cast<NetworkClient&>(job->plain),target)){message="Verbindung fehlgeschlagen";return -1;}
  serviceDownload();if(downloadCancel){message="Download abgebrochen";return -1;}
  // Core 3.1.1 stop_ssl_socket() clears bundle_attach_cb on http.end().
  // Reattach AFTER begin() (which may disconnect) for every redirect hop.
  job->tls.setCACertBundle(rootStart,rootEnd-rootStart);
  job->http.setUserAgent("KinderRadio/2.1");job->http.addHeader("Accept-Encoding","identity");int status=job->http.GET();
  serviceDownload();if(downloadCancel){message="Download abgebrochen";return -1;}
  if(status==301||status==302||status==303||status==307||status==308){
   String next=job->http.header("Location");job->http.end();if(next.isEmpty()||redirect==5){message="Ungültige oder zu viele Weiterleitungen";return -1;}
   int scheme=target.indexOf("://"),slash=target.indexOf('/',scheme+3);String origin=slash<0?target:target.substring(0,slash);
   if(next.startsWith("//"))next=target.substring(0,scheme+1)+next;
   else if(next.startsWith("/"))next=origin+next;
   else if(!urlOK(next)){int query=target.indexOf('?');String base=query>=0?target.substring(0,query):target;if(next.startsWith("?"))next=base+next;else next=(slash<0?origin+"/":base.substring(0,base.lastIndexOf('/')+1))+next;}
   target=next;continue;
  }
  if(status!=200){message=status<0?"Podcast-Verbindungsfehler "+String(status)+": "+HTTPClient::errorToString(status):"HTTP "+String(status)+": Podcast nicht verfügbar";return -1;}
  int length=job->http.getSize();String transfer=job->http.header("Transfer-Encoding"),encoding=job->http.header("Content-Encoding");transfer.toLowerCase();encoding.toLowerCase();
  if(length<=0||(!transfer.isEmpty()&&transfer!="identity")||(!encoding.isEmpty()&&encoding!="identity")){job->http.end();return 0;}
  if(length>1024*1024*1024){message="Podcast größer als 1 GiB";return -1;}
  job->total=length;job->sourceURL=target;
  job->validator=job->http.header("ETag");
  if(job->validator.startsWith("W/")||job->validator.isEmpty())job->validator=job->http.header("Last-Modified");
  if(resume){File saved=sdman.open("/.kinderradio/"+mediaHash(path)+".pos");if(saved)job->resumeAt=saved.parseInt();}
  if(job->resumeAt>=job->total){job->resumeAt=0;job->resume=false;}
  // Truncate remnants from an interrupted previous boot. They are never valid cache entries.
  job->output=sdman.open(job->temp,"w");if(!job->output){message="SD-Karte nicht beschreibbar";return -1;}
  job->lastData=millis();downloadBytes=0;downloadTotal=job->total;downloadCancel=false;downloadPhase=2;downloadBusy=true;
  queue.clear();playingKey="";menuOpen=false;progressive=std::move(job);connectionProgress.detached=true;message="Podcast wird gepuffert …";setMediaStage(4);return 1;
 }
 message="Podcast-Verbindung fehlgeschlagen";return -1;
}
// 0 = worker pending, 1 = connected, -1 = failed. Never wait in the audio loop.
int reconnectPodcast(ProgressiveJob& job){
 if(!job.reconnect){
  job.transport().end();job.resumed.reset();
  job.reconnect=std::make_shared<PodcastReconnect>();
  job.reconnect->sourceURL=job.sourceURL;job.reconnect->validator=job.validator;
  job.reconnect->received=job.received;job.reconnect->total=job.total;
  job.reconnect->roots=rootStart;job.reconnect->rootsLength=rootEnd-rootStart;
 }
 PodcastReconnect::launch(job.reconnect);
 if(!job.reconnect->done.load())return 0;
 if(!job.reconnect->success){job.reconnect.reset();return -1;}
 job.resumed=std::move(job.reconnect);job.lastData=millis();return 1;
}
void pollProgressive(){
 if(!progressive)return;
 if(downloadCancel){halt();message="Download abgebrochen";setMediaStage(9);return;}
 auto& job=*progressive;
 if(job.networkRetryAt){
  if((int32_t)(millis()-job.networkRetryAt)<0)return;
  int result=reconnectPodcast(job);if(result==0)return;
  job.networkRetryAt=0;
  if(result<0){
   if(downloadCancel){halt();message="Download abgebrochen";return;}
   if(job.networkRetries>=3){failProgressive("Podcast-Verbindung nach 3 Versuchen nicht wiederherstellbar");return;}
   ++job.networkRetries;job.networkRetryAt=millis()+1000*job.networkRetries;return;
  }
  message="Podcast-Download fortgesetzt";
 }
 if(job.started&&(!active||!player.growingFileActive())){failProgressive("Podcast-Wiedergabe unterbrochen");return;}
 auto* stream=job.transport().getStreamPtr();int available=stream?stream->available():0;
 if(available>0&&job.received<job.total){
  uint8_t buffer[2048];size_t count=std::min((uint32_t)sizeof(buffer),std::min((uint32_t)available,job.total-job.received));
  int n=stream->read(buffer,count);
  if(n>0){if(job.output.write(buffer,n)!=(size_t)n){failProgressive("SD-Karte voll oder Schreibfehler");return;}job.received+=n;downloadBytes=job.received;job.lastData=millis();}
 }
 bool complete=job.received==job.total;
 if(job.sdFailures&&(int32_t)(millis()-job.sdRetryAt)<0)return;
 auto retrySD=[&](const char* reason){
  if(++job.sdFailures<=3){++sdRefreshRetries;job.sdRetryAt=millis()+200*job.sdFailures;message="SD-Zugriff: neuer Versuch "+String(job.sdFailures)+"/3";return;}
  failProgressive(reason);
 };
 if(job.received-job.published>=KinderProgressive::publishBlock||complete){
  if(job.output)job.output.flush();
  if(job.started&&!player.publishGrowingFile(job.received)){retrySD("SD-Lesefehler beim Nachladen nach 3 Wiederholungen");return;}
  job.published=job.received;
  if(!complete)job.sdFailures=0;
 }
 if(complete){
  job.output.close();job.transport().end();String path=job.finalPath,title=job.title;bool resume=job.resume,started=job.started;
  if(started){
   if(!player.finishGrowingFile(path.c_str())){retrySD("Podcast konnte nach 3 Wiederholungen nicht fertig gespeichert werden");return;}
   if(current<queue.size()){queue[current].path=path;queue[current].resumePath="";}
  }else if(!sdman.rename(job.temp,path)){retrySD("Podcast konnte nach 3 Wiederholungen nicht gespeichert werden");return;}
  progressive.reset();progressivePlaying=false;progressiveWaiting=false;downloadBusy=false;downloadPhase=0;setMediaStage(5);
  if(!started){queue.clear();queue.push_back({title,path,true});startEntry(0,resume);}
  else{message="Podcast vollständig gespeichert";setMediaStage(7);}
  return;
 }
 if(!job.started&&KinderProgressive::ready(job.published,job.total,job.resumeAt)){
  queue.clear();queue.push_back({job.title,job.temp,true,job.finalPath});
  if(!startEntry(0,job.resume)||!player.beginGrowingFile(sdman,job.temp.c_str(),job.published,job.total)){failProgressive("Podcast konnte nicht gestartet werden");return;}
  job.started=true;progressivePlaying=true;menuOpen=false;display.putRequest(NEWMODE,PLAYER);message="Podcast läuft; Download wird fortgesetzt";
 }
 progressiveWaiting=job.started&&player.growingFileWaiting();
 if(!stream||(!job.transport().connected()&&stream->available()==0)||(uint32_t)(millis()-job.lastData)>30000){
  if(job.networkRetries>=3){failProgressive("Podcast-Download nach 3 Wiederholungen unterbrochen");return;}
  ++job.networkRetries;job.networkRetryAt=millis()+1000*job.networkRetries;
  message="Podcast-Verbindung: neuer Versuch "+String(job.networkRetries)+"/3";
 }
}
String text(tinyxml2::XMLElement* p,const char* name){auto c=p?p->FirstChildElement(name):nullptr;return c&&c->GetText()?String(c->GetText()):String();}
JsonObject findItem(const char* collection,const String& id){for(JsonObject o:db[collection].as<JsonArray>())if(o["id"].as<String>()==id)return o;return JsonObject();}
String decodeRSS(const std::string& raw){tinyxml2::XMLDocument d;std::string xml="<v>"+raw+"</v>";if(d.Parse(xml.c_str())!=tinyxml2::XML_SUCCESS)return String();auto e=d.FirstChildElement("v");return e&&e->GetText()?String(e->GetText()):String();}
bool refreshFeed(const String& id){
 auto feed=findItem("podcasts",id);if(feed.isNull()){message="Podcast fehlt";return false;}
 halt();if(!sdReady()||!mkdirs("/.kinderradio")){message="SD-Karte fehlt";return false;}
 String tmp="/.kinderradio/feed.tmp";File f=sdman.open(tmp,"w");if(!f){message="SD-Karte nicht beschreibbar";return false;}
 bool ok=fetch(feed["url"].as<String>(),f,32UL*1024*1024,message);f.close();if(!ok){sdman.remove(tmp);return false;}
 String target="/.kinderradio/feed-"+id+".jsonl";File index=sdman.open(target+".tmp","w");File in=sdman.open(tmp);
 if(!index||!in){message="SD-Schreibfehler";index.close();in.close();sdman.remove(tmp);return false;}
 uint8_t buffer[1024];size_t at=0,available=0;unsigned count=0;bool writeOK=true;
 auto read=[&]()->int{if(at==available){available=in.read(buffer,sizeof(buffer));at=0;delay(1);}return at<available?buffer[at++]:-1;};
 auto parsed=KinderRSS::parse(read,[&](const KinderRSS::Item& item){
  tinyxml2::XMLDocument doc;if(doc.Parse(item.enclosure.c_str())!=tinyxml2::XML_SUCCESS)return true;
  auto enc=doc.FirstChildElement("enclosure");const char* u=enc?enc->Attribute("url"):nullptr;if(!u||!urlOK(u))return true;
  const char* type=enc->Attribute("type");if(type&&String(type).indexOf("audio")!=0)return true;
  JsonDocument ep;String title=decodeRSS(item.title);ep["title"]=title.length()?title.substring(0,200):"Episode";ep["date"]=decodeRSS(item.date).substring(0,100);ep["url"]=u;ep["id"]=mediaHash(String(u));ep["type"]=type?type:"audio/mpeg";
  writeOK=serializeJson(ep,index)==measureJson(ep)&&index.write((uint8_t)'\n')==1;if(writeOK)++count;return writeOK;
 });
 in.close();index.close();sdman.remove(tmp);
 if(!parsed.valid||!writeOK||!count){sdman.remove(target+".tmp");message=!writeOK?"SD-Karte voll oder Schreibfehler":!parsed.valid?"Ungültiger oder unvollständiger RSS-Feed":"Keine Audio-Episoden gefunden";return false;}
 String backup=target+".bak";sdman.remove(backup);if(sdman.exists(target)&&!sdman.rename(target,backup)){message="SD-Schreibfehler";return false;}
 ok=sdman.rename(target+".tmp",target);if(!ok){if(sdman.exists(backup))sdman.rename(backup,target);}else sdman.remove(backup);
 message=ok?String(count)+" Episoden geladen":"SD-Schreibfehler";return ok;
}
bool readEpisode(File& f,JsonDocument& d){while(f.available()&&f.peek()<=32)f.read();if(!f.available())return false;d.clear();return !deserializeJson(d,f);}
bool episodesFor(const String& id,JsonDocument& d,int offset=0,bool* more=nullptr){
 if(more)*more=false;if(!sdReady())return false;File f=sdman.open("/.kinderradio/feed-"+id+".jsonl");if(!f)return false;
 d.clear();auto arr=d.to<JsonArray>();JsonDocument ep;int i=0;while(readEpisode(f,ep)){if(i++<offset)continue;if(arr.size()==25){if(more)*more=true;break;}arr.add(ep.as<JsonObject>());}return true;
}
bool findEpisode(const String& id,const String& episodeID,JsonDocument& d){if(!sdReady())return false;File f=sdman.open("/.kinderradio/feed-"+id+".jsonl");if(!f)return false;while(readEpisode(f,d))if(d["id"].as<String>()==episodeID)return true;return false;}
bool playEpisode(const String& feedID,const String& episodeID,bool resume){
 setMediaStage(1);
 JsonDocument d;if(!findEpisode(feedID,episodeID,d)){setMediaStage(8);message="Bitte Podcast aktualisieren / Episode fehlt";return false;}
 {auto ep=d.as<JsonObject>();
  setMediaStage(2);halt();String url=ep["url"].as<String>();String ext=".mp3";String low=url;low.toLowerCase();String type=ep["type"]|"audio/mpeg";if(type.indexOf("ogg")>=0||type.indexOf("opus")>=0){message="Dieses Podcastformat wird nicht unterstützt";return false;}if(low.indexOf(".m4a")>=0||type.indexOf("mp4")>=0||type.indexOf("m4a")>=0)ext=".m4a";else if(low.indexOf(".aac")>=0||type.indexOf("aac")>=0)ext=".aac";else if(low.indexOf(".wav")>=0||type.indexOf("wav")>=0)ext=".wav";else if(low.indexOf(".flac")>=0||type.indexOf("flac")>=0)ext=".flac";
  String p="/.kinderradio/episode-"+episodeID+ext;
  if(!sdman.exists(p)&&ext==".mp3"){
   int scheduled=beginProgressive(url,p,ep["title"].as<String>(),resume);
   if(scheduled!=0)return scheduled>0;
  }
  if(!sdman.exists(p)){File f=sdman.open(p+".part","w");if(!f){message="SD-Karte nicht beschreibbar";return false;}bool ok=fetch(url,f,1024UL*1024*1024,message);f.close();if(!ok){sdman.remove(p+".part");setMediaStage(downloadCancel?9:8);return false;}if(!sdman.rename(p+".part",p)){message="SD-Schreibfehler";return false;}}
  setMediaStage(5);queue.clear();queue.push_back({ep["title"].as<String>(),p,true});return startEntry(0,resume);
 }message="Episode fehlt";return false;
}
void menuHome(){menu.clear();menuTitle="KinderRadio";menu.push_back({"Zurück","back",false});menu.push_back({"Radiosender","stations",false});menu.push_back({"Podcasts","podcasts",false});menu.push_back({"Playlists","playlists",false});menu.push_back({"SD-Ordner","folder:/",false});if(!adminIP().isEmpty())menu.push_back({"Webinterface öffnen","adminqr",false});menu.push_back({"Wiedergabe stoppen","stop",false});selected=0;menuOpen=true;}
void chooseMenu(){
 if(selected>=menu.size())return;String action=menu[selected].path;
 if(action=="back"){menuOpen=false;display.putRequest(NEWMODE,PLAYER);return;}
 if(action=="adminqr"){showAdminQR();return;}
 if(action=="home"){menuHome();return;}
 if(action=="stop"){halt();menuOpen=false;display.putRequest(NEWMODE,PLAYER);return;}
 menu.clear();menu.push_back({"Zurück","home",false});selected=0;
 if(action=="stations"||action=="podcasts"||action=="playlists"){
  menuTitle=action=="stations"?"Radiosender":action=="podcasts"?"Podcasts":"Playlists";
  for(JsonObject o:db[action].as<JsonArray>())menu.push_back({o["name"].as<String>(),action+":"+o["id"].as<String>(),false});return;
 }
 if(action.startsWith("podcasts:")){
  String id=action.substring(9);int split=id.indexOf(':');int offset=split<0?0:id.substring(split+1).toInt();if(split>=0)id=id.substring(0,split);menuTitle="Episoden";JsonDocument d;bool more=false;
  if(!episodesFor(id,d,offset,&more)){if(!refreshFeed(id)||!episodesFor(id,d,offset,&more)){menu.push_back({message,"home",false});return;}}
  if(offset>0)menu.push_back({"Vorherige 25","podcasts:"+id+":"+String(max(0,offset-25)),false});
  if(more)menu.push_back({"Nächste 25","podcasts:"+id+":"+String(offset+25),false});
  menu.push_back({"Aktualisieren","refresh:"+id,false});for(JsonObject ep:d.as<JsonArray>())menu.push_back({ep["title"].as<String>(),"episode:"+id+":"+ep["id"].as<String>(),false});return;
 }
 if(action.startsWith("refresh:")){String id=action.substring(8);refreshFeed(id);menu.push_back({message,"podcasts:"+id,false});return;}
 if(action.startsWith("episode:")){menuTitle="Episode";String ids=action.substring(8);menu.push_back({"Fortsetzen","resume:"+ids,false});menu.push_back({"Von vorne","restart:"+ids,false});return;}
 if(action.startsWith("resume:")||action.startsWith("restart:")){
  bool resume=action.startsWith("resume:");String ids=action.substring(resume?7:8);int colon=ids.indexOf(':');bool ok=playEpisode(ids.substring(0,colon),ids.substring(colon+1),resume);if(ok){menuOpen=false;display.putRequest(NEWMODE,PLAYER);}else menu.push_back({message,"home",false});return;
 }
 if(action.startsWith("stations:")){auto o=findItem("stations",action.substring(9));clearMedia();if(!o.isNull()){queue.push_back({o["name"].as<String>(),o["url"].as<String>(),false});startEntry(0);}menuOpen=false;display.putRequest(NEWMODE,PLAYER);return;}
 if(action.startsWith("playlists:")){
  auto o=findItem("playlists",action.substring(10));clearMedia();bool ok=sdReady();if(!o.isNull())for(JsonVariant v:o["items"].as<JsonArray>()){String p=v.as<String>();File f=sdman.open(p);if(!f){ok=false;break;}bool dir=f.isDirectory();f.close();if(dir)ok=appendFolder(p);else queue.push_back({p.substring(p.lastIndexOf('/')+1),p,true});if(queue.size()>MAX_ITEMS)ok=false;if(!ok)break;}
  if(ok&&!queue.empty()){startEntry(0,false);menuOpen=false;display.putRequest(NEWMODE,PLAYER);}else{queue.clear();menu.push_back({"Liste leer / Datei fehlt","home",false});}return;
 }
 if(action.startsWith("folder:")){
  String p=action.substring(7);menuTitle=p;menu.push_back({"Diesen Ordner spielen","playfolder:"+p,false});if(!sdReady())return;File dir=sdman.open(p);
  for(File f=dir.openNextFile();f&&menu.size()<MAX_ITEMS;f=dir.openNextFile()){String n=f.name();String path=p=="/"?"/"+n:p+"/"+n;if(!pathOK(path))continue;if(f.isDirectory())menu.push_back({"["+n+"]","folder:"+path,false});else if(audioPath(path))menu.push_back({n,"file:"+path,false});}return;
 }
 if(action.startsWith("playfolder:")||action.startsWith("file:")){bool dir=action.startsWith("playfolder:");String p=action.substring(dir?11:5);clearMedia();if(dir){if(!appendFolder(p)){queue.clear();menu.push_back({message,"home",false});return;}}else queue.push_back({p.substring(p.lastIndexOf('/')+1),p,true});if(!queue.empty())startEntry(0,false);menuOpen=false;display.putRequest(NEWMODE,PLAYER);}
}
bool latestPodcast(const String& id,bool resume){
 if(network.status!=CONNECTED){message="Podcast benötigt WLAN";return false;}
 if(!refreshFeed(id))return false;
 File f=sdman.open("/.kinderradio/feed-"+id+".jsonl");if(!f){message="Episodenindex fehlt";return false;}
 JsonDocument ep;String newest;int64_t newestDate=0;
 while(readEpisode(f,ep)){int64_t stamp=KinderRFID::date(ep["date"]|"");if(newest.isEmpty()||stamp>newestDate){newest=ep["id"].as<String>();newestDate=stamp;}delay(1);}
 f.close();if(newest.isEmpty()){message="Keine Episode gefunden";return false;}
 return playEpisode(id,newest,resume);
}
// Keep the normal reader timeout; service audio between the start and end of WUPA.
static bool wakePending=false;
static uint32_t lastWakeCheck=0;
static void beginWake(){
 rfid.PCD_ClearRegisterBitMask(MFRC522::CollReg,0x80);
 rfid.PCD_WriteRegister(MFRC522::CommandReg,MFRC522::PCD_Idle);
 rfid.PCD_WriteRegister(MFRC522::ComIrqReg,0x7f);
 rfid.PCD_WriteRegister(MFRC522::FIFOLevelReg,0x80);
 rfid.PCD_WriteRegister(MFRC522::FIFODataReg,MFRC522::PICC_CMD_WUPA);
 rfid.PCD_WriteRegister(MFRC522::BitFramingReg,7);
 rfid.PCD_WriteRegister(MFRC522::CommandReg,MFRC522::PCD_Transceive);
 rfid.PCD_SetRegisterBitMask(MFRC522::BitFramingReg,0x80);
}
static MFRC522::StatusCode checkWake(uint8_t irq){
 if(!(irq & 0x30))return MFRC522::STATUS_TIMEOUT;
 uint8_t error=rfid.PCD_ReadRegister(MFRC522::ErrorReg);
 if(error & 0x13)return MFRC522::STATUS_ERROR;
 if(error & 0x08)return MFRC522::STATUS_COLLISION;
 if(rfid.PCD_ReadRegister(MFRC522::FIFOLevelReg)!=2 ||
    (rfid.PCD_ReadRegister(MFRC522::ControlReg)&7))return MFRC522::STATUS_ERROR;
 return MFRC522::STATUS_OK;
}
void rfidPoll(){
 if(!rfidEnabled)return;
 if(rfidLearnUntil&&(int32_t)(millis()-rfidLearnUntil)>=0){rfidLearnUntil=0;rfidMessage="Einlesen abgelaufen. Bitte erneut starten.";}
 if(!rfidInitialized){
  // begin is idempotent; SD retries also reinitialize this same instance.
  SDSPI.begin(SD_SPIPINS,SDC_CS);pinMode(SDC_CS,OUTPUT);digitalWrite(SDC_CS,HIGH);
  wakePending=false;rfid.PCD_Init();uint8_t v=rfid.PCD_ReadRegister(MFRC522::VersionReg);
  rfidReady=v!=0&&v!=0xff;rfidInitialized=true;
  rfidMessage=rfidReady?"Kartenleser bereit":"RC522 nicht erkannt. Verkabelung prüfen und RFID erneut aktivieren.";
 }
 if(!rfidReady)return;
 uint32_t now=millis();
 if(!wakePending){
  if(now-rfidPollAt<150)return;
  beginWake();rfidPollAt=lastWakeCheck=now;wakePending=true;return;
 }
 if(now-lastWakeCheck<2)return;
 lastWakeCheck=now;
 uint8_t irq=rfid.PCD_ReadRegister(MFRC522::ComIrqReg);
 if(!(irq & 0x31) && now-rfidPollAt<36)return;
 wakePending=false;
 auto status=checkWake(irq);
 if(status==MFRC522::STATUS_TIMEOUT){rfidPresence.absent(millis());return;}
 if(status!=MFRC522::STATUS_OK&&status!=MFRC522::STATUS_COLLISION)return;
 if(!rfid.PICC_ReadCardSerial())return;
 char hex[21]={};for(uint8_t i=0;i<rfid.uid.size&&i<10;i++)snprintf(hex+2*i,3,"%02X",rfid.uid.uidByte[i]);
 rfid.PICC_HaltA();rfid.PCD_StopCrypto1();String uid=hex;
 if(!rfidPresence.seen(hex,millis()))return;
 rfidLastUID=uid;++rfidSequence;
 if(rfidLearnUntil){rfidLearnUntil=0;rfidMessage="Karte erkannt. Quelle auswählen und speichern.";return;}
 auto card=findItem("rfid",uid);if(card.isNull()){rfidMessage="Unbekannte Karte: "+uid;return;}
 String kind=card["kind"]|"",target=card["target"]|"";bool resume=card["resume"]|true;
 if(findItem(kind.c_str(),target).isNull()){rfidMessage="Zugeordnete Quelle fehlt";return;}
 bool ok=false;
 if(kind=="podcasts")ok=latestPodcast(target,resume);
 else {menu.clear();menu.push_back({"",kind+":"+target,false});selected=0;chooseMenu();ok=active;}
 if(ok){menuOpen=false;display.putRequest(NEWMODE,PLAYER);rfidMessage="Gestartet: "+card["name"].as<String>();}
 else rfidMessage="Start fehlgeschlagen: "+message;
}

bool flushUpload(){
 if(!uploadBuffered)return true;
 if(upload.write(uploadBuffer.get(),uploadBuffered)!=uploadBuffered){
  uploadError="SD-Karte voll oder Schreibfehler";
  return false;
 }
 uploadBuffered=0;
 return true;
}
void abortUpload(){
 if(upload)upload.close();
 if(uploadAuthorized && pathOK(uploadTarget))sdman.remove(uploadTemp);
 uploadBuffer.reset();uploadBuffered=0;uploadInProgress=false;
}
void beginUpload(){
 if(uploadInProgress)abortUpload();
 uploadError="";uploadDone=false;uploadAuthorized=false;
 uploadReceived=0;uploadBuffered=0;uploadCancel=false;uploadStarted=millis();
 uploadTarget=web.arg("path");uploadTemp=uploadTarget+".kr-upload";
 String length=web.arg("size");
 char* end=nullptr;unsigned long expected=strtoul(length.c_str(),&end,10);
 if(length.isEmpty() || *end || expected>UINT32_MAX){uploadError="Dateigroesse ungueltig";return;}
 uploadExpected=expected;
 if(web.header("X-KinderRadio-Token")!=csrf){uploadError="Nicht autorisiert";return;}
 if(!pathOK(uploadTarget) || uploadTarget.endsWith(".kr-upload")){uploadError="Ungueltiger Pfad";return;}
 // Only an accepted destination gives this request ownership of its temp file.
 if(!sdReady()){uploadError="SD-Karte fehlt";return;}
 if(sdman.exists(uploadTarget)){uploadError="Datei existiert bereits. Vorher umbenennen oder loeschen.";return;}
 halt();
 if(!mkdirs(parent(uploadTarget))){uploadError="Ordner nicht beschreibbar";return;}
 uploadBuffer.reset(new(std::nothrow) uint8_t[UPLOAD_BLOCK_SIZE]);
 if(!uploadBuffer){uploadError="Zu wenig Speicher fuer Upload";return;}
 upload=sdman.open(uploadTemp,"w");
 if(!upload){uploadBuffer.reset();uploadError="Datei nicht beschreibbar";return;}
 uploadAuthorized=true;uploadInProgress=true;
}
void writeUpload(const uint8_t* data,size_t count){
 if(!uploadInProgress || uploadError.length())return;
 if(uploadCancel){uploadError="Upload abgebrochen";abortUpload();return;}
 if(count>uploadExpected-uploadReceived){uploadError="Upload groesser als angekuendigt";abortUpload();return;}
 uploadReceived+=count;
 while(count){
  size_t take=std::min(count,UPLOAD_BLOCK_SIZE-uploadBuffered);
  memcpy(uploadBuffer.get()+uploadBuffered,data,take);
  uploadBuffered+=take;data+=take;count-=take;
  if(uploadBuffered==UPLOAD_BLOCK_SIZE && !flushUpload()){abortUpload();return;}
 }
 // The webserver owns the request during upload. Allow a short press to cancel.
 loopControls();
}
void finishUpload(size_t received){
 if(!uploadInProgress)return;
 if(uploadCancel)uploadError="Upload abgebrochen";
 if(uploadReceived!=uploadExpected || received!=uploadExpected)uploadError="Upload unvollstaendig";
 if(uploadError.isEmpty())flushUpload();
 if(uploadError.length()){abortUpload();return;}
 upload.close();
 if(sdman.exists(uploadTarget) || !sdman.rename(uploadTemp,uploadTarget)){
  uploadError="Speichern fehlgeschlagen";abortUpload();return;
 }
 uploadDone=true;uploadDuration=millis()-uploadStarted;
 uploadBuffer.reset();uploadInProgress=false;
}
void uploadReply(){
 if(!writeAllowed())return;
 if(!uploadDone || uploadError.length()){respond(400,uploadError.length()?uploadError:"Upload unvollstaendig");return;}
 respond(200,"Datei gespeichert");
}

void jsonReply(JsonDocument& d){String s;serializeJson(d,s);web.send(200,"application/json; charset=utf-8",s);}
}
void classicBegin(){
 guard=xSemaphoreCreateMutex();player.lockOutput=false;prefs.begin("kr-classic",false);batteryEnabled=prefs.getBool("battery",false);batteryScale=prefs.getFloat("scale",2.0f);
 autoplayEnabled=prefs.getBool("autoplay",false);autoplayPending=autoplayEnabled;lastStationID=prefs.getString("lastStation","");
 rfidEnabled=prefs.getBool("rfid",false);
 previousMediaStage=prefs.getUInt("mediaStage",0);
 csrf=String(esp_random(),HEX)+String(esp_random(),HEX);pinMode(CLASSIC_BATTERY_PIN,INPUT);analogSetPinAttenuation(CLASSIC_BATTERY_PIN,ADC_11db);
 bool loaded=false;for(const char* path:{"/data/classic.json","/data/classic.bak"}){File f=SPIFFS.open(path);if(f&&!deserializeJson(db,f)){loaded=true;break;}}
 if(!loaded){db.clear();db["stations"].to<JsonArray>();db["podcasts"].to<JsonArray>();db["playlists"].to<JsonArray>();
 File old=SPIFFS.open("/data/playlist.csv");while(old&&old.available()&&db["stations"].size()<40){String line=old.readStringUntil('\n');int tab=line.indexOf('\t'),end=line.indexOf('\t',tab+1);if(tab<1)continue;String u=line.substring(tab+1,end<0?line.length():end);u.trim();if(!urlOK(u))continue;auto station=db["stations"].add<JsonObject>();station["id"]=mediaHash(u);station["name"]=line.substring(0,tab);station["url"]=u;}saveDB();}
 if(!db["rfid"].is<JsonArray>())db["rfid"].to<JsonArray>();
 const char* headers[]={"X-KinderRadio-Token","Content-Type"};web.collectHeaders(headers,2);
 web.on("/",HTTP_GET,[]{
  web.sendHeader("Cache-Control","no-store");web.sendHeader("Content-Encoding","gzip");
  web.send_P(200,"text/html; charset=utf-8",reinterpret_cast<const char*>(classicPageGzip),sizeof(classicPageGzip));
 });
 web.on("/api/state",HTTP_GET,[]{JsonDocument d;d["version"]="2.1.10";d["token"]=csrf;d["message"]=message;d["playing"]=player.isRunning()&&!player.mediaPaused();d["paused"]=player.mediaPaused();d["connecting"]=player.isConnecting();d["title"]=progressive?progressive->title:active&&current<queue.size()?queue[current].title:String(config.station.name);d["streamTitle"]=player.isRunning()&&active&&current<queue.size()&&!queue[current].local?String(config.station.title):String("");d["progressivePlaying"]=progressivePlaying.load();d["progressiveWaiting"]=progressiveWaiting.load();d["downloadBusy"]=downloadBusy.load();d["downloadBytes"]=downloadBytes.load();d["downloadTotal"]=downloadTotal.load();d["buffering"]=downloadBusy&&(!progressivePlaying||progressiveWaiting);d["volume"]=config.store.volume;d["sd"]=sdman.ready;d["autoplay"]=autoplayEnabled;d["lastStationID"]=lastStationID;d["batteryEnabled"]=batteryEnabled;d["batteryVoltage"]=batteryV;d["batteryPercent"]=batteryPct;d["batteryScale"]=batteryScale;d["batteryLow"]=batteryEnabled&&batteryV>2.5f&&batteryV<3.4f;d["catalog"]=db;jsonReply(d);});
 web.on("/api/rfid",HTTP_GET,[]{JsonDocument d;d["enabled"]=rfidEnabled;d["ready"]=rfidReady;d["learning"]=rfidLearnUntil!=0;d["uid"]=rfidLastUID;d["sequence"]=rfidSequence;d["message"]=rfidMessage;jsonReply(d);});
 web.on("/api/sd-diagnostics",HTTP_GET,[]{
  bool mounted=sdReady();JsonDocument d;d["version"]="2.1.10";d["mounted"]=mounted;d["stage"]=sdman.mountError;d["attempts"]=sdman.mountAttempts;d["frequencyHz"]=sdman.mountFrequency;d["cs"]=SDC_CS;
#if defined(SD_SPIPINS)
  const int pins[]={SD_SPIPINS};d["sck"]=pins[0];d["miso"]=pins[1];d["mosi"]=pins[2];
#endif
  if(mounted){d["cardType"]=(int)sdman.cardType();d["cardBytes"]=sdman.cardSize();d["totalBytes"]=sdman.totalBytes();d["usedBytes"]=sdman.usedBytes();}
  jsonReply(d);
 });
 web.on("/api/files",HTTP_GET,[]{String path=web.arg("path");if(!pathOK(path,true)){respond(400,"Ungültiger Pfad");return;}if(!sdReady()){respond(503,String("SD-Karte konnte nicht eingebunden werden: ")+sdman.mountError+". Diagnose: /api/sd-diagnostics");return;}File dir=sdman.open(path);if(!dir||!dir.isDirectory()){respond(404,"Ordner fehlt");return;}JsonDocument d;auto arr=d["files"].to<JsonArray>();for(File f=dir.openNextFile();f;f=dir.openNextFile()){String name=f.name();String p=path=="/"?"/"+name:path+"/"+name;if(!pathOK(p)||name.endsWith(".kr-upload"))continue;if(arr.size()>=MAX_ITEMS){respond(413,"Mehr als 256 Einträge. Bitte in Unterordner aufteilen.");return;}auto o=arr.add<JsonObject>();o["name"]=name;o["path"]=p;o["directory"]=f.isDirectory();o["bytes"]=f.size();}d["path"]=path;d["freeBytes"]=sdman.totalBytes()-sdman.usedBytes();jsonReply(d);});
 web.on("/api/episodes",HTTP_GET,[]{JsonDocument d,result;bool more=false;int offset=(int)max(0L,web.arg("offset").toInt());if(!episodesFor(web.arg("id"),d,offset,&more)){respond(404,"Bitte Podcast aktualisieren");return;}result["episodes"].set(d);result["offset"]=offset;result["hasMore"]=more;jsonReply(result);});
 web.on("/api/action",HTTP_POST,[]{
  if(!writeAllowed())return;if(web.arg("plain").length()>24000){respond(413,"Anfrage zu groß");return;}
  JsonDocument in;if(deserializeJson(in,web.arg("plain"))){respond(400,"Ungültige Eingabe");return;}
  String op=in["op"]|"",path=in["path"]|"",id=in["id"]|"";
  if(op=="rfidEnabled"){
   bool enabled=in["enabled"]|false;if(prefs.putBool("rfid",enabled)!=1){respond(507,"Speichern fehlgeschlagen");return;}
   rfidEnabled=enabled;rfidInitialized=false;rfidReady=false;rfidLearnUntil=0;rfidPresence.held.clear();rfidMessage=enabled?"Leser wird geprüft":"RFID deaktiviert";respond(200,rfidMessage);return;
  }
  if(op=="rfidLearn"){
   if(!rfidEnabled||!rfidReady){respond(409,"Bitte RFID aktivieren und den Kartenleser prüfen");return;}
   rfidLearnUntil=millis()+60000;rfidLastUID="";rfidPresence.held.clear();rfidMessage="Bitte genau eine Karte auflegen (60 Sekunden)";respond(200,rfidMessage);return;
  }
  if(op=="rfidCancel"){rfidLearnUntil=0;respond(200,"Einlesen beendet");return;}
  if(op=="rfidSave"||op=="rfidDelete"){
   String uid=KinderRFID::uid(std::string((const char*)(in["uid"]|""))).c_str();
   if(uid.isEmpty()){respond(400,"Ungültige UID: 4, 7 oder 10 Bytes als Hexadezimalzahl erforderlich");return;}
   JsonDocument before;before.set(db);auto cards=db["rfid"].as<JsonArray>();auto card=findItem("rfid",uid);
   if(op=="rfidDelete"){
    if(card.isNull()){respond(404,"Karte fehlt");return;}
    for(size_t i=0;i<cards.size();++i)if(cards[i]["id"].as<String>()==uid){cards.remove(i);break;}
   }else{
    String name=in["name"]|"",kind=in["kind"]|"",target=in["target"]|"";name.trim();
    if(name.isEmpty()||name.length()>100||(kind!="stations"&&kind!="playlists"&&kind!="podcasts")||findItem(kind.c_str(),target).isNull()){respond(400,"Name oder Quelle ungültig");return;}
    if(card.isNull()){if(cards.size()>=80){respond(413,"Maximal 80 Karten");return;}card=cards.add<JsonObject>();card["id"]=uid;}
    card["name"]=name;card["kind"]=kind;card["target"]=target;card["resume"]=in["resume"]|true;
   }
   if(measureJson(db)>28000||!saveDB()){db.set(before);respond(507,"Speicher voll oder Speichern fehlgeschlagen");return;}
   respond(200,op=="rfidDelete"?"Zuordnung gelöscht":"Karte gespeichert");return;
  }
  if(op=="importStations"){
   String mode=in["mode"]|"";auto entries=in["entries"].as<JsonArray>();
   if((mode!="merge"&&mode!="replace")||entries.isNull()||entries.size()==0||entries.size()>40){respond(400,"Ungültiger Import (1 bis 40 Sender)");return;}
   JsonDocument candidate;candidate.set(db);auto dest=candidate["stations"].as<JsonArray>();if(mode=="replace")dest.clear();
   std::vector<String> seen;
   for(JsonObject entry:entries){
    String name=entry["name"]|"",url=entry["url"]|"";name.trim();
    bool bad=false;for(unsigned i=0;i<name.length();++i)if((unsigned char)name[i]<32)bad=true;
    for(unsigned i=0;i<url.length();++i)if((unsigned char)url[i]<=32)bad=true;
    if(name.length()==0||name.length()>160||!urlOK(url)||bad){respond(400,"Name oder Stream-Adresse ungültig");return;}
    for(const auto& prior:seen)if(prior==url){respond(400,"Doppelte Stream-Adresse im Import");return;}seen.push_back(url);
    JsonObject old;for(JsonObject station:db["stations"].as<JsonArray>())if(station["url"].as<String>()==url){old=station;break;}
    JsonObject item;for(JsonObject station:dest)if(station["url"].as<String>()==url){item=station;break;}
    if(item.isNull()){if(dest.size()>=40){respond(413,"Maximal 40 Sender insgesamt");return;}item=dest.add<JsonObject>();if(!old.isNull())item["id"]=old["id"];else item["id"]=String(esp_random(),HEX);}
    item["name"]=name;item["url"]=url;
   }
   for(JsonObject card:db["rfid"].as<JsonArray>())if(card["kind"]=="stations"){
    bool found=false;for(JsonObject station:dest)if(station["id"].as<String>()==card["target"].as<String>())found=true;
    if(!found){respond(409,"Ein entfernter Sender ist noch einer RFID-Karte zugewiesen. Bitte zuerst die Zuordnung ändern.");return;}
   }
   if(measureJson(candidate)>28000){respond(413,"Konfiguration zu groß");return;}
   JsonDocument before;before.set(db);db.set(candidate);if(!saveDB()){db.set(before);respond(507,"Import konnte nicht gespeichert werden");return;}
   respond(200,"Sender importiert");return;
  }
  if(op=="autoplay"){bool enabled=in["enabled"]|false;if(prefs.putBool("autoplay",enabled)!=1){respond(507,"Einstellung konnte nicht gespeichert werden");return;}autoplayEnabled=enabled;autoplayPending=false;respond(200,"Autoplay gespeichert");return;}
  if(op=="stop"){halt();respond(200,"Gestoppt");return;}
  if(op=="volume"){int v=in["value"]|0;player.setVol(constrain(v,0,254));respond(200,"Lautstärke geändert");return;}
  if(op=="next"||op=="previous"){if(progressive){respond(409,"Bitte Download abschließen oder Wiedergabe stoppen");return;}if(queue.empty()){respond(409,"Keine Wiedergabeliste aktiv");return;}startEntry(op=="next"?(current+1)%queue.size():(current+queue.size()-1)%queue.size(),false);respond(200,message);return;}
  if(op=="battery"){float scale=in["scale"]|2.0f;if(scale<1.0f||scale>4.0f){respond(400,"Kalibrierfaktor muss zwischen 1 und 4 liegen");return;}batteryEnabled=in["enabled"]|false;batteryScale=scale;prefs.putBool("battery",batteryEnabled);prefs.putFloat("scale",scale);respond(200,"Akku-Einstellung gespeichert");return;}
  if(op=="save"||op=="delete"){
   String kind=in["kind"]|"";if(kind!="stations"&&kind!="podcasts"&&kind!="playlists"){respond(400,"Unbekannte Sammlung");return;}
   if(op=="delete")for(JsonObject card:db["rfid"].as<JsonArray>())if(card["kind"].as<String>()==kind&&card["target"].as<String>()==id){respond(409,"Zuerst die RFID-Zuordnung dieser Quelle ändern oder löschen");return;}
   JsonDocument before;before.set(db);auto arr=db[kind].as<JsonArray>();
   if(op=="delete"){bool found=false;for(size_t i=0;i<arr.size();i++)if(arr[i]["id"].as<String>()==id){arr.remove(i);found=true;break;}if(!found){respond(404,"Eintrag fehlt");return;}}
   else {
    String name=in["name"]|"",url=in["url"]|"";name.trim();if(!name.length()||name.length()>160||(kind!="playlists"&&!urlOK(url))){respond(400,"Name oder HTTP(S)-Adresse ungültig");return;}
    auto o=findItem(kind.c_str(),id);if(o.isNull()){if(arr.size()>=40){respond(413,"Maximal 40 Einträge je Sammlung");return;}o=arr.add<JsonObject>();id=String(esp_random(),HEX);o["id"]=id;}
    o["name"]=name;if(kind=="playlists"){
     auto items=in["items"].as<JsonArray>();if(items.isNull()||items.size()>MAX_ITEMS){db.set(before);respond(400,"Ungültige Titelliste (maximal 256 Einträge)");return;}
     for(JsonVariant v:items)if(!pathOK(v.as<String>(),true)){db.set(before);respond(400,"Ungültiger Dateipfad");return;}o["items"].set(items);
    }else o["url"]=url;
   }
   if(measureJson(db)>28000||!saveDB()){db.set(before);respond(507,"Konfiguration konnte nicht gespeichert werden");return;}respond(200,"Gespeichert");return;
  }
  if(op=="refresh"){bool ok=refreshFeed(id);respond(ok?200:400,message);return;}
  if(op=="episode"){bool ok=playEpisode(id,in["episode"]|"",in["resume"]|true);respond(ok?200:400,message);return;}
  if(op=="station"||op=="playlist"){
   menu.clear();menu.push_back({"",(op=="station"?"stations:":"playlists:")+id,false});selected=0;chooseMenu();respond(active?200:400,message);return;
  }
  if(op=="clearCache"){
   halt();if(!sdReady()){respond(503,String("SD-Karte konnte nicht eingebunden werden: ")+sdman.mountError+". Diagnose: /api/sd-diagnostics");return;}if(sdman.exists("/.kinderradio")&&!removeTree("/.kinderradio")){respond(500,"Cache konnte nicht vollständig gelöscht werden");return;}respond(200,"Podcast-Cache und Abspielpositionen gelöscht");return;
  }
  if(!pathOK(path,op=="playFolder")){respond(400,"Ungültiger oder geschützter Pfad");return;}
  if(!sdReady()){respond(503,String("SD-Karte konnte nicht eingebunden werden: ")+sdman.mountError+". Diagnose: /api/sd-diagnostics");return;}
  halt();
  if(op=="mkdir"){if(sdman.exists(path)){respond(409,"Pfad existiert bereits");return;}respond(mkdirs(path)?200:500,"Ordner anlegen");return;}
  if(op=="remove"){
   if(!removeTree(path)){respond(500,"Löschen nicht vollständig möglich; Liste neu laden");return;}updateRefs(path,"");if(!saveDB()){respond(507,"Gelöscht, aber Playlist-Verweise konnten nicht gespeichert werden");return;}respond(200,"Gelöscht");return;
  }
  if(op=="rename"){
   String to=in["to"]|"";if(!pathOK(to)||sdman.exists(to)||!sdman.exists(path)||to.startsWith(path+"/")){respond(400,"Ziel ungültig oder bereits vorhanden");return;}
   if(!sdman.rename(path,to)){respond(500,"Umbenennen fehlgeschlagen");return;}updateRefs(path,to);if(!saveDB()){respond(507,"Umbenannt, aber Playlist-Verweise konnten nicht gespeichert werden");return;}respond(200,"Umbenannt");return;
  }
  if(op=="playFile"||op=="playFolder"){
   queue.clear();if(op=="playFolder"){if(!appendFolder(path)){queue.clear();respond(400,message);return;}}else {if(!audioPath(path)||!sdman.exists(path)){respond(400,"Audiodatei fehlt oder Format unbekannt");return;}queue.push_back({path.substring(path.lastIndexOf('/')+1),path,true});}
   if(queue.empty()){respond(404,"Keine Audiodateien");return;}bool ok=startEntry(0,false);respond(ok?200:400,message);return;
  }
  respond(400,"Unbekannte Aktion");
 });
 web.on("/api/upload",HTTP_POST,uploadReply,[]{
  HTTPUpload& part=web.upload();
  switch(part.status){
   case UPLOAD_FILE_START:beginUpload();break;
   case UPLOAD_FILE_WRITE:writeUpload(part.buf,part.currentSize);break;
   case UPLOAD_FILE_END:finishUpload(part.totalSize);break;
   case UPLOAD_FILE_ABORTED:uploadError="Upload abgebrochen";abortUpload();break;
  }
 });
 web.on("/api/upload-raw",HTTP_POST,uploadReply,[]{
  if(web.header("Content-Type").startsWith("multipart/")){
   uploadError="Bitte Webseite neu laden";web.client().stop();return;
  }
  HTTPRaw& part=web.raw();
  switch(part.status){
   case RAW_START:beginUpload();if(uploadError.length())web.client().stop();break;
   case RAW_WRITE:writeUpload(part.buf,part.currentSize);if(uploadError.length())web.client().stop();break;
   case RAW_END:finishUpload(part.totalSize);break;
   case RAW_ABORTED:if(uploadError.isEmpty())uploadError="Upload abgebrochen";abortUpload();break;
  }
 });
 web.onNotFound([]{respond(404,"Nicht gefunden");});web.enableDelay(false);web.begin();
}
void classicLoop(){
 ++classicLoopCount;classicLoopAt=millis();
 if(!guard)return;xSemaphoreTake(guard,portMAX_DELAY);web.handleClient();
 if(menuClickPending){menuClickPending=false;chooseMenu();}
 updateAdminQR();
 if(playbackClickPending.exchange(false)){
  if(active&&current<queue.size()&&queue[current].local){
   if(player.toggleMediaPause()){checkpoint();message=player.mediaPaused()?"Pause – Druecken: weiter":"Wiedergabe fortgesetzt";}
  }else if(active||streamRetryAt){halt();}
  else if(!queue.empty()){streamRetryCount=0;startEntry(current,true);}
 }
 pollProgressive();
 rfidPoll();
 if(autoplayPending&&network.status==CONNECTED){autoplayPending=false;auto station=findItem("stations",lastStationID);if(!station.isNull()){clearMedia();queue.push_back({station["name"].as<String>(),station["url"].as<String>(),false});startEntry(0,false);}}
 if(endPending){endPending=false;checkpoint(true);active=false;if(current+1<queue.size())startEntry(current+1,false);}
 if(active&&!player.isRunning()&&player.status()==STOPPED){
  active=false;message=player.lastConnectionError().isEmpty()?String(config.station.title):player.lastConnectionError();
  if(current<queue.size()&&!queue[current].local&&streamRetryCount<3){
   ++streamRetryCount;streamRetryAt=millis()+1000*streamRetryCount;retryView=streamRetryCount;
  }else if(message.length())config.setTitle(message.c_str());
 }
 if(streamRetryAt&&(int32_t)(millis()-streamRetryAt)>=0){
  streamRetryAt=0;
  if(!startEntry(current,false)&&streamRetryCount<3){++streamRetryCount;streamRetryAt=millis()+1000*streamRetryCount;retryView=streamRetryCount;}
 }
 unsigned previousPlayback=playbackView.load();
 if(streamRetryAt)playbackView=5;
 else if(active){
  if(player.mediaPaused())playbackView=4;
  else if(player.isConnecting())playbackView=1;
  else if(player.lastAudioOutput() && millis()-player.lastAudioOutput()<1500)playbackView=3;
  else playbackView=2;
 }else playbackView=0;
 if(playbackView==3&&previousPlayback!=3)playbackStartedAt=millis();
 if(playbackView==3){if(!streamHealthyAt)streamHealthyAt=millis();if(millis()-streamHealthyAt>30000)streamRetryCount=0;}
 else streamHealthyAt=0;
 if(active&&millis()-savedAt>15000)checkpoint();
 if(millis()-batteryAt>3000){batteryAt=millis();if(batteryEnabled){uint32_t sum=0;int valid=0;for(int i=0;i<16;i++){uint32_t reading=analogReadMilliVolts(CLASSIC_BATTERY_PIN);if(reading>100){sum+=reading;valid++;}}float v=valid>=8?sum/(valid*1000.0f)*batteryScale:0;batteryV=batteryV==0?v:batteryV*.8f+v*.2f;batteryPct=(v<2.5f||v>4.5f)?-1:constrain((int)((batteryV-3.3f)/.9f*100),0,100);}else{batteryV=0;batteryPct=-1;}}
 xSemaphoreGive(guard);
}
bool classicActive(){return active;}
void classicStop(){halt();}
bool classicEOF(){if(!active)return false;endPending=true;return true;}
void classicMenu(){++encoderMenus;if(uploadInProgress){uploadCancel=true;return;}if(downloadBusy&&!progressivePlaying){downloadCancel=true;return;}if(closeAdminQR())return;if(!guard)return;xSemaphoreTake(guard,portMAX_DELAY);if(menuOpen){menuOpen=false;display.putRequest(NEWMODE,PLAYER);}else menuHome();xSemaphoreGive(guard);}
bool classicTurn(int delta){if(uploadInProgress)return true;if(qrVisible)return true;if(downloadBusy&&!progressivePlaying)return true;if(!menuOpen){if(active){int v=constrain((int)config.store.volume+delta*(int)config.store.volsteps,0,254);player.setVol(v);return true;}return false;}xSemaphoreTake(guard,portMAX_DELAY);if(!menu.empty())selected=(selected+menu.size()+(delta>0?1:-1))%menu.size();xSemaphoreGive(guard);return true;}
bool classicClick(){++encoderClicks;if(uploadInProgress){uploadCancel=true;return true;}if(downloadBusy&&!progressivePlaying){downloadCancel=true;return true;}if(closeAdminQR())return true;if(!menuOpen){if(active||streamRetryAt||!queue.empty()){playbackClickPending=true;return true;}return false;}xSemaphoreTake(guard,portMAX_DELAY);menuClickPending=true;xSemaphoreGive(guard);return true;}
bool classicDraw(){
 static bool painted=false;
 static String lastHeader, lastRows[4];
 static uint32_t lastSample=0;
 if(uploadInProgress){
  static uint32_t drawn=0;if(millis()-drawn<150)return true;drawn=millis();painted=false;
  dsp.clearDsp();dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);
  dsp.setCursor(0,0);dsp.print("MP3 / Datei-Upload");
  dsp.setCursor(0,20);dsp.print(uploadExpected?uint32_t(uint64_t(uploadReceived)*100/uploadExpected):0);dsp.print(" %");
  dsp.setCursor(0,45);dsp.print("Druecken: Abbruch");dsp.display();return true;
 }
 if(downloadBusy&&(!progressivePlaying||(progressiveWaiting&&!menuOpen&&!player.mediaPaused()))){
  painted=false;
  dsp.clearDsp();dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);dsp.setCursor(0,0);dsp.print("Podcast / Datei");
  dsp.setCursor(0,12);dsp.print(downloadCancel?"Abbruch...":downloadPhase==1?"Verbinde...":progressiveWaiting?"Puffer nachladen...":"Download laeuft...");
  uint32_t done=downloadBytes.load(),total=downloadTotal.load();char line[32];
  if(total)snprintf(line,sizeof(line),"%lu / %lu MB",(unsigned long)(done/1048576),(unsigned long)(total/1048576));else snprintf(line,sizeof(line),"%lu KB geladen",(unsigned long)(done/1024));
  dsp.setCursor(0,25);dsp.print(line);dsp.drawRect(0,37,126,8,1);
  if(total)dsp.fillRect(1,38,(int)((uint64_t)done*124/total),6,1);else dsp.fillRect(1+(millis()/150)%112,38,12,6,1);
  dsp.setCursor(0,52);dsp.print(progressivePlaying?"Druecken: Pause":"Druecken: Abbruch");dsp.display();return true;
 }
 if(!menuOpen&&!qrVisible&&(playbackView==1||playbackView==2||playbackView==4||playbackView==5||(playbackView==3&&millis()-playbackStartedAt.load()<1200))){
  static unsigned previous=99;static uint32_t shownAt=0;
  unsigned state=playbackView.load();
  if(previous==state&&millis()-shownAt<250)return true;
  previous=state;shownAt=millis();painted=false;
  dsp.clearDsp();dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);
  dsp.setCursor(0,0);dsp.print("KinderRadio");dsp.setCursor(0,22);
  dsp.print(state==1?"Verbinde...":state==2?"Puffer wird geladen":state==4?"II Pause":state==3?"> Wiedergabe":"Verbindung erneuern");
  dsp.setCursor(0,42);
  if(state==5){dsp.print("Versuch ");dsp.print(retryView.load());dsp.print("/3");}
  else dsp.print(state==4?"Druecken: weiter":state==2?"Verbunden / lade...":state==3?"Audio laeuft":"Bitte kurz warten");
  dsp.display();return true;
 }
 if(!guard||(!menuOpen&&!qrVisible)){painted=false;return false;}
 if(painted && !qrVisible && millis()-lastSample<50)return true;
 if(xSemaphoreTake(guard,0)!=pdTRUE)return true;
 lastSample=millis();
 if(qrVisible){
  painted=false;
  ++qrDrawCount;
  dsp.clearDsp();dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);
  // Normal-polarity QR: black modules on a lit white field, with four-module quiet zone.
  if(qrSize){int side=qrSize+8;dsp.fillRect(1,1,side,side,1);for(int y=0;y<qrSize;y++)for(int x=0;x<qrSize;x++)if(qrModules[y*25+x])dsp.drawPixel(5+x,5+y,0);}
  dsp.setCursor(39,2);dsp.print("Webinterface");dsp.setCursor(39,14);dsp.print(qrSize?"QR scannen":"IP eingeben");
  dsp.setCursor(39,26);dsp.print(network.status==SOFT_AP?"Radio-WLAN":"Gleiches WLAN");
  dsp.setCursor(0,42);dsp.print(qrIP);dsp.print(":8080");
  dsp.setCursor(0,54);dsp.print("Druecken: zurueck");dsp.display();xSemaphoreGive(guard);return true;
 }
 String header=menuTitle, rows[4];
 size_t first=selected>1?selected-1:0;
 int highlight=selected-first;
 for(size_t i=first;i<menu.size()&&i<first+4;i++)rows[i-first]=menu[i].title;
 xSemaphoreGive(guard);
 bool changed=!painted || header!=lastHeader;
 for(int i=0;i<4;i++){
   String shown=utf8Rus(rows[i].c_str(),false);
   if(i==highlight && shown.length()>20){
     size_t offset=(millis()/700)%(shown.length()+5);
     shown=shown+"     "+shown;
     shown=shown.substring(offset);
   }
   rows[i]=String(i==highlight?">":" ")+shown.substring(0,20);
   if(rows[i]!=lastRows[i])changed=true;
 }
 if(!changed)return true;
 dsp.clearDsp();dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);
 dsp.setCursor(0,0);dsp.print(utf8Rus(header.c_str(),false));lastHeader=header;
 for(int i=0;i<4;i++){
   dsp.setCursor(0,14+i*11);dsp.print(rows[i]);lastRows[i]=rows[i];
 }
 dsp.display();painted=true;return true;
}
void classicDrawBattery(){
 if(display.mode()==PLAYER){
  dsp.fillRect(1,40,9,10,0);
  if(playbackView==3){
  // A filled play triangle remains visible even during silent audio.
  for(int x=0;x<5;++x)dsp.drawFastVLine(2+x,41+x/2,7-x,1);
  }
 }
 if(!guard||xSemaphoreTake(guard,0)!=pdTRUE)return;if(!batteryEnabled){xSemaphoreGive(guard);return;}dsp.fillRect(98,0,30,8,0);dsp.setFont(nullptr);dsp.setTextSize(1);dsp.setTextColor(1);dsp.setCursor(98,0);if(batteryPct<0)dsp.print("?BAT");else{dsp.print(batteryPct);dsp.print('%');}if(batteryPct>=0&&batteryV<3.4f)dsp.drawRect(97,0,31,9,1);xSemaphoreGive(guard);}

String classicDiagnostics(){JsonDocument d;unsigned stage=mediaStage.load();d["version"]="2.1.10";d["stage"]=mediaStages[stage<=10?stage:0];d["previousBootStage"]=mediaStages[previousMediaStage<=10?previousMediaStage:0];d["resetReason"]=(int)esp_reset_reason();d["progressivePlaying"]=progressivePlaying.load();d["progressiveWaiting"]=progressiveWaiting.load();d["downloadBusy"]=downloadBusy.load();d["downloadBytes"]=downloadBytes.load();d["downloadTotal"]=downloadTotal.load();d["uploadBytes"]=uploadReceived;d["uploadDurationMs"]=uploadDuration;d["connecting"]=player.isConnecting();d["connectionError"]=player.lastConnectionError();d["paused"]=player.mediaPaused();d["playbackState"]=playbackView.load();d["streamRetryCount"]=streamRetryCount;d["sdReadRetries"]=player.sdReadRetries;d["sdRefreshRetries"]=sdRefreshRetries;d["streamRebuffers"]=player.liveUnderruns;d["streamCapacityBytes"]=player.streamCapacity;d["streamBufferedBytes"]=player.streamBuffered;d["streamTargetBytes"]=player.streamTarget;d["psramBytes"]=ESP.getPsramSize();d["wifiRSSI"]=WiFi.RSSI();d["internalHeapFree"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["internalHeapLargestBlock"]=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);d["heapFree"]=ESP.getFreeHeap();d["heapMin"]=ESP.getMinFreeHeap();d["loopStackFreeAtStage"]=mediaStackFree.load();d["classicLoopCount"]=classicLoopCount.load();d["classicLoopGapMs"]=(uint32_t)(millis()-classicLoopAt.load());d["displayReady"]=display.ready();d["displayMode"]=(int)display.mode();d["menuOpen"]=menuOpen.load();d["encoderClicks"]=encoderClicks.load();d["encoderMenus"]=encoderMenus.load();d["encoderButtonLevel"]=digitalRead(ENC_BTNB);d["qrVisible"]=qrVisible.load();d["qrSize"]=qrSize.load();d["qrEncodeResult"]=qrEncodeResult.load();d["qrDrawCount"]=qrDrawCount.load();String result;serializeJson(d,result);return result;}

bool classicMenuOpen(){return menuOpen.load();}
