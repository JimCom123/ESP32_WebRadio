//Network Radio
//
// Board Manager ESP32 3.2.0 or 3.1.1
//  ESP32 Dev Module
//   Flash 8MB
//   Huge App 3MB/1MB
//   PSRAM ENABLE

// Board Mmanager ESP32 3.2.0 or 3.1.1
// ESP32 S3 DEV Module
// USB CDC On Boot: "Disabled"
// CPU Frequency: "240MHz (WiFi)"
// Core Debug Level: "None"
// USB DFU On Boot: "Disabled"
// Erase All Flash Before Sketch Upload: "Disabled"
// Events Run On: "Core 1"
// Flash Mode: "QIO 80MHz"
// Flash Size: “16MB (128Mb)”
// JTAG Adapter: "Disabled"
// Arduino Runs On: "Core 1”
// USB Firmware MSC On Boot: "Disabled"
// Partition Scheme: "16M Flash (3MB APP/9.9MB FATFS)"
// PSRAM: "OPI PSRAM"
// Upload Mode: "UART0 / Hardware CDC"
// Upload Speed: "921600”
// USB Mode: "Hardware CDC and JTAG"
// Zigbee Mode: "Disabled"

#define DEBUG
//#define DEBUG_MSG
#define S3

#include <chip-debug-report.h>
#include "Arduino.h"                // IDE 2.3.4
#include "WiFi.h"
// Library zip install from: https://github.com/schreibfaul1/ESP32-audioI2S  3.0.13
#include "Audio.h"                  // ESP32-audioI2S Version 3.1.0n
#include <Wire.h>
#include <Adafruit_GFX.h>           // 1.12.0
#include <Adafruit_SSD1306.h>       // 2.5.13
#include <string.h>

// OLED setting
#define SCREEN_WIDTH    128         // OLED display width,  in pixels
#define SCREEN_HEIGHT    64         // OLED display height, in pixels
#define SCREEN_ADDRESS 0x3c         // I2C address 0x3C

//#define I2C_CLKRATE_100K   100000   // Speed of I2C bus 100KHz
#define I2C_CLKRATE_400K   400000   // Speed of I2C bus 400KHz
//#define I2C_CLKRATE_1M    1000000   // Speed of I2C bus 1MHz
//#define I2C_CLKRATE_2M    2000000   // Speed of I2C bus 2MHz

// Digital input for Volume Control 
#define vol  21                     // Playback Volume Level 0...21
// ADC Sample
#define smpl 30 //40
//I2S IRAM Safe
#define CONFIG_I2S_ISR_IRAM_SAFE 1

////////////////////////////////////////////////////////
#ifndef S3   //// For ESP32-DevKitC-VE ESP32-WROVER-E
// I2C pins
#define I2C_SDA       21            // I2C Data  pin
#define I2C_SCL       22            // I2C Clock pin
// Digital output for PCM5102A
#define I2S_DOUT      25            // DIN connection IO25
#define I2S_BCLK      27            // Bit clock IO27
#define I2S_LRC       26            // Left Right Clock IO26
// Station Channel Selector for 8 channels
#define ADC_Tune      36
// Wifi Network Selector for 3 networks
#define WIFI1         18
#define WIFI2         19
#endif

////////////////////////////////////////////////////////
#ifdef S3     //// For ESP32-S3-WROOM-1-N16R8
// I2C pins
#define I2C_SDA        8            // I2C Data  pin for S3
#define I2C_SCL        9            // I2C Clock pin for S3
// Digital output for PCM5102A
#define I2S_DOUT      41            // DIN connection for S3
#define I2S_BCLK      42            // Bit clock for S3
#define I2S_LRC       40            // Left Right Clock for S3
//m_i2s_chan_cfg.dma_desc_num = 16; // number of DMA buffer
//m_i2s_chan_cfg.dma_frame_num = 512; // I2S frame number in one DMA buffer.

// Station Channel Selector for 8 channels
#define ADC_Tune       5            // ADC for S3
// Wifi Network Selector for 3 networks
#define WIFI1         38            // Switch for S3
#define WIFI2         39            // Switch for S3
#endif

