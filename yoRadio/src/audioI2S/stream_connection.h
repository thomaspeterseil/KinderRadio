#pragma once
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <atomic>
#include <memory>

// The worker owns its socket until completion. Cancellation never destroys a
// socket while mbedTLS is using it. Only one handshake runs at a time.
struct StreamConnection {
    WiFiClient plain;
    WiFiClientSecure tls;
    String hostname, request, error;
    uint16_t port=0, timeout=10000;
    bool secure=false, started=false, success=false;
    std::atomic<bool> done{false}, cancelled{false};
    static std::atomic<bool> workerBusy;

    WiFiClient* socket() { return secure ? static_cast<WiFiClient*>(&tls) : &plain; }
    static void run(void* argument) {
        auto holder=static_cast<std::shared_ptr<StreamConnection>*>(argument);
        auto job=*holder;
        delete holder;
        if(!job->cancelled.load()) {
            // Preserve the radio's existing stream TLS policy.
            job->tls.setInsecure();
            job->tls.setHandshakeTimeout((job->timeout+999)/1000);
            job->socket()->setTimeout(job->timeout);
            job->success=job->socket()->connect(job->hostname.c_str(),job->port,job->timeout);
            if(job->success && !job->cancelled.load()) {
                job->success=job->socket()->print(job->request)==job->request.length();
            }
            if(!job->success) {
                char detail[128]={};
                int code=job->secure ? job->tls.lastError(detail,sizeof(detail)) : 0;
                job->error=String(job->secure?"TLS":"TCP")+" "+job->hostname+":"+job->port;
                job->error+=code ? " ("+String(code)+"): "+detail : ": Verbindung fehlgeschlagen";
            }
        }
        if(job->cancelled.load() || !job->success) job->socket()->stop();
        job->done.store(true);
        job.reset();
        workerBusy.store(false);
        vTaskDelete(nullptr);
    }
    static void launch(const std::shared_ptr<StreamConnection>& job) {
        if(job->started || workerBusy.exchange(true)) return;
        job->started=true;
        auto holder=new std::shared_ptr<StreamConnection>(job);
        if(xTaskCreate(run,"RadioConnect",12288,holder,1,nullptr)!=pdPASS) {
            delete holder;
            job->error="Zu wenig Speicher zum Verbindungsaufbau";
            job->done.store(true);
            workerBusy.store(false);
        }
    }
};
