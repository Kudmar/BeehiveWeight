#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID  "beehive"
#define BLYNK_TEMPLATE_NAME "jirkovo_vcely"
#define BLYNK_DEBUG


#define GUID_first "789e723f842d"
#define GUID_second "0C205662215B"

#ifdef ESP32
  #include <SPIFFS.h>
#endif

//#include <Arduino_CRC32.h>
#include <SPI.h>
#include <LoRa.h>
#include "board_def.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <WiFiManager.h> 
#include <WebServer.h>
#include <HTTPUpdateServer.h>


WebServer httpServer(80);
HTTPUpdateServer httpUpdater;

WiFiUDP ntpUDP;
//NTPClient timeClient(ntpUDP);
NTPClient timeClient(ntpUDP, 7200);

WiFiManager wm;

// WiFi a Blynk udaje jsou v config.h (mimo git).
// Set password to "" for open networks.
char auth[] = BLYNK_AUTH;
char ssid[] = WIFI_SSID_HOME;
char pass[] = WIFI_PASS_HOME;
char ssid1[] = WIFI_SSID_AWAY;
char pass1[] = WIFI_PASS_AWAY;

BlynkTimer timer;

OLED_CLASS_OBJ display(OLED_ADDRESS, OLED_SDA, OLED_SCL);

//display size for better string placement
int width;
int height;

char *values = NULL;
int iCount, i;
int iFailReadingADC0 = 0;
int iFailReadingADC1 = 0;

int iDel1, iDel2, iDel3, iDel4, iDel5;
String sID;
String sADC0;
String sADC1;
String sTemp0;
String sTemp1;
String sVoltage;
String sMessage;
const char* caMessage;
//Arduino_CRC32 crc32;

int iID;
double dWeight;
double dTemp0;
double dTemp1;
double dVoltage;
int iRecCnt;
int iBadMessageCnt;
int iReconn = 0;
EspClass MyBoard;
/*
double dVal0 = -636.969;
double dVal1 = -881.400;
*/

double dVal0 = -636.969;
double dVal1 = -881.400; 

double doffset0;
double doffset1;

double dcal0 = 0;
double dcal1 = 0;

double dWeight0 = 0;
double dWeight1 = 0;

double dADC0;
double dADC1;

double daADC0[5] = {0,0,0,0,0};
double daADC1[5] = {0,0,0,0,0};

double dSumAdc0 = 0;
double dSumAdc1 = 0;
double dAvgAdc0 = 0;
double dAvgAdc1 = 0;

char  sWeight[10]; 

int iConnectedFirstTime = 1;
int iOta = 0;
RTC_DATA_ATTR int iWifiSetup = 0;

RTC_DATA_ATTR int iRebCnt = 0;

WidgetTerminal BlynkTerminal(V89);
WidgetTerminal BlynkTerminalBadMessage(V104);

