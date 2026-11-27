from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
a=s.index('bool Audio::toggleMediaPause()');b=s.index('bool Audio::pauseResume()',a)
method=s[a:b]
# These guards ensure that the owning loop preserves the active decoder/session.
assert 'if(m_mediaPaused){vTaskDelay(1);return;}' in s
assert 'm_mediaPaused=false;' in s[s.index('uint32_t Audio::stopSong()'):]
code=r'''
#include <atomic>
#include <cassert>
using i2s_port_t=int;int clears=0;void i2s_zero_dma_buffer(int){++clears;}
constexpr int AUDIO_LOCALFILE=1;
struct Audio{std::atomic<bool> m_mediaPaused{false};bool m_f_running=true,audiofile=true;int mode=1,m_i2s_num=0;int getDatamode(){return mode;}bool toggleMediaPause();};
'''+method+r'''
int main(){Audio a;for(int i=0;i<20;i++){assert(a.toggleMediaPause());assert(a.m_mediaPaused&&a.m_f_running&&a.audiofile);assert(a.toggleMediaPause());assert(!a.m_mediaPaused&&a.m_f_running&&a.audiofile);}assert(clears==20);
a.mode=2;assert(!a.toggleMediaPause());a.mode=1;a.audiofile=false;assert(!a.toggleMediaPause());a.audiofile=true;a.m_f_running=false;assert(!a.toggleMediaPause());}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'t.cpp'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Actual pause toggle: repeated pause/resume preserves session/file; stopped and stream sessions rejected; loop guard checked.')
