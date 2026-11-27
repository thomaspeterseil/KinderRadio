#pragma once
#include <stdint.h>
#include <algorithm>
namespace KinderProgressive {
constexpr uint32_t initialBuffer=64*1024, refillBuffer=16*1024, publishBlock=32*1024;
inline uint32_t readable(uint32_t position,uint32_t published,uint32_t capacity){return position>=published?0:std::min(capacity,published-position);}
inline bool ready(uint32_t published,uint32_t total,uint32_t resume){return published>=total || (published>=initialBuffer && published>=resume && published-resume>=initialBuffer);}
inline bool waitForData(bool complete,uint32_t available,bool waiting){return !complete && available<(waiting?refillBuffer:1);}
}
