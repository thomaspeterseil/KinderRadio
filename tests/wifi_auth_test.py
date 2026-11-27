from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/core/netserver.cpp').read_text()
a=s.index('static bool wifiWizardAuthSupported(');b=s.index('\n}',a)+2
code='''#include <cassert>
enum wifi_auth_mode_t {WIFI_AUTH_OPEN, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK, WIFI_AUTH_ENTERPRISE, WIFI_AUTH_WPA3_PSK, WIFI_AUTH_WPA2_WPA3_PSK};
'''+s[a:b]+'''
int main(){
 for(auto auth:{WIFI_AUTH_OPEN,WIFI_AUTH_WPA_PSK,WIFI_AUTH_WPA2_PSK,WIFI_AUTH_WPA_WPA2_PSK,WIFI_AUTH_WPA3_PSK,WIFI_AUTH_WPA2_WPA3_PSK})assert(wifiWizardAuthSupported(auth));
 assert(!wifiWizardAuthSupported(WIFI_AUTH_WEP));assert(!wifiWizardAuthSupported(WIFI_AUTH_ENTERPRISE));assert(!wifiWizardAuthSupported(static_cast<wifi_auth_mode_t>(99)));
}
'''
code='#include <initializer_list>\n'+code
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Actual WLAN auth filter: WPA3 and WPA2/WPA3 allowed; existing personal modes preserved; WEP/Enterprise/unknown rejected. No hardware connection test.')