Audio audio;
#define OLED_RESET       -1         // Reset unused  -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//WiFi network SSID and password
String ssid0 =     "Buffalo-G-28D1";
String password0 = "cx4rxidhrk547";
String ssid1 =     "106F3FDCA637"; 
String password1 = "iw2n55e6nh9ki";
String ssid2 =     "MediaPad M5"; 
String password2 = "af99662cd5ae";

//Station URLs
String stations[] ={
        "https://radio-stream.nhk.jp/hls/live/2023229/nhkradiruakr1/master.m3u8",    // NHK JOAK R1
        "https://radio-stream.nhk.jp/hls/live/2023508/nhkradirubkr1/master.m3u8",    // NHK JOBK R1
        "https://radio-stream.nhk.jp/hls/live/2023507/nhkradiruakfm/master.m3u8",    // NHK JOAK FM
        "https://radio-stream.nhk.jp/hls/live/2023509/nhkradirubkfm/master.m3u8",    // NHK JOBK FM
        "https://radio-stream.nhk.jp/hls/live/2023501/nhkradiruakr2/master.m3u8",    // NHK JOAB R2
        "http://as-hls-ww-live.akamaized.net/pool_01505109/live/ww/bbc_radio_one/bbc_radio_one.isml/bbc_radio_one-audio%3d128000.norewind.m3u8",         // BBC1
        "http://as-hls-ww-live.akamaized.net/pool_74208725/live/ww/bbc_radio_two/bbc_radio_two.isml/bbc_radio_two-audio%3d128000.norewind.m3u8",         // BBC2
        "http://as-hls-ww-live.akamaized.net/pool_23461179/live/ww/bbc_radio_three/bbc_radio_three.isml/bbc_radio_three-audio%3d128000.norewind.m3u8",       // BBC3
        "http://as-hls-ww-live.akamaized.net/pool_81827798/live/ww/bbc_6music/bbc_6music.isml/bbc_6music-audio%3d128000.norewind.m3u8",            // BBC6
        "http://as-hls-ww-live.akamaized.net/pool_92079267/live/ww/bbc_1xtra/bbc_1xtra.isml/bbc_1xtra-audio%3d128000.norewind.m3u8",             // BBC1 Extra
//        "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_one_dance&bitrate=128000",   // BBC1 Dance
        "https://streaming.live365.com/a49833",                                      // KJAZZ 88.1
        "https://relax.stream.publicradio.org/relax.aac",                            // Your Classical - Relax
        "https://lullabies.stream.publicradio.org/lullabies.aac",                    // Your Classical - Sleep
        "https://peacefulpiano.stream.publicradio.org/peacefulpiano.aac",            // Your Classical - Peaceful Piano
//        "https://playerservices.streamtheworld.com/api/livestream-redirect/AFNP_TKOAAC.aac",  // AFN Tokyo
//        "https://playerservices.streamtheworld.com/api/livestream-redirect/AFNP_OKNAAC.aac",  // AFN OKINAWA
        "https://listen7.myradio24.com/69366",                                       // Pyongyang FM
        "https://icecast-vgtrk.cdnvideo.ru/mayakfm_aac_64kbps",                      // Radio Mayak

//        "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_fourfm&bitrate=128000",      // BBC4
//        "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_five_live&bitrate=128000",   // BBC5 Live
//        "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_four_extra&bitrate=128000",  // BBC4 Extra
//        "https://cast1.torontocast.com/jsakura",                                     // J-pop
//        "https://streaming.live365.com/a45189_2",                                    // KJAZZ 88.1 BEBOP
//        "https://streaming.live365.com/a45189",                                      // KJAZZ 88.1 BEBOP
//        "http://icestreaming.rai.it/3.mp3",                                          // RAI3
//        "http://icestreaming.rai.it/5.mp3",                                          // RAI3 Classica
//        "http://icestreaming.rai.it/4.mp3",                                          // RAI Tutta Italiana
//        "http://icestreaming.rai.it:80/10.mp3",                                      // RAI 7 Live
//        "https://orf-live.ors-shoutcast.at/oe3-q1a",                                 // ORF Hitradio Ö3
//        "https://orf-live.ors-shoutcast.at/fm4-q1a",                                 // ORF FM4
//        "http://s3.voscast.com:10038/stream",                                        // Beautiful Instrumentals
//        "http://listen.181fm.com/181-power_128k.mp3",                                // 181.FM Power181 (Top 40)
//        "http://ais-sa2.cdnstream1.com/b22139_128mp3",                               // 101 SMOOTH JAZZ
//        "http://relax.stream.publicradio.org/relax.mp3",                             // Your Classical - Relax
//        "https://relax.stream.publicradio.org/relax.aac",                            // Your Classical - Relax
//        "https://lullabies.stream.publicradio.org/lullabies.aac",                    // Your Classical - Sleep
//        "https://peacefulpiano.stream.publicradio.org/peacefulpiano.aac",            // Your Classical - Peaceful piano
};
//Station names
String station_name[] = {
        " JOAK  R1 ",   // 00
        " JOBK  R1 ",   // 01
        " JOAK  FM ",   // 02
        " JOBK  FM ",   // 03
        " JOAB  R2 ",   // 04
        " BBC  One ",   // 05
        " BBC  Two ",   // 06
        "BBC  Three",   // 07
        " BBC  Six ",   // 08
        "BBC1 Extra",   // 09
        "KJazz 88.1",   // 10
        "  Relax   ",   // 11
        "  Sleep   ",   // 12
        "  Piano   ",   // 13
//        "AFN Tokyo ",   // 12
//        " AFN OKA  ",   // 13
        "Pyongyang ",   // 14
        "  Mayak   ",   // 15

//        "BBC  Four ",   //
//        "BBC  Five ",   //
//        "BBC4 Extra",   //
//        "JPopSakura",   //
//        "KJazzBEBOP",   //
//        "   RAI3   ",   //
//        "RAI3Classica", //
//        "RAI Italiana", //
//        "RAI 7 Live",   //
//        "ORF Hitradio Ö3",  //
//        "ORF FM4",      //
//        "Beautiful Instrumentals",
//        "181.FM Power181-Top40",
//        "101 SMOOTH JAZZ",
//        "Your Classical-Relax",
};

