from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1];s=(base/'yoRadio/src/core/classic.cpp').read_text()
a=s.index('  if(op=="importStations")');b=s.index('  if(op=="autoplay")',a)
code=s[a:b].replace('.isEmpty()', '.empty()').replace('name.trim();','').replace('String(esp_random(),HEX)', 'std::to_string(++seq)')
inc=base/'libraries/ArduinoJson/src'
if not inc.exists():inc=Path(__file__).resolve().parents[1]/'libraries/ArduinoJson/src'
stub=r'''
#include <ArduinoJson.h>
#include <string>
#include <vector>
#include <cassert>
using String=std::string;JsonDocument db;int result=0;bool saveOK=true;int seq=0;
void respond(int c,const char*){result=c;}bool saveDB(){return saveOK;}
bool urlOK(const String&s){return s.size()<1500&&(s.find("http://")==0||s.find("https://")==0);}
void action(JsonDocument&in){String op=in["op"]|"";
'''
test=r'''
}
int main(){db["stations"].to<JsonArray>();db["rfid"].to<JsonArray>();auto s=db["stations"].add<JsonObject>();s["id"]="old";s["name"]="Old";s["url"]="https://example.org/a";
JsonDocument in;in["op"]="importStations";in["mode"]="merge";auto e=in["entries"].add<JsonObject>();e["name"]="Changed";e["url"]="https://example.org/a";action(in);assert(result==200&&db["stations"].size()==1&&db["stations"][0]["id"]=="old");
e=in["entries"].add<JsonObject>();e["name"]="New";e["url"]="https://example.org/b";action(in);assert(result==200&&db["stations"].size()==2);
saveOK=false;in["entries"][0]["name"]="Fail";action(in);assert(result==507&&db["stations"][0]["name"]=="Changed");saveOK=true;
auto card=db["rfid"].add<JsonObject>();card["kind"]="stations";card["target"]="old";in["mode"]="replace";in["entries"].as<JsonArray>().remove(0);action(in);assert(result==409&&db["stations"].size()==2);
in["entries"][0]["url"]="https://example.org/a";action(in);assert(result==200&&db["stations"].size()==1&&db["stations"][0]["id"]=="old");
in["entries"].add<JsonObject>().set(in["entries"][0]);action(in);assert(result==400&&db["stations"].size()==1);
in["entries"].as<JsonArray>().remove(1);in["entries"][0]["name"]="bad\nname";action(in);assert(result==400);
}
'''
with tempfile.TemporaryDirectory() as folder:
 p=Path(folder);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-I'+str(inc),str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
print('Actual station import: merge, replace, ID preservation, RFID protection, duplicates, save rollback passed')
