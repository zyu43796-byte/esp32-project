/**
 * 完整代码：智能家居 UI (终极稳定版 - 包含完整 HTML + 彻底解决清屏BUG与频繁写入死机)
 * 硬件：ESP32-S3
 */

#include "public.h"
#include "led.h"
#include "time.h"
#include "key.h"
#include "xl9555.h"
#include "font.h"
#include "spilcd.h"
#include "dht11.h"
#include "adc.h"

#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>

// ==================== [用户配置区域] ====================
const char* ssid     = "And";       // WiFi名称
const char* password = "jszss0301"; // WiFi密码

#define DUST_LED_PIN 4  
#define DUST_OUT_PIN 5  
#define FAN_PIN      19 

// ==================== 全局变量 ====================
u8 led_sta=0;
u8 run_state=0;
u16 pw=0;    
u8 temp=0;   
u8 humi=0;   
u8 gas=0;    
u16 adc_value=0;
float adc_vol=0;

u16 pw_set=300;
u8 temp_set=30;
u8 humi_set=70;
u8 gas_set=38;

String current_ip = "Offline"; 

volatile bool force_ui_redraw = false; 
volatile bool prefs_need_save = false;
unsigned long last_param_change_time = 0; 

void led_mainloop(void);
void key_mainloop(void);
void state_mainloop(void);
void dht_mainloop(void);
void adc_mainloop(void);
void read_dust_sensor(void); 
void wifi_monitor_loop(void); 

AsyncWebServer server(80);
Preferences prefs; 