void setup()
{ 
  WiFi.mode(WIFI_STA);
  Serial.begin(115200);
  while (!Serial);
  if (OLED_RST > 0) 
  {
    pinMode(OLED_RST, OUTPUT);
    digitalWrite(OLED_RST, HIGH);
    delay(100);
    digitalWrite(OLED_RST, LOW);
    delay(100);
    digitalWrite(OLED_RST, HIGH);
  }  
  display.init();
  width = display.getWidth() / 2;
  height = display.getHeight() / 2;
  display.flipScreenVertically();
  display.clear();
  display.setFont(ArialMT_Plain_16);
  display.setTextAlignment(TEXT_ALIGN_LEFT);
  display.drawString(width - 50, height, "Beehive_02");
  display.display();
  delay(1000);

/*
  if(wm.autoConnect("BeehiveAP","password"))
  {
    Serial.println("connected...yeey :)");
    display.clear();
    display.setTextAlignment(TEXT_ALIGN_LEFT);
    display.drawString(width - 50, 10, "Connected to:");
    display.drawString(width - 50, 30, WiFi.SSID());
    display.display();
    delay(1000);
  }
  else 
  {
    Serial.println("Configportal running");
  }
*/
  SPI.begin(CONFIG_CLK, CONFIG_MISO, CONFIG_MOSI, CONFIG_NSS);
  LoRa.setPins(CONFIG_NSS, CONFIG_RST, CONFIG_DIO0);
  if (!LoRa.begin(BAND)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }

  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++)
  {
    Serial.println(WiFi.SSID(i));
    if(WiFi.SSID(i).equals("dlink-07BC"))
    {
      n = i;
      break;
    }
  }

  if(WiFi.SSID(n).equals("dlink-07BC"))
  {
    //Blynk.config(auth, IPAddress(192, 168, 0, 107), 8080);
    //Blynk.connect();
    Blynk.begin(auth, ssid, pass, IPAddress(192, 168, 0, 107), 8080);  
    Serial.println("home blynk"); 
  }
  else
  {
    //Blynk.config(auth, IPAddress(81, 200, 61, 57), 8080);   
    //Blynk.connect();
    Blynk.begin(auth, ssid1, pass1,IPAddress(81, 200, 61, 57), 8080);   
    Serial.println("extern blynk"); 
  }

  display.clear();
  display.setTextAlignment(TEXT_ALIGN_LEFT);
  display.drawString(width - 50, 10, "Connected to:");
  display.drawString(width - 50, 30, WiFi.SSID());
  display.display();
  
  Serial.print(WiFi.SSID());
  Serial.print(" IP: ");
  Serial.println(WiFi.localIP());
  BlynkTerminal.println(WiFi.SSID());
  Blynk.syncVirtual(V90, V91, V92, V93, V94, V95, V96, V97);
 
  timeClient.begin(); 

}


