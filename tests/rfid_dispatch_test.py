from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/core/classic.cpp').read_text();code=s[s.index('void rfidPoll()'):s.index('bool flushUpload(')]
inc=base/'libraries/ArduinoJson/src'
if not inc.exists():inc=Path(__file__).resolve().parents[1]/'libraries/ArduinoJson/src'
stub=r'''
#include <ArduinoJson.h>
#include <string>
#include <vector>
#include <cassert>
#include "rfid_helpers.h"
using String=std::string;
constexpr int OUTPUT=1,HIGH=1,SDC_CS=1,NEWMODE=1,PLAYER=1;
#define SD_SPIPINS 3,4,2
uint32_t now=1000;uint32_t millis(){return now;}
void pinMode(int,int){}void digitalWrite(int,int){}
struct{void begin(int,int,int,int){}}SDSPI;
struct MFRC522{
 enum{ComIrqReg=3,VersionReg=1,STATUS_TIMEOUT=1,STATUS_OK=0,STATUS_COLLISION=2};
 struct{uint8_t size=4;uint8_t uidByte[10]={4,0xaa,0xbb,0xcc};}uid;
 bool present=false;int initCount=0;
 void PCD_Init(){++initCount;}int PCD_ReadRegister(int reg){if(reg==VersionReg)return 0x92;return present?0x30:0x01;}
 int PICC_WakeupA(uint8_t*,uint8_t*){return present?STATUS_OK:STATUS_TIMEOUT;}
 bool PICC_ReadCardSerial(){return true;}void PICC_HaltA(){}void PCD_StopCrypto1(){}
}rfid;
bool wakePending=false;uint32_t lastWakeCheck=0;void beginWake(){}int checkWake(uint8_t irq){return irq==0x30?MFRC522::STATUS_OK:MFRC522::STATUS_TIMEOUT;}
bool rfidEnabled=false,rfidInitialized=false,rfidReady=false,menuOpen=false,active=false;
uint32_t rfidLearnUntil=0,rfidPollAt=0,rfidSequence=0;
String rfidMessage,rfidLastUID,message;
KinderRFID::Presence rfidPresence;
JsonDocument db;
JsonObject findItem(const char*k,const String&id){for(JsonObject o:db[k].as<JsonArray>())if(o["id"].as<String>()==id)return o;return {};}
struct Entry{String title,path;bool local;};std::vector<Entry>menu;int selected=0,starts=0,podcasts=0;bool lastResume=false;
void chooseMenu(){++starts;active=true;}
bool latestPodcast(const String&,bool resume){++podcasts;lastResume=resume;return true;}
struct{void putRequest(int,int){}}display;
'''
test=r'''
void tick(int ms=200){now+=ms;rfidPoll();now+=3;rfidPoll();}
void remove(){rfid.present=false;tick(800);}
int main(){
 rfidPoll();assert(!rfid.initCount);rfidEnabled=true;tick();assert(rfidReady&&rfid.initCount==1);
 auto c=db["rfid"].add<JsonObject>();c["id"]="04AABBCC";c["name"]="Test";c["kind"]="stations";c["target"]="s1";
 db["stations"].add<JsonObject>()["id"]="s1";
 rfidLearnUntil=now+60000;rfid.present=true;tick();assert(rfidLastUID=="04AABBCC"&&!rfidLearnUntil&&starts==0);
 tick();assert(starts==0);remove();rfid.present=true;tick();assert(starts==1);tick();assert(starts==1);
 remove();rfid.uid.uidByte[0]=5;rfid.present=true;tick();assert(starts==1&&active); // unknown card preserves playback
 remove();rfid.uid.uidByte[0]=4;c["target"]="missing";rfid.present=true;tick();assert(starts==1);
 remove();c["kind"]="podcasts";c["target"]="p1";c["resume"]=false;db["podcasts"].add<JsonObject>()["id"]="p1";rfid.present=true;tick();assert(podcasts==1&&!lastResume&&starts==1);
 remove();c["kind"]="playlists";c["target"]="l1";db["playlists"].add<JsonObject>()["id"]="l1";rfid.present=true;tick();assert(starts==2&&menu[0].path=="playlists:l1");
 remove();rfidLearnUntil=now+100;tick();assert(!rfidLearnUntil);
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-I'+str(inc),'-I'+str(base/'yoRadio/src/core'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Actual RFID polling with fake reader: disabled/init/learn without play/held card/reinsert/unknown/missing target/station/playlist/podcast/learn timeout passed.')
