#include "../yoRadio/src/core/rss_items.h"
#include "../yoRadio/src/tinyxml2/tinyxml2.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace KinderRSS;
std::vector<Item> collect(const std::string& xml,bool valid=true){std::istringstream input(xml);std::vector<Item> rows;auto r=parse([&](){return input.get();},[&](const Item&i){rows.push_back(i);return true;});assert(r.valid==valid);return rows;}
int main(int argc,char**argv){
 std::string longText(2000000,'x');auto rows=collect("<rss><channel><item id='x'><title><![CDATA[Grüße & <Test>]]></title><description><![CDATA["+longText+"</item><item>]]></description><!-- </item> --><pubDate>Heute</pubDate><enclosure url='https://test/a?x=1&amp;y=2' type='audio/mpeg'/></item></channel></rss>");
 assert(rows.size()==1&&rows[0].title=="<![CDATA[Grüße & <Test>]]>"&&rows[0].date=="Heute");
 tinyxml2::XMLDocument d;assert(d.Parse(rows[0].enclosure.c_str())==0);assert(std::string(d.RootElement()->Attribute("url"))=="https://test/a?x=1&y=2");
 collect("<rss><channel><item><title>Bad",false);collect("<html></html>",false);
 auto many=collect("<rss><channel>"+std::string("<item><title>1</title><enclosure url='a&gt;b'/></item><item><title>2</title><enclosure url='b'/></item>")+"</channel></rss>");assert(many.size()==2&&many[1].title=="2");
 if(argc>1){std::ifstream f(argv[1]);unsigned count=0,audio=0;auto r=parse([&](){return f.get();},[&](const Item&i){++count;tinyxml2::XMLDocument e;if(e.Parse(i.enclosure.c_str())==0){auto p=e.RootElement();if(p&&p->Attribute("url"))++audio;}return true;});assert(r.valid&&count==314&&audio==314);std::cout<<"Real Freak Show feed: "<<count<<" items, "<<audio<<" enclosures; all imported.\n";}
 std::cout<<"RSS tests passed (2 MB show notes, CDATA, comments, entities, attributes, truncated input).\n";
}