uint8_t stations_vol[] ={
        11, // NHK JOAK R1
        11, // NHK JOBK R1
        11, // NHK JOAK FM
        11, // NHK JOBK FM
        11, // NHK JOAB
        11, // BBC1
        11, // BBC2
        13, // BBC3
        11, // BBC6
        11, // BBC1 Extra
        11, // KJAZZ 88.1
        10, // Relax
        10, // Sleep
        10, // Piano
         6, // Pyongyang FM
        14, // Radio Mayak
};

uint8_t cur_gateway ;         // current gateway No.
uint16_t cur_station;         // current station No.
uint16_t prev_station;        // current station No.
uint8_t i,j,k;
uint8_t reconnect = 0;

String str1 = "";
String str2 = "";
String str  = "";

bool shouldPrintChipDebugReport(void) {
  return true;
}

void setup() {
#ifdef DEBUG
    delay(1000);
    printBeforeSetupInfo();
#endif

    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    // values can be between -40 ... +6 (dB)
    audio.setTone(1, 0, 3);
    audio.setVolume(0); // 0...21

#ifdef DEBUG
    Serial.begin(115200);
#endif
    if (! Wire.begin()) { //I2C_SDA, I2C_SCL)) {  // I2C bus setup
#ifdef DEBUG
       Serial.println("Failed to I2C");
#endif
    }
   Wire.setClock(I2C_CLKRATE_400K); // Set the I2C bus rate

    // Setup OLED
    // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
   if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
#ifdef DEBUG
     Serial.println(F("SSD1306 allocation failed"));
#endif
    for(;;); // Don't proceed, loop forever
    }

    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("   ESP32");
    display.println(" Web Radio");
    display.display();

    analogReadResolution(8);
    analogSetAttenuation(ADC_11db);
    pinMode(ADC_Tune, ANALOG);
    pinMode(WIFI1,INPUT_PULLUP);
    pinMode(WIFI2,INPUT_PULLUP);

    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("   ESP32");
    display.println(" Web Radio");
    display.println("");
    display.setTextSize(1);

    station_sel16();

    WiFi.disconnect();
    WiFi.mode(WIFI_STA);

    //WiFi network selector
    if((digitalRead(WIFI1)==LOW)&&(digitalRead(WIFI2)==HIGH)) {
        WiFi.begin(ssid1.c_str(), password1.c_str());
        display.println(ssid1.c_str());
#ifdef DEBUG
        Serial.println(ssid1.c_str());
#endif
    }
    else if((digitalRead(WIFI1)==HIGH)&&(digitalRead(WIFI2)==LOW)) {
        WiFi.begin(ssid2.c_str(), password2.c_str());
        display.println(ssid2.c_str());
#ifdef DEBUG
        Serial.println(ssid2.c_str());
#endif
    }
    else {
        WiFi.begin(ssid0.c_str(), password0.c_str());
        display.println(ssid0.c_str());
#ifdef DEBUG
        Serial.println(ssid0.c_str());
#endif
    }
    display.display();

    while (WiFi.status() != WL_CONNECTED) {
#ifdef DEBUG
        Serial.print(".");
#endif
        delay(250);
    }