BLYNK_WRITE(V90)//reading0
{
  if(iConnectedFirstTime)
  {
    dVal0 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    dVal0 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight0 = (dVal0 - doffset0)/dcal0;
    Blynk.virtualWrite(V96, dWeight0);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("reading0 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1);  
  }
}
BLYNK_WRITE(V91)//reading1
{
  if(iConnectedFirstTime)
  {
    dVal1 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    dVal1 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight1 = (dVal1 - doffset1)/dcal1;
    Blynk.virtualWrite(V97, dWeight1);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("reading1 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1); 
  }
}

BLYNK_WRITE(V92)//offset0
{
  //Serial.println(iConnectedFirstTime);
  if(iConnectedFirstTime)
  {
    doffset0 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    doffset0 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight0 = (dVal0 - doffset0)/dcal0;
    Blynk.virtualWrite(V96, dWeight0);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("offset0 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1);  
  }
}
BLYNK_WRITE(V93)//offset1
{
  //Serial.println(iConnectedFirstTime);
  if(iConnectedFirstTime)
  {
    doffset1 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    doffset1 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight1 = (dVal1 - doffset1)/dcal1;
    Blynk.virtualWrite(V97, dWeight1);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("offset1 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1);  
  }
}
BLYNK_WRITE(V94)//cal0
{
  //Serial.println(iConnectedFirstTime);
  if(iConnectedFirstTime)
  {
    dcal0 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    dcal0 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight0 = (dVal0 - doffset0)/dcal0;
    Blynk.virtualWrite(V96, dWeight0);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("cal0 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1);
  }
  
}
BLYNK_WRITE(V95)//cal1
{
  //Serial.println(iConnectedFirstTime);
  if(iConnectedFirstTime)
  {
    dcal1 = param.asDouble();// assigning incoming value from pin V2 to a variable
  }
  else
  {
    dcal1 = param.asDouble();// assigning incoming value from pin V2 to a variable
    dWeight1 = (dVal1 - doffset1)/dcal1;
    Blynk.virtualWrite(V97, dWeight1);
    dWeight = dWeight0+dWeight1;
    Blynk.virtualWrite(V0, dWeight);
    //Serial.print("cal1 ");Serial.print("weight0 ");Serial.print(dWeight0);Serial.print(";weight1 ");Serial.println(dWeight1);  
  }
}

BLYNK_WRITE(V96)//weight0
{
  dWeight0 = param.asDouble();
}

BLYNK_WRITE(V97)//weight1
{
  dWeight1 = param.asDouble();
}

BLYNK_WRITE(V98)//update weight values
{
  dWeight1 = (dVal1 - doffset1)/dcal1;
  dWeight0 = (dVal0 - doffset0)/dcal0;
  dWeight = dWeight0+dWeight1;
  Blynk.virtualWrite(V96, dWeight0);
  Blynk.virtualWrite(V97, dWeight1);
  Blynk.virtualWrite(V0, dWeight);
}

BLYNK_WRITE(V106)//reset wifi credentials
{
  //wm.resetSettings();
  ESP.restart();
}

BLYNK_WRITE(V107)//start OTAupdate server
{
  if (1 == param.asInt())
	{
		BlynkTerminalBadMessage.println("OTA update start");
		BlynkTerminalBadMessage.println("open browser");
		BlynkTerminalBadMessage.print("http://");
		BlynkTerminalBadMessage.print(WiFi.localIP());
		BlynkTerminalBadMessage.println("/update");
		BlynkTerminalBadMessage.println("***************");
		BlynkTerminalBadMessage.println("blynk disconnected");
		BlynkTerminalBadMessage.flush();
		Blynk.disconnect();
		httpUpdater.setup(&httpServer);
		httpServer.begin();
		iOta = 1;
	}
}

void loop()
{
  
  if (iOta == 1)
	{
		httpServer.handleClient();
	}
  else
  {
    if (LoRa.parsePacket()) 
    {
      String recv = "";
      while (LoRa.available()) 
      {
        recv += (char)LoRa.read();
      }
      
      timeClient.update();
      Serial.println("");
      Serial.println("");
      Serial.print(timeClient.getFormattedTime());
      Serial.print("  ");
      Serial.println(recv);

      if((recv.length()> 60)||(recv.length()<40)||!checkMessageSigns(recv))
      {
        //drop bad message
        Blynk.virtualWrite(V105, iBadMessageCnt++);
        BlynkTerminalBadMessage.print(timeClient.getFormattedTime());
        BlynkTerminalBadMessage.print("  ");
        BlynkTerminalBadMessage.println(recv);
        BlynkTerminalBadMessage.flush();
        Serial.println("BAD MESSAGE");
      }
      else
      {
        iConnectedFirstTime = 0;
        iDel1 = recv.indexOf(";");
        iDel2 = recv.indexOf(";", iDel1 + 1);
        iDel3 = recv.indexOf(";", iDel2 + 1);
        iDel4 = recv.indexOf(";", iDel3 + 1);
        iDel5 = recv.indexOf(";", iDel4 + 1);
        
        sID = recv.substring(0,iDel1);
        sADC0 = recv.substring(iDel1+1, iDel2);
        sADC1 = recv.substring(iDel2+1, iDel3);
        sTemp0 = recv.substring(iDel3+1, iDel4);
        sTemp1 = recv.substring(iDel4+1, iDel5);
        sVoltage = recv.substring(iDel5+1, recv.length());

        if(sID.equals(GUID_first)||sID.equals(GUID_second))
        {
          dVoltage = sVoltage.toDouble();
          //dVoltage = sVoltage.toDouble();
          if((dVoltage < 3.2)||(dVoltage > 4.3))
          {
            BlynkTerminalBadMessage.print(timeClient.getFormattedTime());
            BlynkTerminalBadMessage.print("  ");
            BlynkTerminalBadMessage.print("[3.2 < dVoltage < 4.3]   ");
            BlynkTerminalBadMessage.println(dVoltage);
            BlynkTerminalBadMessage.println("reboot device");
            BlynkTerminalBadMessage.flush();
            
            MyBoard.restart();  
          }
          

          //fill array after reboot
          bool bReboot = false;
          for(i = 0; i < 5; i++)
          {
            if((daADC0[i]== 0) ||(daADC1[i]==0))
            {
              bReboot = true;
            }
          }
          if(bReboot)
          {
            for(i = 0; i < 5; i++)
            {
              daADC0[i] = sADC0.toDouble()/1000;
              daADC1[i] = sADC1.toDouble()/1000;
            }
            for(i = 0; i < 5; i++)
            {
              dSumAdc0 = dSumAdc0 + daADC0[i];
              dSumAdc1 = dSumAdc1 + daADC1[i];
            }
          }
          //***********end fill array after reboot******
          
          //******************move arrays***************
          for(i = 0; i < 4; i++)
          {
            daADC0[i] = daADC0[i+1];
            daADC1[i] = daADC1[i+1];
          }

          double dTemp = sADC0.toDouble()/1000;
          // check difference, if to much check again 3x
          if((abs(daADC0[3]-dTemp) > 10)&&(iFailReadingADC0 < 3))
          {
            daADC0[4] = daADC0[3];
            iFailReadingADC0++;
          }
          else
          {
            daADC0[4] = dTemp;
            iFailReadingADC0 = 0;
          }

          dTemp = sADC1.toDouble()/1000;
          if((abs(daADC1[3]-dTemp) > 2)&&(iFailReadingADC1 < 3))        
          {
            daADC1[4] = daADC1[3];
            iFailReadingADC1++;
          }
          else
          {
            daADC1[4] = dTemp;
            iFailReadingADC1 = 0;
          }
          //end move arrays
    
          //calculate average
          dSumAdc0 = 0;
          dSumAdc1 = 0;
          dAvgAdc0 = 0;
          dAvgAdc1 = 0;
          for(i = 0; i < 5; i++)
          {
            dSumAdc0 = dSumAdc0 + daADC0[i];
            dSumAdc1 = dSumAdc1 + daADC1[i];
          }
          dAvgAdc0 = dSumAdc0 / 5;
          dAvgAdc1 = dSumAdc1 / 5;

          Serial.print("ADC0[0] ");  Serial.print(daADC0[0]);
          Serial.print(";ADC0[1] ");  Serial.print(daADC0[1]);
          Serial.print(";ADC0[2] ");  Serial.print(daADC0[2]);
          Serial.print(";ADC0[3] ");  Serial.print(daADC0[3]);
          Serial.print(";ADC0[4] ");  Serial.print(daADC0[4]);

          Serial.print(";avgAdc0 ");  Serial.println(dAvgAdc0);
          
          Serial.print("ADC1[0] ");  Serial.print(daADC1[0]);
          Serial.print(";ADC1[1] ");  Serial.print(daADC1[1]);
          Serial.print(";ADC1[2] ");  Serial.print(daADC1[2]);
          Serial.print(";ADC1[3] ");  Serial.print(daADC1[3]);
          Serial.print(";ADC1[4] ");  Serial.print(daADC1[4]);

          Serial.print(";avgAdc1 ");  Serial.println(dAvgAdc1);
          //end calculate average
        }
        
        
        
        
        if(sID.equals(GUID_first))
        {
          dTemp0 = sTemp0.toDouble();
          dTemp1 = sTemp1.toDouble();
          BlynkTerminal.print(timeClient.getFormattedTime());
          BlynkTerminal.print("  ");
          BlynkTerminal.print("1;");
          BlynkTerminal.print(daADC0[4]);
          BlynkTerminal.print(";");
          BlynkTerminal.print(daADC1[4]);
          BlynkTerminal.print(";");
          BlynkTerminal.print(dTemp0);
          BlynkTerminal.print(";");
          BlynkTerminal.print(dTemp1);
          BlynkTerminal.print(";");
          BlynkTerminal.print(dVoltage);
          BlynkTerminal.print(";");
          BlynkTerminal.print(LoRa.packetRssi());
          BlynkTerminal.print(";");
          BlynkTerminal.println(LoRa.packetSnr());
          BlynkTerminal.flush();

          Blynk.virtualWrite(V90, dAvgAdc0);  
          Blynk.virtualWrite(V91, dAvgAdc1);  
          Blynk.virtualWrite(V1, dTemp0);
          Blynk.virtualWrite(V2, dTemp1);
          Blynk.virtualWrite(V101, LoRa.packetRssi());
          Blynk.virtualWrite(V100, LoRa.packetSnr());
          Blynk.virtualWrite(V3, dVoltage);
          Blynk.virtualWrite(V102, iReconn);
          Blynk.virtualWrite(V103, iRebCnt);
          
          dWeight0 = (dAvgAdc0 - doffset0)/dcal0;
          dWeight1 = (dAvgAdc1 - doffset1)/dcal1;
          dWeight = dWeight0+dWeight1;
          Blynk.virtualWrite(V0, dWeight);

          BlynkTerminal.flush();
          //Blynk.syncVirtual(V92, V93, V94, V95, V96, V97);
          //Blynk.syncAll();
        /*
          Serial.print("[dWeight0] ");
          Serial.print(dWeight0);
          Serial.print("  [dWeight1] ");
          Serial.print(dWeight1);
          Serial.print(" = [dWeight] ");
          Serial.println(dWeight);
          Serial.print("dVoltage = ");
          Serial.println(dVoltage);
          */

          display.clear();

          sprintf(sWeight,"m = %.2lf kg", dWeight);
          display.drawString(width - 50, height, sWeight);
          Serial.println(sWeight);
          display.display(); 
        }
        else if(sID.equals(GUID_second))
        {
          dTemp0 = sTemp0.toDouble();
          dTemp1 = sTemp1.toDouble();
          dVoltage = sVoltage.toDouble();

          BlynkTerminal.print(timeClient.getFormattedTime());
          BlynkTerminal.print("  ");
          BlynkTerminal.println(recv);

          Blynk.virtualWrite(V90, dAvgAdc0);
          Blynk.virtualWrite(V91, dAvgAdc1);
          Blynk.virtualWrite(V1, dTemp0);
          Blynk.virtualWrite(V2, dTemp1);
          Blynk.virtualWrite(V101, LoRa.packetRssi());
          Blynk.virtualWrite(V100, LoRa.packetSnr());
          Blynk.virtualWrite(V3, dVoltage);
          Blynk.virtualWrite(V102, iReconn);
          Blynk.virtualWrite(V103, iRebCnt);
          Blynk.virtualWrite(V0, dWeight);

          BlynkTerminal.flush();
          //Blynk.syncAll();
        }
      }
    }
    else
    {
      if(Blynk.connected())
      {
        Blynk.run();  
      }
      else
      {
        if(WiFi.status()== WL_CONNECTED)
        {
          Blynk.connect(3333);
          Serial.println("\n reconnecting \n");  
          Blynk.virtualWrite(V102, iReconn++);
        }
        else
        {
          iRebCnt++;
          delay(100);
          MyBoard.restart();
        }
      }
    }
  } 
}

boolean isFloat(String tString) 
{
  String tBuf;
  boolean decPt = false;
 
  if(tString.charAt(0) == '+' || tString.charAt(0) == '-') tBuf = &tString[1];
  else tBuf = tString;

  for(int i=0;i<tBuf.length();i++)
      {
        if(tBuf.charAt(i) == '.') {
          if(decPt) return false;
          else decPt = true; 
        }   
        else if((tBuf.charAt(i) < '0') || (tBuf.charAt(i) > '9')) 
        {
          return false;
        }
      }
  return true;
}
boolean checkMessageSigns(String tString) 
{
  String tBuf = tString;
  int iCount = 0;

   //Serial.println(tBuf.length());
  for(int i=12 ;i<tBuf.length();i++)
  {
    if((tBuf.charAt(i)== '.')||(tBuf.charAt(i)== '-')||(tBuf.charAt(i)== ';')||
        (tBuf.charAt(i)== '0')||(tBuf.charAt(i)== '1')||(tBuf.charAt(i)== '2')||(tBuf.charAt(i)== '3')||(tBuf.charAt(i)== '4')||(tBuf.charAt(i)== '5')||
        (tBuf.charAt(i)== '6')||(tBuf.charAt(i)== '7')||(tBuf.charAt(i)== '8')||(tBuf.charAt(i)== '9'))
    {
      //Serial.print(tBuf.charAt(i));
    }
    else
    {
      Serial.println("BAD sign in message");
      Serial.println("message dropped");
      BlynkTerminal.print(timeClient.getFormattedTime());
      BlynkTerminal.print("  ");
      BlynkTerminal.println(tBuf);
      BlynkTerminal.flush();
      return false;
    }
  }
  for(int i=0 ;i<tBuf.length();i++)
  {
    if(tBuf.charAt(i)== ';')
    {
      iCount++;
    }
  }
  
  Serial.print("iCount =");
  Serial.println(iCount);
  return true;
}
