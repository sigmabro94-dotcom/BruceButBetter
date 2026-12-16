#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <Audio.h>
#include <vector>
#include <algorithm>

static constexpr int OLED_SDA=8, OLED_SCL=18;
static constexpr int BTN_UP=15, BTN_DOWN=16, BTN_LEFT=38, BTN_RIGHT=39, BTN_OK=40, BTN_BACK=41;
static constexpr int I2S_BCLK=4, I2S_LRC=5, I2S_DOUT=6;
static const char* AP_NAME="ESP32-MUSIC";
static const char* AP_PASS="music1234";

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Audio audio;
WebServer server(80);
Preferences prefs;
std::vector<String> tracks;
int trackIndex=-1;
int volumeLevel=12;
String currentTitle="Select a song";
String statusLine="Starting...";
String lastRadioUrl="";
bool isRadio=false;
bool hasCurrentSource=false;
uint32_t lastButtonPoll=0;
bool prevUp=false,prevDown=false,prevLeft=false,prevRight=false,prevOk=false,prevBack=false;
bool dirty=true;
bool displayReady=false;

bool initDisplay() {
  const int sdaPins[] = {OLED_SDA, 17};
  const int sclPins[] = {OLED_SCL, 18};
  uint8_t foundAddress = 0;
  int selectedSda = OLED_SDA;
  int selectedScl = OLED_SCL;

  for (int p = 0; p < 2 && !foundAddress; ++p) {
    Wire.end();
    delay(20);
    Wire.begin(sdaPins[p], sclPins[p]);
    Wire.setClock(100000);
    const uint8_t addresses[] = {0x3C, 0x3D};
    for (uint8_t address : addresses) {
      Wire.beginTransmission(address);
      if (Wire.endTransmission() == 0) {
        foundAddress = address;
        selectedSda = sdaPins[p];
        selectedScl = sclPins[p];
        break;
      }
    }
  }

  if (!foundAddress) {
    Serial.println("OLED not detected at 0x3C/0x3D on SDA 8 or 17, SCL 18");
    return false;
  }

  Serial.printf("OLED found at 0x%02X, SDA=%d SCL=%d\\n", foundAddress, selectedSda, selectedScl);
  oled.setI2CAddress(foundAddress << 1);
  oled.begin();
  oled.setBusClock(100000);
  oled.setContrast(220);
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawFrame(0, 0, 128, 64);
  oled.setFont(u8g2_font_7x14B_tf);
  oled.drawStr(17, 23, "ESP32 MUSIC");
  oled.setFont(u8g2_font_5x7_tf);
  oled.drawStr(25, 39, "Starting player...");
  oled.drawStr(19, 53, "OLED detected OK");
  oled.sendBuffer();
  delay(900);
  return true;
}

struct RadioStation { const char* name; const char* category; const char* url; };
static const RadioStation radioStations[] = {
  {"Vividh Bharati", "Hindi", "https://radio.wavespb.com/live/146ed6ec6dea5a24/146ed6ec6dea5a24.m3u8"},
  {"FM Gold Delhi", "Hindi", "https://d3r9rhourdc02u.cloudfront.net/assets/radio/airdelhi03/air003_Auto.m3u8"},
  {"Akashvani Chandigarh", "Punjabi", "https://radio.wavespb.com/live/db4a912ff7882d9d/db4a912ff7882d9d.m3u8"},
  {"BBC World Service", "English / News", "https://stream.live.vc.bbcmedia.co.uk/bbc_world_service"},
  {"AIR Live News 24x7", "News", "https://d3r9rhourdc02u.cloudfront.net/assets/radio/airdelhi01/air001_Auto.m3u8"},
  {"Retro-Ko Radio", "Japanese", "https://radio.retroko.com/listen/retroko/radio.mp3"}
};
static constexpr int RADIO_COUNT = sizeof(radioStations)/sizeof(radioStations[0]);
int radioIndex=-1;
uint32_t lastWifiRetry=0;

