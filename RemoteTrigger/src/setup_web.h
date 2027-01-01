#pragma once
#include <WebServer.h>
#include "../../Prototype_2_STM32F405/audio_latency/src/h743/link.h"
#include "page.h"

namespace SetupWeb {
WebServer server(80);
Link::Reader reader;
unsigned requestId;
bool active=false;
char password[13];
uint32_t activity,heartbeat;
String rpc(const char *cmd) {
    unsigned id=++requestId;
    Link::send(Serial1,id,cmd);
    uint32_t started=millis();
    bool loading=!strncmp(cmd,"LOAD ",5) || !strncmp(cmd,"SAVE ",5) || !strncmp(cmd,"TEMP ",5) || !strncmp(cmd,"EDIT ",5);
    while(millis()-started<(loading?120000u:5000u)) {
        while(Serial1.available()) {
            auto result=reader.read(Serial1.read());
            if(result && reader.id==id) return String(result);
        }
        delay(1);
    }
    return "TIMEOUT";
}
void stop() {
    active=false;
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    esp_wifi_set_channel(6,WIFI_SECOND_CHAN_NONE);
    rpc("LIVE");
}
void api() {
    // No CORS. Only same-origin requests with a custom header can change state.
    if(server.hostHeader()!="192.168.4.1" || server.header("X-Digi")!="1") {
        server.send(403,"text/plain","Origin");return;
    }
    String body=server.arg("plain");
    if(body!="STATE")activity=millis();
    String reply="ERR";
    if(body.startsWith("BLOCK ")) {
        int space=body.indexOf(' ',6);
        if(space>6 && space<15 && body.length()<=8220) {
            unsigned offset=body.substring(6,space).toInt();
            for(unsigned pos=space+1;pos<body.length();pos+=1024) {
                String part="DATA "+String(offset)+" "+body.substring(pos,pos+1024);
                reply=rpc(part.c_str());
                if(reply!="OK") break;
                offset+=512;
            }
        }
    } else if(body.length()<=512 && body.indexOf('\n')<0 && body.indexOf('\r')<0 &&
        (body=="STATE" || body=="PAUSE" || body=="COUNT" || body=="STOMP" || body=="HEARA" || body=="HEARB" || body=="GET" || body=="FILLA" || body=="FILLB" || body=="LISTEN" || body=="QUIET" || body=="KITS" || body.startsWith("BEGIN ") || body=="END" || body=="ABORT" || body=="LIVE" ||
         body.startsWith("LOAD ") || body.startsWith("EDIT ") || body.startsWith("SAVE ") || body.startsWith("TEMP ") || body.startsWith("TEST "))) {
        reply=rpc(body.c_str());
    }
    bool ok=reply!="ERR" && reply!="TIMEOUT" && reply!="KIT_BUSY";
    server.send(ok?200:409,"text/plain",reply);
    if(body=="LIVE" && ok) {delay(150);stop();}
}
bool sync() {
    heartbeat=millis();
    return rpc((String("OPEN ")+password).c_str())=="OK";
}
void start() {
    snprintf(password,sizeof password,"%08lx%04lx",(unsigned long)esp_random(),(unsigned long)(esp_random()&65535));
    if(!sync()) {Serial.println("Check H743 UART");return;}
    if(!WiFi.softAP("DigiStompBox",password,6,false,1)) {stop();return;}
    server.begin();
    activity=millis();
    active=true;
}
void begin() {
    Serial1.setRxBufferSize(1024);
    Serial1.begin(460800,SERIAL_8N1,5,6);
    pinMode(9,INPUT_PULLUP);
    requestId=esp_random();
    const char *headers[]={"X-Digi"};
    server.collectHeaders(headers,1);
    server.on("/",HTTP_GET,[](){
        server.sendHeader("Cache-Control","no-store");
        server.sendHeader("X-Frame-Options","DENY");
        server.send_P(200,"text/html; charset=utf-8",page);
    });
    server.on("/api",HTTP_POST,api);
}
bool service() {
    static uint32_t since=0;
    static bool held=false;
    if(digitalRead(9)) {since=0;held=false;}
    else if(!since) since=millis();
    else if(!held && millis()-since>=1500) {
        held=true;
        if(active) stop(); else start();
    }
    if(!active) return false;
    server.handleClient();
    if(active && (millis()-activity>600000 || (millis()-heartbeat>5000 && !sync()))) stop();
    delay(1);
    return true;
}
}
