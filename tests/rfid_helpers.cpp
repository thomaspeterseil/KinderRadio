#include "../yoRadio/src/core/rfid_helpers.h"
#include <cassert>
#include <iostream>
using namespace KinderRFID;
int main(){
 assert(uid("ab:cd:01:23")=="ABCD0123");assert(uid("01 02 03 04 05 06 07")=="01020304050607");assert(uid("00010203040506070809").size()==20);
 assert(uid("123").empty()&&uid("GGGGGGGG").empty()&&uid("0001020304").empty());
 assert(date("Thu, 01 Jan 1970 01:00:01 +0100")==1);
 assert(date("Sun, 01 Nov 2026 12:00:00 +0100")==date("01 Nov 2026 11:00 GMT"));
 assert(date("Sun, 01 Nov 2026 12:00:00 EST")==date("01 Nov 2026 17:00:00 +0000"));
 assert(date("01 Nov 2026 12:00:00 CST")==date("01 Nov 2026 18:00:00 +0000"));
 assert(date("02 Nov 2026 00:00:00 +0200")<date("01 Nov 2026 23:00:00 +0000"));
 assert(!date("31 Feb 2026 12:00:00 GMT")&&!date("29 Feb 2025 00:00:00 GMT"));assert(date("29 Feb 2024 00:00:00 GMT"));assert(!date("nonsense")&&!date("01 Nov 2026 12:00:00 ABC"));
 Presence p;assert(p.seen("A",100));assert(!p.seen("A",200));p.absent(300);assert(!p.seen("A",400));p.absent(1000);assert(p.seen("A",1001));assert(p.seen("B",1002));assert(!p.seen("B",1003));
 p.lastSeen=0xfffffff0;p.held="B";p.absent(700);assert(p.held.empty());
 std::cout<<"UID validation, date/timezones, held/replaced/reinserted card and millis rollover passed\n";
}