const char PAGE[] PROGMEM=R"HTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Music</title><style>
body{font:16px system-ui;background:#101827;color:#eef;margin:0;padding:18px}
main{max-width:560px;margin:auto}section{background:#1c293b;border-radius:14px;padding:15px;margin:12px 0}
h2{margin:4px 0 12px}button,input{font:inherit;border:0;border-radius:9px;padding:11px;margin:4px}
button{background:#2878d0;color:white}input{max-width:95%;background:#fff;color:#111}
.track{display:flex;justify-content:space-between;align-items:center;border-bottom:1px solid #405067;padding:7px}
small{color:#aabbd0}.wide{width:100%}
</style></head><body><main><h2>ESP32 Music Player</h2>
<section><b>Phone → ESP32</b><p><small>Choose an MP3, AAC, FLAC, OPUS or supported audio file and upload it to the player.</small></p>
<form id="up"><input type="file" name="file" accept="audio/*" required><button>Upload song</button></form><p id="msg"></p></section>
<section><b>Saved songs</b><div id="list">Loading…</div></section>
<section><b>Preset Internet Radio</b><p><select id="station" class="wide"></select></p><button onclick="playPreset()">Play station</button><button onclick="cmd('/radio-prev')">Previous</button><button onclick="cmd('/radio-next')">Next</button><p><small>Hindi · Punjabi · English · News · Japanese</small></p></section>
<section><b>Wi-Fi internet connection</b><p><input id="ssid" class="wide" placeholder="Wi-Fi / hotspot name"></p>
<p><input id="pass" class="wide" type="password" placeholder="Wi-Fi password"></p><button onclick="wifi()">Connect Wi-Fi</button><p id="wifiMsg"><small>ESP32 keeps its own setup hotspot available.</small></p></section>
<section><button onclick="cmd('/prev')">Previous</button><button onclick="cmd('/pause')">Play / Pause</button><button onclick="cmd('/next')">Next</button><button onclick="cmd('/stop')">Stop</button></section>
</main><script>
async function cmd(p){await fetch(p);refresh()}
async function refresh(){try{let a=await(await fetch('/files')).json();let d=document.getElementById('list');d.innerHTML='';
if(!a.length)d.textContent='No songs uploaded yet';
a.forEach(f=>{let row=document.createElement('div');row.className='track';let n=document.createElement('span');n.textContent=f;
let b=document.createElement('button');b.textContent='Play';b.onclick=()=>cmd('/play?file='+encodeURIComponent(f));row.append(n,b);d.append(row)})}catch(e){}}
document.getElementById('up').onsubmit=async e=>{e.preventDefault();let m=document.getElementById('msg');m.textContent='Uploading…';
let r=await fetch('/upload',{method:'POST',body:new FormData(e.target)});m.textContent=await r.text();e.target.reset();refresh()};
async function loadStations(){try{let a=await(await fetch('/stations')).json();let s=document.getElementById('station');s.innerHTML='';a.forEach((x,i)=>{let o=document.createElement('option');o.value=i;o.textContent=x.category+' — '+x.name;s.append(o)})}catch(e){}}
async function playPreset(){let i=document.getElementById('station').value;if(i!=='')await cmd('/preset?index='+i)}
async function wifi(){let s=document.getElementById('ssid').value,p=document.getElementById('pass').value;
document.getElementById('wifiMsg').textContent='Connecting…';let r=await fetch('/wifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p));document.getElementById('wifiMsg').textContent=await r.text()}
loadStations();refresh();setInterval(refresh,10000);
</script></body></html>)HTML";

String cleanName(String s) {
  s.replace("\\","_"); s.replace("/","_"); s.replace("..","_");
  s.trim(); if(s.length()>48)s=s.substring(s.length()-48);
  if(!s.length())s="song.mp3";
  return "/"+s;
}
void refreshTracks() {
  tracks.clear(); File root=LittleFS.open("/");
  if(!root)return;
  File f=root.openNextFile();
  while(f) {
    if(!f.isDirectory()) { String n=String(f.name()); if(n.length() && n!="/")tracks.push_back(n); }
    f=root.openNextFile();
  }
  std::sort(tracks.begin(),tracks.end());
  if(trackIndex >= (int)tracks.size())trackIndex=tracks.empty()?-1:0;
}
void playTrack(int index) {
  refreshTracks(); if(tracks.empty()){statusLine="No songs";dirty=true;return;}
  trackIndex=(index+(int)tracks.size())%(int)tracks.size();
  currentTitle=tracks[trackIndex].substring(1); isRadio=false;
  audio.stopSong(); bool ok=audio.connecttoFS(LittleFS,tracks[trackIndex].c_str());
  hasCurrentSource=ok; statusLine=ok?"Playing local song":"File open failed"; dirty=true;
}
void playRadio(const String& url) {
  if(!url.startsWith("http://")&&!url.startsWith("https://")){statusLine="Invalid stream URL";dirty=true;return;}
  audio.stopSong(); isRadio=true; lastRadioUrl=url; currentTitle="Internet stream";
  bool ok=audio.connecttohost(url.c_str()); hasCurrentSource=ok; statusLine=ok?"Connecting stream":"Stream failed"; dirty=true;
}
void sendFiles() {
  String out="[";
  for(size_t i=0;i<tracks.size();i++){if(i)out+=",";String n=tracks[i].substring(1);n.replace("\\","\\\\");n.replace("\"","\\\"");out+="\""+n+"\"";}
  out+="]"; server.send(200,"application/json",out);
}
static File uploadFile;
static String uploadPath="";
static String uploadError="";
static size_t uploadBytes=0;
static bool uploadOk=false;
static bool uploadActive=false;

void setupWeb() {
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",PAGE);});
  server.on("/files",HTTP_GET,[]{refreshTracks();sendFiles();});
  server.on("/play",HTTP_GET,[]{String n=cleanName(server.arg("file"));int idx=-1;refreshTracks();for(size_t i=0;i<tracks.size();i++)if(tracks[i]==n)idx=i;if(idx>=0)playTrack(idx);server.send(200,"text/plain",statusLine);});
  server.on("/next",HTTP_GET,[]{playTrack(trackIndex+1);server.send(200,"text/plain",statusLine);});
  server.on("/prev",HTTP_GET,[]{playTrack(trackIndex-1);server.send(200,"text/plain",statusLine);});
  server.on("/pause",HTTP_GET,[]{if(hasCurrentSource)audio.pauseResume();else if(isRadio&&!lastRadioUrl.isEmpty())playRadio(lastRadioUrl);else if(trackIndex>=0)playTrack(trackIndex);statusLine="Play / Pause";dirty=true;server.send(200,"text/plain","OK");});
  server.on("/stop",HTTP_GET,[]{audio.stopSong();hasCurrentSource=false;statusLine="Stopped";dirty=true;server.send(200,"text/plain","Stopped");});
  server.on("/stations",HTTP_GET,[]{
    String out="[";
    for(int i=0;i<RADIO_COUNT;i++){if(i)out+=",";out+="{\"name\":\""+String(radioStations[i].name)+"\",\"category\":\""+String(radioStations[i].category)+"\"}";}
    out+="]";server.send(200,"application/json",out);
  });
  server.on("/preset",HTTP_GET,[]{int i=server.arg("index").toInt();if(i>=0&&i<RADIO_COUNT){radioIndex=i;playRadio(radioStations[i].url);currentTitle=radioStations[i].name;statusLine="Radio: "+currentTitle;dirty=true;}else statusLine="Invalid station";server.send(200,"text/plain",statusLine);});
  server.on("/radio-next",HTTP_GET,[]{radioIndex=(radioIndex+1+RADIO_COUNT)%RADIO_COUNT;playRadio(radioStations[radioIndex].url);currentTitle=radioStations[radioIndex].name;statusLine="Radio: "+currentTitle;dirty=true;server.send(200,"text/plain",statusLine);});
  server.on("/radio-prev",HTTP_GET,[]{radioIndex=(radioIndex-1+RADIO_COUNT)%RADIO_COUNT;playRadio(radioStations[radioIndex].url);currentTitle=radioStations[radioIndex].name;statusLine="Radio: "+currentTitle;dirty=true;server.send(200,"text/plain",statusLine);});
  server.on("/radio",HTTP_GET,[]{playRadio(server.arg("url"));radioIndex=-1;server.send(200,"text/plain",statusLine);});
  server.on("/wifi",HTTP_GET,[]{
    String ssid=server.arg("ssid"),pass=server.arg("pass");
    if(ssid.isEmpty()){server.send(400,"text/plain","Enter a Wi-Fi name first");return;}
    prefs.begin("music",false);prefs.putString("ssid",ssid);prefs.putString("pass",pass);prefs.end();
    WiFi.begin(ssid.c_str(),pass.c_str());statusLine="Joining Wi-Fi...";dirty=true;
    server.send(200,"text/plain","Wi-Fi details saved. ESP32 is connecting; keep its hotspot enabled.");
  });
  server.on("/upload",HTTP_POST,[]{
    if(uploadOk){
      refreshTracks();
      statusLine="Song saved";
      server.send(200,"text/plain","Saved successfully: "+uploadPath.substring(1)+" ("+String(uploadBytes)+" bytes)");
    } else {
      statusLine="Upload failed";
      String msg=uploadError.length()?uploadError:"File was not saved";
      server.send(500,"text/plain","UPLOAD FAILED: "+msg);
    }
    dirty=true;
    uploadActive=false;
  },[]{
    HTTPUpload& u=server.upload();
    if(u.status==UPLOAD_FILE_START){
      if(uploadFile) uploadFile.close();
      uploadOk=false; uploadActive=true; uploadBytes=0; uploadError="";
      uploadPath=cleanName(u.filename);
      if(u.filename.length()==0) uploadError="No filename received";
      else if(LittleFS.totalBytes()==0) uploadError="LittleFS is not mounted";
      else {
        if(LittleFS.exists(uploadPath)) LittleFS.remove(uploadPath);
        uploadFile=LittleFS.open(uploadPath,FILE_WRITE);
        if(!uploadFile) uploadError="Could not create file in LittleFS";
        else audio.stopSong();
      }
    } else if(u.status==UPLOAD_FILE_WRITE){
      if(uploadActive && uploadError.isEmpty() && uploadFile){
        size_t written=uploadFile.write(u.buf,u.currentSize);
        uploadBytes+=written;
        if(written!=u.currentSize) uploadError="Flash write incomplete (storage full or filesystem error)";
      }
    } else if(u.status==UPLOAD_FILE_END){
      if(uploadFile) uploadFile.close();
      if(uploadError.isEmpty() && uploadBytes>0){
        File check=LittleFS.open(uploadPath,FILE_READ);
        if(!check) uploadError="File cannot be reopened after upload";
        else if(check.size()!=uploadBytes) uploadError="Saved file size does not match uploaded size";
        else uploadOk=true;
        if(check) check.close();
      } else if(uploadError.isEmpty()) uploadError="Empty file received";
      if(uploadOk){refreshTracks();statusLine="Song saved";} else statusLine="Upload failed";
      dirty=true;
    } else if(u.status==UPLOAD_FILE_ABORTED){
      if(uploadFile) uploadFile.close();
      uploadOk=false; uploadActive=false;
      if(uploadError.isEmpty()) uploadError="Browser cancelled the upload";
    }
  });
  server.begin();
}
void buttonEdge(int pin,bool &previous,void(*action)()) {
  bool now=digitalRead(pin)==LOW;
  if(now&&!previous)action();
  previous=now;
}
void volumeUp(){volumeLevel=min(21,volumeLevel+1);audio.setVolume(volumeLevel);prefs.begin("music",false);prefs.putInt("vol",volumeLevel);prefs.end();statusLine="Volume "+String(volumeLevel*100/21)+"%";dirty=true;}
void volumeDown(){volumeLevel=max(0,volumeLevel-1);audio.setVolume(volumeLevel);prefs.begin("music",false);prefs.putInt("vol",volumeLevel);prefs.end();statusLine="Volume "+String(volumeLevel*100/21)+"%";dirty=true;}
void nextSong(){if(isRadio){radioIndex=(radioIndex+1+RADIO_COUNT)%RADIO_COUNT;playRadio(radioStations[radioIndex].url);currentTitle=radioStations[radioIndex].name;statusLine="Radio: "+currentTitle;dirty=true;}else playTrack(trackIndex+1);}
void prevSong(){if(isRadio){radioIndex=(radioIndex-1+RADIO_COUNT)%RADIO_COUNT;playRadio(radioStations[radioIndex].url);currentTitle=radioStations[radioIndex].name;statusLine="Radio: "+currentTitle;dirty=true;}else playTrack(trackIndex-1);}
void togglePlay(){if(hasCurrentSource)audio.pauseResume();else if(isRadio&&!lastRadioUrl.isEmpty())playRadio(lastRadioUrl);else if(trackIndex>=0)playTrack(trackIndex);else {statusLine="Select from phone page";}dirty=true;}
void stopPlay(){audio.stopSong();statusLine="Stopped";dirty=true;}
void drawScreen() {
  if(!dirty)return;dirty=false;
  if(!displayReady)return;
  oled.clearBuffer();oled.setFont(u8g2_font_5x7_tf);
  oled.drawBox(0,0,128,10);oled.setDrawColor(0);oled.drawStr(3,8,"ESP32 MUSIC");oled.setDrawColor(1);
  oled.drawFrame(2,14,124,27);
  String t=currentTitle;if(t.length()>26)t=t.substring(0,25)+"~";
  oled.drawStr(5,25,t.c_str());
  oled.drawStr(5,35,isRadio?"INTERNET STREAM":(hasCurrentSource?(audio.isRunning()?"PLAYING":"PAUSED"):"STOPPED"));
  oled.drawStr(3,51,statusLine.substring(0,21).c_str());
  char v[20];snprintf(v,sizeof(v),"VOL %d%%",volumeLevel*100/21);oled.drawStr(3,62,v);
  oled.drawStr(78,62,"192.168.4.1");oled.sendBuffer();
}
void setup() {
  Serial.begin(115200);
  pinMode(BTN_UP,INPUT_PULLUP);pinMode(BTN_DOWN,INPUT_PULLUP);
  pinMode(BTN_LEFT,INPUT_PULLUP);pinMode(BTN_RIGHT,INPUT_PULLUP);
  pinMode(BTN_OK,INPUT_PULLUP);pinMode(BTN_BACK,INPUT_PULLUP);
  displayReady = initDisplay();
  if (!displayReady) Serial.println("Display init failed; continuing headless.");
  if(!LittleFS.begin(true)){statusLine="LittleFS error";}
  prefs.begin("music",true);volumeLevel=constrain(prefs.getInt("vol",12),0,21);
  String ssid=prefs.getString("ssid",""),pass=prefs.getString("pass","");prefs.end();
  WiFi.mode(WIFI_AP_STA);WiFi.softAP(AP_NAME,AP_PASS);
  if(ssid.length())WiFi.begin(ssid.c_str(),pass.c_str());
  audio.setPinout(I2S_BCLK,I2S_LRC,I2S_DOUT);audio.setVolume(volumeLevel);
  audio.setConnectionTimeout(8000,12000);
  refreshTracks();setupWeb();statusLine="Connect to ESP32-MUSIC";
  Serial.println("Music player ready. Connect to Wi-Fi ESP32-MUSIC / music1234 and open http://192.168.4.1");
  dirty=true;
}
void loop() {
  audio.loop();server.handleClient();
  if(WiFi.status()!=WL_CONNECTED && millis()-lastWifiRetry>15000){
    lastWifiRetry=millis();
    prefs.begin("music",true);String savedSsid=prefs.getString("ssid","");String savedPass=prefs.getString("pass","");prefs.end();
    if(savedSsid.length()){WiFi.begin(savedSsid.c_str(),savedPass.c_str());statusLine="Reconnecting Wi-Fi";dirty=true;}
  }
  if(millis()-lastButtonPoll>=45){
    lastButtonPoll=millis();
    buttonEdge(BTN_UP,prevUp,volumeUp);
    buttonEdge(BTN_DOWN,prevDown,volumeDown);
    buttonEdge(BTN_LEFT,prevLeft,prevSong);
    buttonEdge(BTN_RIGHT,prevRight,nextSong);
    buttonEdge(BTN_OK,prevOk,togglePlay);
    buttonEdge(BTN_BACK,prevBack,stopPlay);
  }
  static uint32_t screenAt=0;if(millis()-screenAt>500){screenAt=millis();dirty=true;}
  drawScreen();delay(1);
}