#ifdef DEBUG
    Serial.println("");
    Serial.println("WiFi start");
    long rssi = WiFi.RSSI(); // rcvd sig strength indicator(dBm)
    Serial.println(rssi);
#endif
    prev_station = -1;
}

void loop() {
    vTaskDelay(1);
    station_sel16();
    audio.loop();
    if(cur_station != prev_station) {
      prev_station = cur_station;
      display.clearDisplay();
      display.setTextSize(2);
      display.setTextColor(WHITE);
      display.setCursor(0, 20);
      display.println(station_name[cur_station]);
      display.display();
      audio.setVolume(stations_vol[cur_station]); // 0...21
      audio.connecttohost(stations[cur_station].c_str());
    }
    if(reconnect == 1) {
#ifdef DEBUG
        Serial.println("Reconnect");
#endif
      audio.connecttohost(stations[cur_station].c_str());
      reconnect = 0;
    } 
}

// optional
void audio_info(const char *info) {
 if(strncmp(info, "ERROR", 5)==0)  {
    reconnect = 1;
 }

 if(strncmp(info, "framesize is 0", 14)==0)  {
 //   ESP.restart();
    reconnect = 1;
 }

// "next URL:"
 if(strncmp(info, "next URL:", 9)==0)  {
    if(String(info).equals(str1)!=0) {
       reconnect = 1;
    }
//    else reconnect = 0;
 }

//// "connect to: "https://"
// if(strncmp(info, "connect to:", 11)==0)  {
//    if(String(info).equals(str1)!=0) {
//       reconnect = 1;
//    }
////    else reconnect = 0;
//}
    str1 = info;

#ifdef DEBUG
    Serial.print("info "); Serial.println(info);
#endif
}
void audio_id3data(const char *info) {  //id3 metadata
#ifdef DEBUG
    Serial.print("id3data ");Serial.println(info);
#endif
}
void audio_eof_mp3(const char *info) {  //end of file
#ifdef DEBUG
    Serial.print("eof_mp3 ");Serial.println(info);
#endif
}
void audio_showstation(const char *info) {
 if(strncmp(info, "HTTP/", 5)==0)  {
    reconnect = 1;
 }

#ifdef DEBUG
    Serial.print("station ");Serial.println(info);
#endif
}
void audio_showstreaminfo(const char *info) {
 if(strncmp(info, "HTTP/", 5)==0)  {
    reconnect = 1;
 }

#ifdef DEBUG
    Serial.print("streaminfo ");Serial.println(info);
#endif
}
void audio_showstreamtitle(const char *info) {
 if(strncmp(info, "HTTP/", 5)==0)  {
    reconnect = 1;
 }

    // Display station name and stream title to OLED 
//    display.clearDisplay();
//    display.setTextSize(2);
//    display.setTextColor(WHITE);
//    display.setCursor(0, 20);
//    display.println(station_name[cur_station]);
//    display.setTextSize(1);
//    display.println(" ");
//    display.println(info);
//    display.display();

#ifdef DEBUG_MSG
    Serial.print("streamtitle ");Serial.println(info);
#endif
}
void audio_bitrate(const char *info) {
#ifdef DEBUG
    Serial.print("bitrate ");Serial.println(info);
#endif
}
void audio_commercial(const char *info) {  //duration in sec
#ifdef DEBUG
    Serial.print("commercial ");Serial.println(info);
#endif
}
void audio_icyurl(const char *info) {  //homepage
#ifdef DEBUG
    Serial.print("icyurl ");Serial.println(info);
#endif
}
void audio_lasthost(const char *info) {  //stream URL played
#ifdef DEBUG
    Serial.print("lasthost ");Serial.println(info);
#endif
    display.clearDisplay();
}
void audio_eof_speech(const char *info) {
#ifdef DEBUG
    Serial.print("eof_speech ");Serial.println(info);
#endif
}

