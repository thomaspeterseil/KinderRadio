from pathlib import Path
import subprocess,tempfile
base=Path(__file__).resolve().parents[1]
s=(base/'yoRadio/src/displays/widgets/pages.cpp').read_text()
def method(start):
 a=s.index(start);b=s.index('{',a);depth=1;i=b+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
code=r'''
#include <vector>
#include <algorithm>
#include <cassert>
int deleted=0;
struct Widget {virtual ~Widget(){++deleted;}};
struct Page {std::vector<Widget*> _widgets;void setActive(bool){}~Page();};
struct {void setScrollId(void*){}void clearDsp(){}} dsp;
struct Pager {std::vector<Page*> _pages;bool removePage(Page*);};
'''+method('bool Pager::removePage(')+method('Page::~Page()')+r'''
int main(){Pager p;auto page=new Page();for(int i=0;i<32;i++)page->_widgets.push_back(new Widget());p._pages.push_back(page);assert(p.removePage(page));assert(deleted==32&&p._pages.empty());assert(!p.removePage(page));assert(deleted==32);}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Actual page removal/destructor: all 32 widgets destroyed once, repeated removal safe; ASan/UBSan passed.')
