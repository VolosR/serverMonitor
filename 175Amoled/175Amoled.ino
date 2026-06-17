#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "Arduino.h"
#include "bigFont.h"
#include "midleFont.h"
#include "smallFont.h"
#include "valueFont.h"

#include <TFT_eSPI.h>
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);

const char* ssid = "xxxxxx";
const char* password = "xxxxxx";

const char* serverUrl = "http://volosprojects.net/esp.php";
const char* serverUrl2 = "http://volosprojects.net/rpi.php";

      String timeS = "";
      String count = "";
      String last= "";
      String line1, line2, line3;

    int load = 0;
    int ram  = 0;
    int temp = 0;

unsigned long lastCheck = 0;
const long interval = 3000; // 3 sec , how fast its updates


// ==== LCD PINS ====
#define LCD_SDIO0 4
#define LCD_SDIO1 5
#define LCD_SDIO2 6
#define LCD_SDIO3 7
#define LCD_SCLK  38
#define LCD_RESET 2
#define LCD_CS    12

#define LCD_WIDTH  466
#define LCD_HEIGHT 466

// ==== TOUCH (I2C) ====
#define IIC_SDA 15
#define IIC_SCL 14


// ==== DISPLAY BUS ====
Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS, 
  LCD_SCLK, 
  LCD_SDIO0, 
  LCD_SDIO1,
  LCD_SDIO2, 
  LCD_SDIO3
);

// ==== DISPLAY DRIVER ====
Arduino_CO5300 *gfx = new Arduino_CO5300(
  bus, 
  LCD_RESET, 
  0,              // rotation
  LCD_WIDTH, 
  LCD_HEIGHT, 
  6, 0, 0, 0
);


int n=0;
int xt = 0, yt = 0;

#define BUTTON 0

unsigned short grays[13];
#define red  0xD041
#define blue 0x0105
#define bck TFT_BLACK

void splitMessage(String text,
                  String &line1,
                  String &line2,
                  String &line3)
{
  const int MAX_LEN = 42;

  line1 = "";
  line2 = "";
  line3 = "";

  String *lines[3] = {&line1, &line2, &line3};

  int currentLine = 0;

  while (text.length() > 0 && currentLine < 3)
  {
    if (text.length() <= MAX_LEN)
    {
      *lines[currentLine] = text;
      break;
    }

    int splitPos = MAX_LEN;

    while (splitPos > 0 && text.charAt(splitPos) != ' ')
    {
      splitPos--;
    }

    if (splitPos == 0)
    {
      splitPos = MAX_LEN;
    }

    *lines[currentLine] = text.substring(0, splitPos);

    text = text.substring(splitPos);
    text.trim();

    currentLine++;
  }
}


void connectWiFi() {

  WiFi.disconnect();
  delay(500);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi CONNECTED!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi FAILED!");
  }
}


void setup() {
 
 Serial.begin(115200);
 Serial.println("hi");
  pinMode(BUTTON, INPUT_PULLUP); 

  sprite.createSprite(466,466);
  
  gfx->begin();
  gfx->setBrightness(180);
  gfx->fillScreen(0);

  Wire.begin(IIC_SDA, IIC_SCL); 

     int co=220;
     for(int i=0;i<13;i++)
     {
     grays[i]=tft.color565(co, co, co);
     co=co-20;
     }
  connectWiFi();
  draw();
}