void station_sel16() {
uint16_t val;
 for (i=0; i<smpl; i++) {
   val = val + analogRead(ADC_Tune);
 }
 val = val/smpl;
  if(val < 11) cur_station = 0;
  else if(val < 16) ;
  else if(val < 27) cur_station = 1;
  else if(val < 32) ;
  else if(val < 43) cur_station = 2;
  else if(val < 48) ;
  else if(val < 59) cur_station = 3;
  else if(val < 64) ;
  else if(val < 75) cur_station = 4;
  else if(val < 80) ;
  else if(val < 91) cur_station = 5;
  else if(val < 96) ;
  else if(val < 107) cur_station = 6;
  else if(val < 112) ;
  else if(val < 123) cur_station = 7;
  else if(val < 128) ;
  else if(val < 139) cur_station = 8;
  else if(val < 144) ;
  else if(val < 155) cur_station = 9;
  else if(val < 160) ;
  else if(val < 171) cur_station = 10;
  else if(val < 176) ;
  else if(val < 187) cur_station = 11;
  else if(val < 192) ;
  else if(val < 203) cur_station = 12;
  else if(val < 208) ;
  else if(val < 219) cur_station = 13;
  else if(val < 224) ;
  else if(val < 235) cur_station = 14;
  else if(val < 240) ;
  else cur_station = 15;
}

/*
void station_sel8() {
uint16_t val;
 for (i=0; i<smpl; i++) {
   val = val + analogRead(ADC_Tune);
 }
 val = val/smpl;
  if(val < 24) cur_station = 0;
  else if(val < 32) ;
  else if(val < 56) cur_station = 1;
  else if(val < 64) ;
  else if(val < 88) cur_station = 2;
  else if(val < 96) ;
  else if(val < 120) cur_station = 3;
  else if(val < 128) ;
  else if(val < 152) cur_station = 4;
  else if(val < 160) ;
  else if(val < 184) cur_station = 5;
  else if(val < 192) ;
  else if(val < 216) cur_station = 6;
  else if(val < 224) ;
  else cur_station = 7;
}

void station_sel6() {
uint16_t val;
 for (i=0; i<smpl; i++) {
   val = val + analogRead(ADC_Tune);
 }
 val = val/smpl;
  if(val < 35) cur_station = 0;
  else if(val < 43) ;
  else if(val < 77) cur_station = 1;
  else if(val < 85) ;
  else if(val < 120) cur_station = 2;
  else if(val < 128) ;
  else if(val < 163) cur_station = 3;
  else if(val < 171) ;
  else if(val < 205) cur_station = 4;
  else if(val < 213) ;
  else cur_station = 5;
}
*/
