#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "packet.h"
#ifdef RECEIVER
#include "setup_web.h"
#endif
#ifndef TAP_GROUP
#define TAP_GROUP 0x44534231u
#endif
namespace {
constexpr int signalPin=4;
constexpr uint8_t channel=6;
constexpr uint32_t group=TAP_GROUP;
volatile uint32_t hits=0;
#ifdef RECEIVER
TapFilter filter;
QueueHandle_t received;
// UART requests and SD transfers can block the web task. Keep pulse
// generation independent, including while the access point is running.
void deliverPulses(void *) {
    uint32_t ts=0;
    for(;;) {
        if(xQueueReceive(received,&ts,portMAX_DELAY) && uint32_t(micros()-ts)<10000) {
            digitalWrite(signalPin,HIGH);
            delayMicroseconds(400);
            digitalWrite(signalPin,LOW);
            ++hits;
        }
    }
}
void receive(const uint8_t *,const uint8_t *bytes,int len) {
    if(len!=sizeof(TapPacket)) return;
    TapPacket p;
    memcpy(&p,bytes,sizeof p);
    if(filter.accept(p,group)) {
        uint32_t timestamp=micros();
        xQueueSend(received,&timestamp,0);
    }
}
#else
uint8_t dest[6]={255,255,255,255,255,255};
QueueHandle_t taps;
TapPacket packet{tapType,group,0,0};
void IRAM_ATTR knock() {
    static uint32_t last=0;
    uint32_t now=micros();
    if(last && uint32_t(now-last)<25000) return;
    last=now;
    BaseType_t wake=pdFALSE;
    xQueueSendFromISR(taps,&now,&wake);
    if(wake) portYIELD_FROM_ISR();
}
#endif
void check(esp_err_t result) {
    if(result!=ESP_OK) for(;;){Serial.println(esp_err_to_name(result));delay(1000);}
}
}
void setup() {
    Serial.begin(115200);
#ifdef RECEIVER
    // Q1 on the receiver harness pulls J2.38 LOW during each pulse.
    pinMode(signalPin,OUTPUT);
    digitalWrite(signalPin,LOW);
#endif
    WiFi.mode(WIFI_STA);
    check(esp_wifi_set_ps(WIFI_PS_NONE));
    check(esp_wifi_set_channel(channel,WIFI_SECOND_CHAN_NONE));
    check(esp_now_init());
#ifdef RECEIVER
    SetupWeb::begin();
    received=xQueueCreate(4,sizeof(uint32_t));
    if(!received) check(ESP_ERR_NO_MEM);
    if(xTaskCreate(deliverPulses,"tap",2048,nullptr,4,nullptr)!=pdPASS) check(ESP_ERR_NO_MEM);
    check(esp_now_register_recv_cb(receive));
#else
    packet.session=esp_random()|1;
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr,dest,sizeof dest);
    peer.channel=channel;
    check(esp_now_add_peer(&peer));
    taps=xQueueCreate(4,sizeof(uint32_t));
    if(!taps) check(ESP_ERR_NO_MEM);
    pinMode(signalPin,INPUT_PULLDOWN);
    attachInterrupt(signalPin,knock,RISING);
#endif
}
void loop() {
#ifdef RECEIVER
    if(!SetupWeb::service()) delay(1);
#else
    uint32_t ts=0;
    if((xQueueReceive(taps,&ts,pdMS_TO_TICKS(5)) && uint32_t(micros()-ts)<10000)
       || (Serial.available() && Serial.read()=='t')) {
        ++packet.seq;
        if(esp_now_send(dest,reinterpret_cast<uint8_t*>(&packet),sizeof packet)==ESP_OK) ++hits;
    }
#endif
    static uint32_t previous=0;
    if(previous!=hits && Serial) { previous=hits; Serial.printf("taps %lu\n",(unsigned long)hits); }
}
