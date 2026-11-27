#pragma once
#include <string>
#include <cctype>
// Bounded-memory RSS 2 item extractor: descriptions and show notes never accumulate.
namespace KinderRSS {
struct Item {std::string title, date, enclosure;};
struct Result {bool valid=false, stopped=false;unsigned items=0;};
template<class Read,class Emit> Result parse(Read read,Emit emit) {
 Result result; Item item; std::string text, token; int depth=0,itemDepth=-1,captureDepth=-1;int capture=0;bool fieldOverflow=false,rss=false,closed=false;
 auto append=[&](char c){if(capture){if(text.size()<2048)text+=c;else fieldOverflow=true;}};
 auto until=[&](const std::string& end,bool keep){std::string tail;int c;while((c=read())>=0){tail+=(char)c;if(tail.size()>end.size()){if(keep)append(tail[0]);tail.erase(0,1);}if(tail==end)return true;}return false;};
 int ch;
 while((ch=read())>=0){
  if(ch!='<'){append((char)ch);continue;}
  token="<";char quote=0;bool tooLong=false,special=false,ended=false;
  while((ch=read())>=0){char c=(char)ch;if(token.size()<4096)token+=c;else tooLong=true;
   if(token=="<!--"){if(!until("-->",false))return result;special=true;break;}
   if(token=="<![CDATA["){if(capture){for(char a:std::string("<![CDATA["))append(a);}if(!until("]]>",true))return result;if(capture){for(char a:std::string("]]>"))append(a);}special=true;break;}
   if(quote){if(c==quote)quote=0;}else if(c=='\''||c=='\"')quote=c;else if(c=='>'){ended=true;break;}
  }
  if(special)continue;if(!ended)return result;
  if(token.compare(0,2,"<?")==0)continue;
  if(token.compare(0,2,"<!")==0)return result; // no DTD / external entities
  bool end=token.size()>1&&token[1]=='/';size_t from=end?2:1,to=from;
  while(to<token.size()&&!std::isspace((unsigned char)token[to])&&token[to]!='/'&&token[to]!='>')++to;
  std::string name=token.substr(from,to-from);bool self=token.size()>2&&token[token.size()-2]=='/';
  if(end){
   if(capture&&depth==captureDepth){if(!fieldOverflow){if(capture==1)item.title=text;else item.date=text;}capture=0;text.clear();}
   if(name=="item"&&depth==itemDepth){++result.items;if(!emit(item)){result.valid=true;result.stopped=true;return result;}itemDepth=-1;}
   if(name=="rss"){closed=true;}
   if(depth<=0)return result;--depth;continue;
  }
  if(name=="rss"&&depth==0)rss=true;
  if(name=="item"&&rss&&itemDepth<0&&!self){item=Item{};itemDepth=depth+1;}
  else if(itemDepth>=0&&depth==itemDepth){
   if((name=="title"||name=="pubDate")&&!self){capture=name=="title"?1:2;captureDepth=depth+1;text.clear();fieldOverflow=false;}
   if(name=="enclosure"&&!tooLong){item.enclosure=token;if(!self)item.enclosure+="</enclosure>";}
  }
  if(!self)++depth;
 }
 result.valid=rss&&closed&&depth==0&&itemDepth<0;return result;
}
}
