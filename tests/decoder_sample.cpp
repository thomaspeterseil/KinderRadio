#include "../yoRadio/src/audioI2S/mp3_decoder/mp3_decoder.h"
#include <fstream>
#include <vector>
#include <cassert>
int main(int argc,char**argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});assert(b.size()>1000);assert(MP3Decoder_AllocateBuffers());size_t pos=0;int good=0;short pcm[2304];while(pos+200<b.size()){int sync=MP3FindSyncWord(b.data()+pos,b.size()-pos);if(sync<0)break;pos+=sync;int left=b.size()-pos,before=left;int result=MP3Decode(b.data()+pos,&left,pcm,0);int used=before-left;if(result==0){good++;assert(MP3GetSampRate()>0);assert(MP3GetChannels()==1||MP3GetChannels()==2);}pos+=used>0?used:1;}printf("Decoded %d MP3 frames; sample rate %d, channels %d\n",good,MP3GetSampRate(),MP3GetChannels());MP3Decoder_FreeBuffers();assert(good>30);}