void draw()
{

  sprite.fillSprite(0);
  sprite.fillRect(233-110,184,220,2,0xA061);
  sprite.fillRect(233-70,75,220,2,grays[9]);
  sprite.fillRect(30,330,220,3,grays[10]);
  
  sprite.drawArc(233-95,400,34,24,30,330,0x0188,blue);
  sprite.drawArc(233+95,400,34,24,30,330,0x0188,blue);
  sprite.drawArc(233,410,34,24,30,330,0x0188,blue);
 
  sprite.drawArc(233,410,34,24,30,30+ram*3,0x130F,blue);
  sprite.drawArc(233+95,400,34,24,30,30+temp*3,0x9091,blue);
  sprite.drawArc(233-95,400,34,24,30,30+load*3,0x0D11,blue);

  sprite.fillSmoothRoundRect(34,140,64,32,6,grays[9],bck);
  sprite.fillSmoothRoundRect(38,144,32,24,4,0x6860,grays[9]);
  
  sprite.setTextDatum(4);
  sprite.loadFont(smallFont);
  sprite.setTextColor(grays[8],bck);
  sprite.drawString("SERVER",72,100);
  sprite.drawString("MONITOR",66,124);

  sprite.setTextColor(grays[3],0xA061);
  sprite.drawString("ESP",54,158);
  sprite.setTextColor(grays[3],grays[9]);
  sprite.drawString("32",82,158);

  sprite.setTextColor(0x0B71,bck);
  sprite.drawString("MOST RECENT MESSAGE",233,208);
  sprite.setTextColor(0x8BE1,bck);
  sprite.drawString("RAM",233,360);
  sprite.drawString("LOAD",233-95,350);
  sprite.drawString("TEMP",233+95,350);
  sprite.setTextColor(grays[5],bck);
  sprite.drawString(String(ram),233,410);
  sprite.drawString(String(temp),233+95,400);
  sprite.drawString(String(load),233-95,400);
  sprite.setTextColor(grays[7],bck);
  sprite.drawString("%",233,446);
  sprite.unloadFont();

  sprite.setTextColor(grays[1],bck);
  sprite.loadFont(bigFont);
  sprite.drawString(count,233,140);
  sprite.unloadFont();

  sprite.setTextColor(grays[4],bck);
  sprite.loadFont(midleFont);
  sprite.drawString(line1,233,244);  
  sprite.drawString(line2,233,274); 
  sprite.drawString(line3,233,304); 
   
  sprite.unloadFont();
  sprite.setTextDatum(4);
  sprite.setTextColor(grays[4],bck);
  sprite.loadFont(valueFont);
  sprite.drawString(timeS,233,46);
  sprite.unloadFont();

  sprite.setTextDatum(0);
  sprite.setTextColor(grays[8],bck);
  sprite.drawString("VOLOS PROJECTS",280,55,2);
  
  gfx->draw16bitBeRGBBitmap(0,0,(uint16_t*)sprite.getPointer(),466,466);
}


void loop() {

  // if WIFI LOST then RECONNECT
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost... reconnecting");
    connectWiFi();
    delay(2000);
    return;
  }

 
  if (millis() - lastCheck >= interval) {
    lastCheck = millis();

    HTTPClient http;

    http.begin(serverUrl);
    int httpCode = http.GET();

    if (httpCode > 0) {

      String payload = http.getString();

      Serial.println("RAW: " + payload);

      int p1 = payload.indexOf('|');
      int p2 = payload.indexOf('|', p1 + 1);

      timeS = payload.substring(0, 5);
      count = payload.substring(p1 + 1, p2);
      last = payload.substring(p2 + 1);

      Serial.println("timeS: " + timeS);
      Serial.println("COUNT: " + count);
      Serial.println("LAST: " + last);
      Serial.println("----------------");

    } else {
      Serial.println("HTTP ERROR: " + String(httpCode));
    }
    http.end();

http.begin(serverUrl2);
int code = http.GET();

if (code > 0) {

    String payload = http.getString();
    payload.trim();

    int p1 = payload.indexOf('|');
    int p2 = payload.indexOf('|', p1 + 1);

    String loadStr = payload.substring(0, p1);
    String ramStr  = payload.substring(p1 + 1, p2);
    String tempStr = payload.substring(p2 + 1);

    load = loadStr.toInt();
    ram  = ramStr.toInt();
    temp = tempStr.toInt();

    Serial.println("LOAD%: " + String(load));
    Serial.println("RAM%: " + String(ram));
    Serial.println("TEMP: " + String(temp));

} else {
    Serial.println("server2 error: " + String(code));
}

http.end();
    splitMessage(last, line1, line2, line3);
    draw();
  } 
}
