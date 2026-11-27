#pragma once
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <atomic>
#include <memory>
#include <new>

// The worker touches only its own HTTP connection. No SD, decoder, display or
// Classic state may be accessed here. Shared ownership survives cancellation.
inline bool validPodcastRange(const String& range,uint32_t offset,uint32_t total){
 unsigned long first=0,last=0,size=0;int consumed=0;
 return total>offset && sscanf(range.c_str(),"bytes %lu-%lu/%lu%n",&first,&last,&size,&consumed)==3 &&
        consumed==(int)range.length() && first==offset && size==total && last==total-1;
}
struct PodcastReconnect {
 WiFiClient plain;WiFiClientSecure tls;HTTPClient http;
 String sourceURL,validator;uint32_t received=0,total=0;
 const uint8_t* roots=nullptr;size_t rootsLength=0;
 std::atomic<bool> done{false},cancelled{false};bool started=false,success=false;
 inline static std::atomic<bool> busy{false};
 bool connect(){
  http.setConnectTimeout(3000);http.setTimeout(3000);http.setReuse(false);tls.setHandshakeTimeout(3);
  const char* headers[]={"Content-Range","Content-Encoding","Transfer-Encoding"};http.collectHeaders(headers,3);
  if(!http.begin(sourceURL.startsWith("https:")?static_cast<NetworkClient&>(tls):static_cast<NetworkClient&>(plain),sourceURL))return false;
  tls.setCACertBundle(roots,rootsLength);
  http.setUserAgent("KinderRadio/2.1");http.addHeader("Accept-Encoding","identity");
  http.addHeader("Range","bytes="+String(received)+"-");
  if(validator.length())http.addHeader("If-Range",validator);
  if(cancelled.load())return false;
  int status=http.GET();
  String encoding=http.header("Content-Encoding"),transfer=http.header("Transfer-Encoding");encoding.toLowerCase();transfer.toLowerCase();
  return !cancelled.load()&&status==206&&validPodcastRange(http.header("Content-Range"),received,total)&&
         http.getSize()==(int)(total-received)&&(encoding.isEmpty()||encoding=="identity")&&(transfer.isEmpty()||transfer=="identity");
 }
 static void run(void* argument){
  auto holder=static_cast<std::shared_ptr<PodcastReconnect>*>(argument);auto job=*holder;delete holder;
  if(!job->cancelled.load())job->success=job->connect();
  if(job->cancelled.load()||!job->success){job->success=false;job->http.end();}
  job->done.store(true);job.reset();busy.store(false);vTaskDelete(nullptr);
 }
 static void launch(const std::shared_ptr<PodcastReconnect>& job){
  if(job->started||busy.exchange(true))return;
  job->started=true;
  auto holder=new(std::nothrow) std::shared_ptr<PodcastReconnect>(job);
  if(!holder||xTaskCreate(run,"PodcastConnect",12288,holder,1,nullptr)!=pdPASS){
   delete holder;job->done.store(true);busy.store(false);
  }
 }
};
