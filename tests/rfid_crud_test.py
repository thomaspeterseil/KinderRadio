from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/core/classic.cpp').read_text()
a=s.index('  if(op=="rfidSave"||op=="rfidDelete")');b=s.index('  if(op=="importStations")',a)
code=s[a:b].replace('.isEmpty()', '.empty()').replace('name.trim();','')
inc=base/'libraries/ArduinoJson/src'
if not inc.exists():inc=Path(__file__).resolve().parents[1]/'libraries/ArduinoJson/src'
stub=r'''
#include <ArduinoJson.h>
#include <string>
#include <cassert>
#include "rfid_helpers.h"
using String=std::string;JsonDocument db;int result=0;bool saveOK=true;
void respond(int c,const char*){result=c;}bool saveDB(){return saveOK;}
JsonObject findItem(const char*k,const String&id){for(JsonObject o:db[k].as<JsonArray>())if(o["id"].as<String>()==id)return o;return {};}
void action(JsonDocument&in){String op=in["op"]|"";
'''
test=r'''
}
int main(){db["rfid"].to<JsonArray>();db["stations"].add<JsonObject>()["id"]="s";db["podcasts"].add<JsonObject>()["id"]="p";
 JsonDocument in;in["op"]="rfidSave";in["uid"]="04:aa:bb:cc";in["name"]="Karte";in["kind"]="stations";in["target"]="s";action(in);assert(result==200&&db["rfid"].size()==1&&db["rfid"][0]["id"]=="04AABBCC");
 in["kind"]="podcasts";in["target"]="p";in["resume"]=false;action(in);assert(result==200&&db["rfid"].size()==1&&db["rfid"][0]["kind"]=="podcasts"&&!db["rfid"][0]["resume"].as<bool>());
 saveOK=false;in["name"]="Changed";action(in);assert(result==507&&db["rfid"][0]["name"]=="Karte");saveOK=true;
 in["target"]="missing";action(in);assert(result==400&&db["rfid"].size()==1);
 in["op"]="rfidDelete";action(in);assert(result==200&&db["rfid"].size()==0);action(in);assert(result==404);
 in["uid"]="bad!";action(in);assert(result==400);
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-I'+str(inc),'-I'+str(base/'yoRadio/src/core'),str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
print('Actual RFID CRUD branch (host String, trimmed fixture names): create/normalized UID/update/no duplicate/delete/invalid source/invalid UID/save-failure rollback passed.')