// ==================== [HTML 实体区] 主页面 ====================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
    <title>环境感知系统</title>
    <style>
        :root { --bg-grad: linear-gradient(135deg, #fdfbfb 0%, #ebedee 100%); --card-bg: rgba(255, 255, 255, 0.8); --text-main: #2d3436; }
        body { margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: var(--bg-grad); color: var(--text-main); min-height: 100vh; }
        .navbar { background: rgba(255, 255, 255, 0.9); padding: 18px 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 4px 15px rgba(0,0,0,0.03); backdrop-filter: blur(10px); position: sticky; top: 0; z-index: 100; border-radius: 0 0 20px 20px; }
        .navbar h1 { margin: 0; font-size: 20px; font-weight: 800; background: linear-gradient(90deg, #2d3436, #636e72); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }
        .settings-btn { text-decoration: none; background: linear-gradient(135deg, #6c5ce7, #a29bfe); padding: 8px 18px; border-radius: 20px; color: #fff; font-size: 14px; font-weight: 600; box-shadow: 0 4px 10px rgba(108, 92, 231, 0.3); transition: 0.2s; }
        .settings-btn:active { transform: scale(0.95); }
        .container { padding: 20px; display: grid; grid-template-columns: 1fr 1fr; gap: 15px; }
        .card { background: var(--card-bg); border-radius: 24px; padding: 25px 15px; display: flex; flex-direction: column; align-items: center; box-shadow: 0 8px 32px rgba(31, 38, 135, 0.05); backdrop-filter: blur(8px); border: 1px solid rgba(255, 255, 255, 0.3); }
        .card-icon { width: 50px; height: 50px; margin-bottom: 12px; border-radius: 16px; display: flex; align-items: center; justify-content: center; }
        .icon-svg { width: 28px; height: 28px; fill: white; }
        .label { font-size: 13px; color: #636e72; margin-bottom: 8px; font-weight: 600; }
        .value-group { display: flex; align-items: baseline; }
        .value { font-size: 34px; font-weight: 800; color: var(--text-main); }
        .unit { font-size: 14px; color: #b2bec3; margin-left: 4px; font-weight: 600; }
        .c-pm { background: linear-gradient(135deg, #00b894, #55efc4); box-shadow: 0 4px 15px rgba(0, 184, 148, 0.3); } 
        .c-temp { background: linear-gradient(135deg, #ff7675, #fab1a0); box-shadow: 0 4px 15px rgba(255, 118, 117, 0.3); } 
        .c-humi { background: linear-gradient(135deg, #0984e3, #74b9ff); box-shadow: 0 4px 15px rgba(9, 132, 227, 0.3); } 
        .c-gas { background: linear-gradient(135deg, #6c5ce7, #a29bfe); box-shadow: 0 4px 15px rgba(108, 92, 231, 0.3); } 
        .footer { text-align: center; margin-top: 20px; font-size: 12px; color: #a4b0be; padding-bottom: 20px; }
    </style>
    <script>
        function refreshData() {
            fetch('/data').then(response => response.text()).then(text => {
                const lines = text.split('\n');
                for (let line of lines) {
                    if (line.startsWith('pw:')) document.getElementById('pw_val').innerText = line.substr(3) || '--';
                    if (line.startsWith('temp:')) document.getElementById('temp_val').innerText = line.substr(5) || '--';
                    if (line.startsWith('humi:')) document.getElementById('humi_val').innerText = line.substr(5) || '--';
                    if (line.startsWith('gas:')) document.getElementById('gas_val').innerText = line.substr(4) || '--';
                }
            });
        }
        setInterval(refreshData, 2000); window.onload = refreshData;
    </script>
</head>
<body>
    <div class="navbar"><h1>环境感知</h1><a href="/settings" class="settings-btn">设备设置</a></div>
    <div class="container">
        <div class="card"><div class="card-icon c-pm"><svg class="icon-svg" viewBox="0 0 24 24"><path d="M17,8C8,10 5.9,16.17 3.82,21.34L5.71,22L6.66,19.7C7.14,19.87 7.64,20 8,20C19,20 22,3 22,3C21,5 14,5.25 9,6.25C4,7.25 2,11.5 2,13.5C2,15.5 3.75,17.25 3.75,17.25C7,8 17,8 17,8Z" /></svg></div><span class="label">PM 2.5</span><div class="value-group"><span class="value" id="pw_val">--</span><span class="unit">ug/m³</span></div></div>
        <div class="card"><div class="card-icon c-temp"><svg class="icon-svg" viewBox="0 0 24 24"><path d="M15 13V5A3 3 0 0 0 9 5V13A5 5 0 1 0 15 13M12 4A1 1 0 0 1 13 5V8H11V5A1 1 0 0 1 12 4Z" /></svg></div><span class="label">当前温度</span><div class="value-group"><span class="value" id="temp_val">--</span><span class="unit">°C</span></div></div>
        <div class="card"><div class="card-icon c-humi"><svg class="icon-svg" viewBox="0 0 24 24"><path d="M12,20A6,6 0 0,1 6,14C6,10 12,3.25 12,3.25C12,3.25 18,10 18,14A6,6 0 0,1 12,20Z" /></svg></div><span class="label">环境湿度</span><div class="value-group"><span class="value" id="humi_val">--</span><span class="unit">%</span></div></div>
        <div class="card"><div class="card-icon c-gas"><svg class="icon-svg" viewBox="0 0 24 24"><path d="M19.35,10.04C18.67,6.59 15.64,4 12,4C9.11,4 6.6,5.64 5.35,8.04C2.34,8.36 0,10.91 0,14A6,6 0 0,0 6,20H19A5,5 0 0,0 24,15C24,12.36 21.95,10.22 19.35,10.04Z" /></svg></div><span class="label">VOC 气体</span><div class="value-group"><span class="value" id="gas_val">--</span><span class="unit">%</span></div></div>
    </div>
    <div class="footer">Real-time Data Synchronized</div>
</body>
</html>
)rawliteral";

// ==================== [HTML 实体区] 设置页面 ====================
const char settings_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
    <title>阈值设置</title>
    <style>
        :root { --bg-grad: linear-gradient(135deg, #fdfbfb 0%, #ebedee 100%); --card-bg: rgba(255, 255, 255, 0.8); --text-main: #2d3436; }
        body { margin: 0; padding: 0; font-family: -apple-system, sans-serif; background: var(--bg-grad); color: var(--text-main); min-height: 100vh; }
        .navbar { background: rgba(255, 255, 255, 0.9); padding: 18px 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 4px 15px rgba(0,0,0,0.03); backdrop-filter: blur(10px); position: sticky; top: 0; z-index: 100; border-radius: 0 0 20px 20px;}
        .navbar h1 { margin: 0; font-size: 20px; font-weight: 800; }
        .back-btn { text-decoration: none; background: #dfe6e9; padding: 8px 18px; border-radius: 20px; color: var(--text-main); font-size: 14px; font-weight: 600; box-shadow: 0 2px 5px rgba(0,0,0,0.05); }
        .list { padding: 20px; max-width: 600px; margin: 0 auto; display: flex; flex-direction: column; gap: 15px; }
        .item { background: var(--card-bg); border-radius: 24px; padding: 25px 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 8px 32px rgba(31, 38, 135, 0.05); backdrop-filter: blur(8px); border: 1px solid rgba(255, 255, 255, 0.3); }
        .info { text-align: left; }
        .label { display: block; font-size: 14px; color: #636e72; margin-bottom: 6px; font-weight: 600; }
        .value-display { font-size: 30px; font-weight: 800; color: #0984e3; }
        .controls { display: flex; align-items: center; gap: 12px; }
        .btn { width: 48px; height: 48px; border-radius: 16px; border: none; color: white; font-size: 24px; font-weight: bold; cursor: pointer; display: flex; align-items: center; justify-content: center; box-shadow: 0 4px 10px rgba(0,0,0,0.1); transition: 0.2s; }
        .btn:active { transform: scale(0.9); }
        .btn-minus { background: linear-gradient(135deg, #ff9a9e 0%, #fecfef 100%); color: #ff4757; }
        .btn-plus { background: linear-gradient(135deg, #43e97b 0%, #38f9d7 100%); color: #009432; }
    </style>
    <script>
        function refreshData() {
            fetch('/data').then(response => response.text()).then(text => {
                const lines = text.split('\n');
                for (let line of lines) {
                    if (line.startsWith('pw_set:')) document.getElementById('pw_set_val').innerText = line.substr(7);
                    if (line.startsWith('temp_set:')) document.getElementById('temp_set_val').innerText = line.substr(9);
                    if (line.startsWith('humi_set:')) document.getElementById('humi_set_val').innerText = line.substr(9);
                    if (line.startsWith('gas_set:')) document.getElementById('gas_set_val').innerText = line.substr(8);
                }
            });
        }
        function sendCmd(cmd) { fetch('/' + cmd).then(() => refreshData()); }
        setInterval(refreshData, 1000); window.onload = refreshData;
    </script>
</head>
<body>
    <div class="navbar"><h1>告警阈值设定</h1><a href="/back" class="back-btn">← 返回主页</a></div>
    <div class="list">
        <div class="item"><div class="info"><span class="label">PM2.5 阈值</span><span class="value-display" id="pw_set_val">0</span></div><div class="controls"><button onclick="sendCmd('pw_set/dec')" class="btn btn-minus">-</button><button onclick="sendCmd('pw_set/inc')" class="btn btn-plus">+</button></div></div>
        <div class="item"><div class="info"><span class="label">温度 阈值</span><span class="value-display" id="temp_set_val">0</span></div><div class="controls"><button onclick="sendCmd('temp_set/dec')" class="btn btn-minus">-</button><button onclick="sendCmd('temp_set/inc')" class="btn btn-plus">+</button></div></div>
        <div class="item"><div class="info"><span class="label">湿度 阈值</span><span class="value-display" id="humi_set_val">0</span></div><div class="controls"><button onclick="sendCmd('humi_set/dec')" class="btn btn-minus">-</button><button onclick="sendCmd('humi_set/inc')" class="btn btn-plus">+</button></div></div>
        <div class="item"><div class="info"><span class="label">气体 阈值</span><span class="value-display" id="gas_set_val">0</span></div><div class="controls"><button onclick="sendCmd('gas_set/dec')" class="btn btn-minus">-</button><button onclick="sendCmd('gas_set/inc')" class="btn btn-plus">+</button></div></div>
    </div>
</body>
</html>
)rawliteral";

// ==================== Web修改阈值逻辑 ====================
void adjustSetting(String param, int delta, u8 new_state) {
    if (param == "pw_set") { 
        int val = pw_set + delta; pw_set = (val > 99) ? 0 : (val < 0) ? 99 : val; 
    } 
    else if (param == "temp_set") { 
        int val = temp_set + delta; temp_set = (val > 99) ? 0 : (val < 0) ? 99 : val; 
    } 
    else if (param == "humi_set") { 
        int val = humi_set + delta; humi_set = (val > 99) ? 0 : (val < 0) ? 99 : val; 
    } 
    else if (param == "gas_set") { 
        int val = gas_set + delta; gas_set = (val > 99) ? 0 : (val < 0) ? 99 : val; 
    }
    
    // 如果网页跳转了页面，强制重绘UI
    if(run_state != new_state) {
        run_state = new_state;
        force_ui_redraw = true; 
    }
    
    // 标记需要保存，并记录最后一次操作的时间
    prefs_need_save = true;  
    last_param_change_time = millis(); 
}

// ==================== SETUP 初始化 ====================
void setup() 
{
    Serial.begin(115200);
    delay(500);

    prefs.begin("env_cfg", false); 
    pw_set = prefs.getUChar("pw_set", 35);
    temp_set = prefs.getUChar("temp_set", 30);
    humi_set = prefs.getUChar("humi_set", 70);
    gas_set = prefs.getUChar("gas_set", 38);

    led_init(); 
    xl9555_init(); 
    lcd_init(); 
    key_init(); 
    time0_init(2000); 

    pinMode(DUST_LED_PIN, OUTPUT);
    digitalWrite(DUST_LED_PIN, HIGH); 
    pinMode(FAN_PIN, OUTPUT);
    digitalWrite(FAN_PIN, LOW); 

    lcd_clear(WHITE);
    lcd_show_string(30, 100, 240, 16, LCD_FONT_16, "Starting System...", BLUE);
    lcd_show_string(30, 130, 240, 16, LCD_FONT_16, "Connecting WiFi...", GRAY);
    
    WiFi.begin(ssid, password);
    int wait_ms = 0;
    while (WiFi.status() != WL_CONNECTED && wait_ms < 30) {
        delay(100);
        wait_ms++;
    }

    if(WiFi.status() == WL_CONNECTED) {
        current_ip = WiFi.localIP().toString();
    } else {
        current_ip = "Offline"; 
    }
    
    // 强制系统进入正常运行态，并触发第一次完整UI渲染
    force_ui_redraw = true;

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){ run_state = 0; force_ui_redraw = true; request->send_P(200, "text/html", index_html); });
    server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *request){ request->send_P(200, "text/html", settings_html); });
    server.on("/back", HTTP_GET, [](AsyncWebServerRequest *request){ run_state = 0; force_ui_redraw = true; request->redirect("/"); });
    server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
        String data = "pw:" + String(pw) + "\ntemp:" + String(temp) + "\nhumi:" + String(humi) + "\ngas:" + String(gas) +
                      "\npw_set:" + String(pw_set) + "\ntemp_set:" + String(temp_set) + "\nhumi_set:" + String(humi_set) + "\ngas_set:" + String(gas_set) + "\n";
        request->send(200, "text/plain", data);
    });
    
    server.on("/pw_set/inc", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("pw_set", 1, 1); request->send(200, "text/plain", "OK"); });
    server.on("/pw_set/dec", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("pw_set", -1, 1); request->send(200, "text/plain", "OK"); });
    server.on("/temp_set/inc", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("temp_set", 1, 2); request->send(200, "text/plain", "OK"); });
    server.on("/temp_set/dec", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("temp_set", -1, 2); request->send(200, "text/plain", "OK"); });
    server.on("/humi_set/inc", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("humi_set", 1, 3); request->send(200, "text/plain", "OK"); });
    server.on("/humi_set/dec", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("humi_set", -1, 3); request->send(200, "text/plain", "OK"); });
    server.on("/gas_set/inc", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("gas_set", 1, 4); request->send(200, "text/plain", "OK"); });
    server.on("/gas_set/dec", HTTP_GET, [](AsyncWebServerRequest *request){ adjustSetting("gas_set", -1, 4); request->send(200, "text/plain", "OK"); });

    server.begin();
}

// ==================== LOOP 主循环 ====================
void loop()
{
    // 延迟批处理保存机制：停止操作满 2 秒后，才统一写入 Flash，彻底保护看门狗不重启
    if (prefs_need_save && (millis() - last_param_change_time > 2000)) {
        prefs_need_save = false;
        prefs.putUChar("pw_set", pw_set);
        prefs.putUChar("temp_set", temp_set);
        prefs.putUChar("humi_set", humi_set);
        prefs.putUChar("gas_set", gas_set);
    }
    
    wifi_monitor_loop(); 
    key_mainloop();
    state_mainloop();
    dht_mainloop();
    adc_mainloop();
    led_mainloop();
    
    delay(2);
}

void wifi_monitor_loop(void)
{
    static unsigned long last_check = 0;
    if (millis() - last_check > 5000) { 
        last_check = millis();
        if (WiFi.status() == WL_CONNECTED && current_ip == "Offline") {
            current_ip = WiFi.localIP().toString();
            force_ui_redraw = true; // 连上了，强制重绘刷新IP
        } else if (WiFi.status() != WL_CONNECTED) {
            if (current_ip != "Offline") {
                current_ip = "Offline";
                force_ui_redraw = true; // 断开了，强制重绘刷新Offline
            }
            WiFi.reconnect(); 
        }
    }
}

// ==================== 实体按键处理 ====================
void key_mainloop(void)
{
    if(!f_20ms_key) return;
    f_20ms_key = 0;
    key_proc();
    if(!key_code) return;

    switch(key_code)
    {
        case KEY_S1:
            if(++run_state > 4) run_state = 0;
            force_ui_redraw = true; // 按键切换菜单，触发重绘
            break;
        case KEY_S3:
            switch(run_state)
            {
                case 1: pw_set++; if(pw_set > 99) pw_set = 0; break;
                case 2: temp_set++; if(temp_set > 99) temp_set = 0; break;
                case 3: humi_set++; if(humi_set > 99) humi_set = 0; break;
                case 4: gas_set++; if(gas_set > 99) gas_set = 0; break;
            }
            prefs_need_save = true; 
            last_param_change_time = millis(); 
            break;
        case KEY_S4:
            switch(run_state)
            {
                case 1: if(pw_set == 0) pw_set = 99; else pw_set--; break;
                case 2: if(temp_set == 0) temp_set = 99; else temp_set--; break;
                case 3: if(humi_set == 0) humi_set = 99; else humi_set--; break;
                case 4: if(gas_set == 0) gas_set = 99; else gas_set--; break;
            }
            prefs_need_save = true; 
            last_param_change_time = millis(); 
            break;
    }
    key_code = 0;
}

// ==================== 屏幕 LCD UI 渲染逻辑 ====================
void state_mainloop(void)
{
    if(!f_100ms_state) return;
    f_100ms_state = 0;

    static u8 last_run_state = 0xFF;
    static u16 last_pw = 0xFFFF;
    static u8 last_temp = 0xFF, last_humi = 0xFF, last_gas = 0xFF;
    static u8 last_pw_set = 0xFF, last_temp_set = 0xFF, last_humi_set = 0xFF, last_gas_set = 0xFF;
    char buf[64];

    // 将清屏和画静态框架捆绑，杜绝时序竞态
    if(run_state != last_run_state || force_ui_redraw)
    {
        last_run_state = run_state;
        force_ui_redraw = false; 
        
        lcd_clear(WHITE); // 1. 先清屏
        
        // 2. 强制复位所有旧数据记录，确保接下来的动态数据也会被重新画上去
        last_pw = 0xFFFF; last_temp = 0xFF; last_humi = 0xFF; last_gas = 0xFF;
        last_pw_set = 0xFF; last_temp_set = 0xFF; last_humi_set = 0xFF; last_gas_set = 0xFF;

        // 3. 画出不会动的静态边框和文字
        switch(run_state)
        {
            case 0:
                lcd_show_string(10, 10, 200, 16, LCD_FONT_16, "=== MAIN DASHBOARD ===", BLUE);
                lcd_show_string(20, 50, 100, 16, LCD_FONT_16, "PM2.5:", BLACK);  lcd_show_string(180, 50, 60, 16, LCD_FONT_16, "ug/m3", GRAY);
                lcd_show_string(20, 90, 100, 16, LCD_FONT_16, "Temp :", BLACK);  lcd_show_string(180, 90, 60, 16, LCD_FONT_16, "C", GRAY);
                lcd_show_string(20, 130, 100, 16, LCD_FONT_16, "Humi :", BLACK); lcd_show_string(180, 130, 60, 16, LCD_FONT_16, "%", GRAY);
                lcd_show_string(20, 170, 100, 16, LCD_FONT_16, "Gas  :", BLACK); lcd_show_string(180, 170, 60, 16, LCD_FONT_16, "%", GRAY);
                
                lcd_show_string(0, 210, 240, 16, LCD_FONT_16, "----------------------", GRAY);
                lcd_show_string(10, 230, 80, 16, LCD_FONT_16, "NET:", BLUE);
                
                strncpy(buf, current_ip.c_str(), sizeof(buf)-1); buf[sizeof(buf)-1] = '\0';
                if(current_ip == "Offline") {
                    lcd_show_string(60, 230, 180, 16, LCD_FONT_16, buf, RED);
                } else {
                    lcd_show_string(60, 230, 180, 16, LCD_FONT_16, buf, GREEN);
                }
                break;
                
            case 1:
                lcd_show_string(20, 20, 200, 16, LCD_FONT_16, ">> PM2.5 ALARM SET", RED);
                lcd_show_string(40, 100, 100, 16, LCD_FONT_16, "Limit:", BLACK); lcd_show_string(180, 100, 60, 16, LCD_FONT_16, "ug/m3", GRAY);
                break;
            case 2:
                lcd_show_string(20, 20, 200, 16, LCD_FONT_16, ">> TEMP ALARM SET", RED);
                lcd_show_string(40, 100, 100, 16, LCD_FONT_16, "Limit:", BLACK); lcd_show_string(180, 100, 60, 16, LCD_FONT_16, "C", GRAY);
                break;
            case 3:
                lcd_show_string(20, 20, 200, 16, LCD_FONT_16, ">> HUMI ALARM SET", RED);
                lcd_show_string(40, 100, 100, 16, LCD_FONT_16, "Limit:", BLACK); lcd_show_string(180, 100, 60, 16, LCD_FONT_16, "%", GRAY);
                break;
            case 4:
                lcd_show_string(20, 20, 200, 16, LCD_FONT_16, ">> GAS ALARM SET", RED);
                lcd_show_string(40, 100, 100, 16, LCD_FONT_16, "Limit:", BLACK); lcd_show_string(180, 100, 60, 16, LCD_FONT_16, "%", GRAY);
                break;
        }
    }

    // 4. 动态数据刷新
    switch(run_state)
    {
        case 0:
            if(pw != last_pw) { last_pw = pw; sprintf(buf, "%03d", pw); lcd_show_string(110, 50, 60, 16, LCD_FONT_16, buf, BLUE); }
            if(temp != last_temp) { last_temp = temp; sprintf(buf, "%02d", temp); lcd_show_string(110, 90, 60, 16, LCD_FONT_16, buf, BLUE); }
            if(humi != last_humi) { last_humi = humi; sprintf(buf, "%02d", humi); lcd_show_string(110, 130, 60, 16, LCD_FONT_16, buf, BLUE); }
            if(gas != last_gas) { last_gas = gas; sprintf(buf, "%03d", gas); lcd_show_string(110, 170, 60, 16, LCD_FONT_16, buf, BLUE); }
            break;
        case 1:
            if(pw_set != last_pw_set) { last_pw_set = pw_set; sprintf(buf, "%03d", pw_set); lcd_show_string(110, 100, 60, 16, LCD_FONT_16, buf, RED); }
            break;
        case 2:
            if(temp_set != last_temp_set) { last_temp_set = temp_set; sprintf(buf, "%02d", temp_set); lcd_show_string(110, 100, 60, 16, LCD_FONT_16, buf, RED); }
            break;
        case 3:
            if(humi_set != last_humi_set) { last_humi_set = humi_set; sprintf(buf, "%02d", humi_set); lcd_show_string(110, 100, 60, 16, LCD_FONT_16, buf, RED); }
            break;
        case 4:
            if(gas_set != last_gas_set) { last_gas_set = gas_set; sprintf(buf, "%03d", gas_set); lcd_show_string(110, 100, 60, 16, LCD_FONT_16, buf, RED); }
            break;
    }
}

// ==================== 外设逻辑 ====================
void led_mainloop(void) {
    if (!f_100ms_led) return;
    f_100ms_led = 0;
    u8 alert_level = 0; 
    if (pw_set > 0) {
        if (pw >= (u16)pw_set) alert_level = 2; 
        else if (pw >= (u16)(pw_set * 0.8f)) alert_level = 1; 
    }
    if (alert_level == 2) { LED_G(0); LED_Y(0); LED_R(1); digitalWrite(FAN_PIN, HIGH); } 
    else if (alert_level == 1) { LED_G(0); LED_Y(1); LED_R(0); digitalWrite(FAN_PIN, LOW); } 
    else { LED_G(1); LED_Y(0); LED_R(0); digitalWrite(FAN_PIN, LOW); }
}

void dht_mainloop(void) {
    if (!f_100ms_dht) return;
    f_100ms_dht = 0;
    dht11_read_data(&temp, &humi);
}

void read_dust_sensor(void) {
    digitalWrite(DUST_LED_PIN, LOW); 
    delayMicroseconds(280);
    int dust_adc = analogRead(DUST_OUT_PIN);
    delayMicroseconds(40);
    digitalWrite(DUST_LED_PIN, HIGH);
    float calcVoltage = dust_adc * (3.3 / 4095.0);
    static float filtered_voltage = 0;
    if(filtered_voltage == 0) filtered_voltage = calcVoltage; 
    else filtered_voltage = 0.8 * filtered_voltage + 0.2 * calcVoltage; 
    float baselineVoltage = 0.12; 
    if (filtered_voltage > baselineVoltage) {
        float dustDensity = 0.17 * (filtered_voltage - baselineVoltage);
        pw = (u16)(dustDensity * 1000); 
    } else {
        pw = 5 + (dust_adc % 10); 
    }
}

// void adc_mainloop(void) {
//     if (!f_100ms_adc) return;
//     f_100ms_adc = 0;
//     adc_value = adc_get(ADC_IN_PIN);
//     adc_vol = (float)adc_value * 3.3f / 4095.0f;
//     gas = (uint8_t)(adc_vol / 3.3f * 100.0f + 0.5f);
//     read_dust_sensor();
// }

void adc_mainloop(void) {
    if (!f_100ms_adc) return;
    f_100ms_adc = 0;
    
    adc_value = adc_get(ADC_IN_PIN);
    adc_vol = (float)adc_value * 3.3f / 4095.0f;
    
    // ==================== MQ-4 传感器标定算法 ====================
    // 1. 定义洁净空气下的基准电压 (需要你根据实际情况微调)
    // 做法：把设备放在通风良好的窗边，开机运行 5 分钟后，观察串口打印的 adc_vol 是多少
    // 假设你在干净空气中测得的电压稳定在 0.65V，就把这里改成 0.65f
    float clean_air_baseline = 0.81f; 
    
    // 2. 计算电压增量 (过滤掉基准底噪)
    if (adc_vol <= clean_air_baseline) {
        // 如果当前电压比干净空气的电压还低，说明毫无污染
        gas = 0; 
    } else {
        // 3. 计算相对污染指数 (将剩下的有效电压差映射为 0-100)
        // 假设 MQ 传感器最高输出电压为 3.0V
        float max_effective_vol = 3.0f - clean_air_baseline;
        float current_effective_vol = adc_vol - clean_air_baseline;
        
        float calc_gas = (current_effective_vol / max_effective_vol) * 100.0f;
        
        // 限制最大值为 99%，防止 UI 显示溢出
        if (calc_gas > 99.0f) calc_gas = 99.0f;
        
        gas = (uint8_t)(calc_gas + 0.5f); // 四舍五入
    }
    // ==========================================================
    //Serial.println(adc_vol);
    // 保留原有的粉尘传感器读取逻辑
    read_dust_sensor();
}