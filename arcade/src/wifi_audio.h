#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <driver/i2s.h>

// Wi-Fi audio bridge: phone joins the ESP32 access point, selects a local audio file,
// browser decodes it to 22.05 kHz mono PCM, then posts small PCM blocks to /pcm.
static WebServer waServer(80);
static bool waReady = false, waPlaying = false;
static uint8_t waVolume = 80;
static uint32_t waLastClient = 0;
static const char WA_SSID[] = "Arcade-Audio";
static const char WA_PASS[] = "arcade1234";

static const char WA_PAGE[] PROGMEM = R"WAHTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Arcade Audio</title><style>
body{margin:0;background:#101522;color:#eef4ff;font:16px system-ui;padding:22px}
main{max-width:480px;margin:auto}h2{margin:8px 0;color:#79dcff}
.card{background:#1b2638;border:1px solid #34445d;border-radius:18px;padding:18px;margin:14px 0}
button,input{font:inherit}button{background:#167da6;color:white;border:0;border-radius:12px;padding:12px 18px;margin:5px}
input[type=file]{width:100%;margin:14px 0}input[type=range]{width:100%}
#status{color:#9fd7ed;min-height:24px}.small{color:#aab8ca;font-size:13px}
</style></head><body><main><h2>ARCADE AUDIO</h2><p class="small">ESP32-S3 + MAX98357A Wi-Fi player</p>
<div class="card"><b>Select audio file</b><input id="file" type="file" accept="audio/*">
<div><button id="play">Play selected file</button><button id="stop">Stop</button></div>
<div id="status">Ready. Choose an MP3 or supported audio file.</div></div>
<div class="card"><b>Volume</b><p><input id="vol" type="range" min="0" max="100" value="80"><span id="vv">80%</span></p>
<p class="small">Keep this page open while audio is playing. Phone and YouTube-app audio capture are not supported by this file-player mode.</p></div></main>
<script>
const $=id=>document.getElementById(id);let stopFlag=false;
$('vol').oninput=async()=>{$('vv').textContent=$('vol').value+'%';await fetch('/volume?v='+$('vol').value)};
$('stop').onclick=async()=>{stopFlag=true;await fetch('/stop');$('status').textContent='Stopped';};
$('play').onclick=async()=>{
 const f=$('file').files[0];if(!f){$('status').textContent='Select an audio file first.';return}
 stopFlag=false;$('status').textContent='Decoding '+f.name+'…';
 try{
  const C=window.AudioContext||window.webkitAudioContext,ctx=new C({sampleRate:22050});
  const decoded=await ctx.decodeAudioData(await f.arrayBuffer());
  const src=decoded.getChannelData(0),step=decoded.sampleRate/22050;
  const count=Math.floor(src.length/step),block=2048;
  for(let p=0;p<count&&!stopFlag;p+=block){
   const n=Math.min(block,count-p),buf=new ArrayBuffer(n*2),v=new DataView(buf);
   for(let i=0;i<n;i++){let x=Math.max(-1,Math.min(1,src[Math.floor((p+i)*step)]));v.setInt16(i*2,x<0?x*32768:x*32767,true)}
   const r=await fetch('/pcm',{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:buf});
   if(!r.ok)throw new Error('ESP32 stream error');
   $('status').textContent='Playing '+f.name+' — '+Math.round(100*(p+n)/count)+'%';
  }
  await ctx.close();if(!stopFlag)$('status').textContent='Finished: '+f.name;
 }catch(e){$('status').textContent='Error: '+e.message}
};
</script></body></html>
)WAHTML";

static void waStop() { waPlaying = false; i2s_zero_dma_buffer(I2S_NUM_0); }
static void waBegin() {
  if (waReady) return;
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = 22050;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.intr_alloc_flags = 0;
  c.dma_buf_count = 8;
  c.dma_buf_len = 256;
  c.use_apll = false;
  c.tx_desc_auto_clear = true;
  c.fixed_mclk = 0;
  if (i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) != ESP_OK) return;
  i2s_pin_config_t pins = {};
  pins.bck_io_num = 4; pins.ws_io_num = 5; pins.data_out_num = 6; pins.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) { i2s_driver_uninstall(I2S_NUM_0); return; }
  i2s_zero_dma_buffer(I2S_NUM_0);
  waReady = true;
}
static void waInit() {
  waBegin();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WA_SSID, WA_PASS);
  waServer.on("/", HTTP_GET, [](){ waServer.send_P(200, "text/html", WA_PAGE); });
  waServer.on("/volume", HTTP_GET, [](){
    if (waServer.hasArg("v")) waVolume = (uint8_t)constrain(waServer.arg("v").toInt(), 0, 100);
    waServer.send(200, "text/plain", "OK");
  });
  waServer.on("/stop", HTTP_GET, [](){ waStop(); waServer.send(200, "text/plain", "OK"); });
  waServer.on("/pcm", HTTP_POST, [](){ waServer.send(200, "text/plain", "OK"); }, nullptr,
    [](){
      if (!waReady) { waServer.send(503, "text/plain", "I2S unavailable"); return; }
      String body = waServer.arg("plain");
      size_t samples = body.length() / 2;
      static int16_t stereo[4096];
      if (samples > 2048) samples = 2048;
      const uint8_t* raw = (const uint8_t*)body.c_str();
      for (size_t i=0;i<samples;i++) {
        int16_t s = (int16_t)((uint16_t)raw[i*2] | ((uint16_t)raw[i*2+1] << 8));
        s = (int16_t)((int32_t)s * waVolume / 100);
        stereo[i*2] = s; stereo[i*2+1] = s;
      }
      size_t written=0;
      i2s_write(I2S_NUM_0, stereo, samples*4, &written, portMAX_DELAY);
      waPlaying = true; waLastClient = millis();
    });
  waServer.begin();
}
static void waUpdate() { waServer.handleClient(); }
static void waShutdown() { waStop(); waServer.stop(); WiFi.softAPdisconnect(true); if(waReady){i2s_driver_uninstall(I2S_NUM_0);waReady=false;} }
static void waGameInit() { toast("JOIN ARCADE-AUDIO"); }
static void waGameUpdate() { waUpdate(); if(in.bP) gotoMenu=true; }
static void waGameDraw() {
  u8g2.setFont(FONT_M); textC("WI-FI AUDIO", 10);
  u8g2.setFont(FONT_S); textC("JOIN: ARCADE-AUDIO", 25);
  textC("PASS: arcade1234", 36);
  textC("OPEN: 192.168.4.1", 47);
  textC(waReady ? "MAX98357A: READY" : "I2S INIT FAILED", 59);
}
static void waGameIcon(int x,int y) {
  u8g2.drawDisc(x+16,y+16,3);
  u8g2.drawArc(x+16,y+16,8,8,200,340);
  u8g2.drawArc(x+16,y+16,13,13,205,335);
}
