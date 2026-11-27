from pathlib import Path
import subprocess, tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/audioI2S/Audio.cpp').read_text()
code=s[s.index('size_t AudioBuffer::freeSpace()'):s.index('uint8_t* AudioBuffer::getWritePtr()')]
stub=r'''
#include <cassert>
#include <cstddef>
#include <cstdint>
struct AudioBuffer{
 uint8_t data[16],*m_buffer=data,*m_writePtr=data,*m_readPtr=data,*m_endPtr=data+16;
 size_t m_buffSize=16,m_dataLength=0,m_freeSpace=0,m_writeSpace=0;
 bool m_f_start=true;size_t getReadPos(){return m_readPtr-m_buffer;}
 size_t freeSpace(),writeSpace(),bufferFilled();void bytesWritten(size_t),bytesWasRead(size_t);
};
'''
test=r'''
int main(){
 for(size_t off=0;off<16;off++){
  AudioBuffer q;q.bytesWritten(off);q.bytesWasRead(off);
  assert(q.freeSpace()==15);
  for(size_t n=15;n;){auto w=q.writeSpace();assert(w>0 && w<=n);q.bytesWritten(w);n-=w;}
  assert(q.bufferFilled()==15 && q.freeSpace()==0 && q.writeSpace()==0);
  q.bytesWasRead(15);assert(q.bufferFilled()==0 && q.freeSpace()==15);
 }}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(stub+code+test)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Audio ring buffer: exact drain, fill and wrap verified at every offset.')
