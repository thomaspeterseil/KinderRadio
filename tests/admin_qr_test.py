from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/core/classic.cpp').read_text()
code=s[s.index('std::atomic<bool> qrVisible'):s.index('File upload;')]+s[s.index('bool classicClick()'):s.index('bool classicDraw()')]
stub=r'''
bool uploadInProgress=false,uploadCancel=false;
#include <atomic>
bool progressivePlaying=false;int streamRetryAt=0;std::atomic<bool> playbackClickPending{false};
#include <string>
#include <cassert>
#include <cstdint>
#include <vector>
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}bool isEmpty()const{return empty();}};
constexpr int CONNECTED=1,SOFT_AP=2,WL_CONNECTED=3;
struct{int status=CONNECTED;}network;
struct IP{String value;String toString(){return value;}};
struct{int link=WL_CONNECTED;String ip="192.168.123.123";int status(){return link;}IP localIP(){return {ip};}IP softAPIP(){return {"192.168.4.1"};}}WiFi;
int guard=1,portMAX_DELAY=0,current=0,halts=0;bool active=false,downloadCancel=false,menuClickPending=false;std::vector<int>queue;void xSemaphoreTake(int,int){}void xSemaphoreGive(int){}void halt(){++halts;}void startEntry(int,bool){}
std::atomic<int> qrEncodeResult{0};std::atomic<uint32_t> encoderClicks{0};
String message,encoded;bool menuOpen=false,downloadBusy=false;uint32_t now=100;uint32_t millis(){return now;}
using esp_qrcode_handle_t=const uint8_t*;
struct esp_qrcode_config_t{void(*display_func)(esp_qrcode_handle_t);int max_qrcode_version,qrcode_ecc_level;};
#define ESP_QRCODE_CONFIG_DEFAULT() esp_qrcode_config_t{nullptr,10,0}
constexpr int ESP_QRCODE_ECC_LOW=0;int fakeSize=25;
int esp_qrcode_get_size(esp_qrcode_handle_t){return fakeSize;}bool esp_qrcode_get_module(esp_qrcode_handle_t,int x,int y){return (x+y)%2==0;}
int esp_qrcode_generate(esp_qrcode_config_t*c,const char*t){assert(c->max_qrcode_version==2);encoded=t;c->display_func(nullptr);return 0;}
'''
test=r'''
int main(){
 updateAdminQR();assert(!qrVisible&&encoded.empty());
 network.status=SOFT_AP;updateAdminQR();showAdminQR();assert(!qrVisible&&encoded.empty());
 network.status=CONNECTED;updateAdminQR();assert(!qrVisible);
 showAdminQR();assert(qrVisible&&encoded=="http://192.168.123.123:8080"&&qrSize==25);
 now+=500000;updateAdminQR();assert(qrVisible); // no timeout
 WiFi.ip="192.168.1.99";updateAdminQR();assert(qrVisible&&encoded=="http://192.168.1.99:8080");
 active=true;assert(classicClick()&&!qrVisible&&halts==0);updateAdminQR();assert(!qrVisible);
 showAdminQR();network.status=SOFT_AP;updateAdminQR();assert(!qrVisible);showAdminQR();assert(!qrVisible);
 network.status=CONNECTED;updateAdminQR();assert(!qrVisible);showAdminQR();WiFi.link=0;updateAdminQR();assert(!qrVisible);showAdminQR();assert(!qrVisible);
 WiFi.link=WL_CONNECTED;WiFi.ip="0.0.0.0";showAdminQR();assert(!qrVisible);
 WiFi.ip="192.168.1.2";updateAdminQR();assert(!qrVisible);fakeSize=29;showAdminQR();assert(qrVisible&&qrSize==0);
}

'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
print('Actual QR state functions: no automatic display, AP/offline/zero-IP rejected, manual LAN URL, persistent view, address refresh, disconnect closes, reconnect stays closed, dismiss without stopping playback and matrix bounds passed. QR encoder mocked.')
