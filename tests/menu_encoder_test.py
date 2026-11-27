from pathlib import Path
import subprocess, tempfile
base=Path(__file__).resolve().parents[1]
source=base/'yoRadio/src'
controls=(source/'core/controls.cpp').read_text()
assert 'setClickTicks(classicMenuOpen()?0:BTN_CLICK_TICKS)' in controls
classic=(source/'core/classic.cpp').read_text()
menu=classic[classic.index(' String header=menuTitle'):classic.index('void classicDrawBattery')]
assert menu.index('xSemaphoreGive(guard)') < menu.index('dsp.clearDsp()')
assert menu.index('if(!changed)return true;') < menu.index('dsp.display()')
shim="""
#pragma once
#include <algorithm>
using std::max;
using boolean=bool;
constexpr int INPUT=0,INPUT_PULLUP=2,LOW=0,HIGH=1;
extern unsigned long now;
inline unsigned long millis(){return now;}
inline int digitalRead(int){return 0;}
inline void pinMode(int,int){}
"""
test="""
#include "OneButton.h"
#include <cassert>
unsigned long now=0;
int singles=0,doubles=0,longs=0;
OneButton b;
void hold(bool level,int duration){while(duration--){b.tick(level);++now;}}
int main(){
 b.setDebounceTicks(25);b.setClickTicks(0);b.setPressTicks(600);
 b.attachClick([](){++singles;});b.attachDoubleClick([](){++doubles;});
 b.attachLongPressStart([](){++longs;});
 hold(true,8);hold(false,40);assert(!singles);
 hold(true,45);hold(false,35);assert(singles==1);
 hold(true,40);hold(false,35);assert(singles==2);
 hold(true,700);hold(false,50);assert(longs==1 && singles==2);
 b.setClickTicks(300);
 hold(true,50);hold(false,70);hold(true,50);hold(false,310);
 assert(doubles==1 && singles==2);
}
"""
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'Arduino.h').write_text(shim);(p/'main.cpp').write_text(test)
 lib=source/'OneButton'
 subprocess.run(['clang++','-std=c++17','-I'+tmp,'-I'+str(lib),str(lib/'OneButton.cpp'),str(p/'main.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Encoder timing simulation passed: bounce, two menu confirmations, long press and player double click. Menu display lock and unchanged-frame guards checked.')
