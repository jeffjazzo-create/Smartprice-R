#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <ArduinoJson.h>
#include <TJpg_Decoder.h>

constexpr int RX_SCANNER=22, TX_SCANNER=27, SETUP_BUTTON=0;
constexpr int TFT_MISO=12, TFT_MOSI=13, TFT_SCK=14, TFT_CS=15, TFT_DC=2, TFT_BL=21;
constexpr uint32_t SLIDE_MS=6000, RESULT_MS=6500, PROBE_MS=5000;
constexpr size_t MAX_JPG=65536;
constexpr unsigned SLIDE_COUNT=3;
constexpr uint16_t NAVY=0x10A4, CARD=0x2127, PURPLE=0xAC9F, MINT=0x6736, WHITE=0xF7BF;
const char *slideMessages[]={"CONSULTE O PRECO", "CONFIRA AQUI", "APONTE O CODIGO"};
SPIClass lcdBus(HSPI);
Adafruit_ILI9341 lcd(&lcdBus,TFT_DC,TFT_CS,-1);
HardwareSerial scanner(2);
Preferences prefs;
WebServer portal(80);
String ssid, password, server, terminal, identity, idleText, apName, apKey;
String barcode;
uint32_t nextProbe=0, nextSlide=0, resultUntil=0, buttonSince=0, restartAt=0;
unsigned slide=0;
bool inPortal=false, online=false, showingResult=false, ignoreUntilEol=false, fsReady=false;
File uploadFile;
int uploadSlot=-1;
bool uploadOk=false;
size_t uploadSize=0;

bool reached(uint32_t moment) { return int32_t(millis()-moment)>=0; }

String encode(const String &value) {
  String result;
  for (size_t i=0;i<value.length();++i) {
    unsigned char c=value[i];
    if ((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~') result+=char(c);
    else { char hex[4]; snprintf(hex,sizeof(hex),"%%%02X",unsigned(c)); result+=hex; }
  }
  return result;
}

String html(const String &value) {
  String escaped=value;
  escaped.replace("&","&amp;");
  escaped.replace("<","&lt;");
  escaped.replace(">","&gt;");
  escaped.replace("\"","&quot;");
  return escaped;
}

// A fonte padrão do display é de um byte. Translitera caracteres portugueses.
String displayText(const String &input) {
  static const char *from[]={"á","à","â","ã","ä","é","è","ê","í","ì","î","ó","ò","ô","õ","ú","ù","û","ü","ç","Á","À","Â","Ã","É","Ê","Í","Ó","Ô","Õ","Ú","Ü","Ç","–","—"};
  static const char to[]="aaaaaeeeiiioooouuuucAAAAEEIOOOUUC--";
  static_assert(sizeof(from)/sizeof(from[0])==sizeof(to)-1,"mapa de caracteres");
  String output=input;
  for(size_t i=0;i<sizeof(from)/sizeof(from[0]);++i) {
    char replacement[]={to[i],0};
    output.replace(from[i],replacement);
  }
  for(size_t i=0;i<output.length();++i) if(uint8_t(output[i])<32 || uint8_t(output[i])>126) output.setCharAt(i,' ');
  return output;
}

void line(String text,int y,uint8_t size,uint16_t color=WHITE) {
  text=displayText(text);
  const unsigned limit=312/(6*size);
  if(text.length()>limit) text=text.substring(0,limit-3)+"...";
  lcd.setTextSize(size);
  lcd.setTextColor(color);
  lcd.setCursor((320-int(text.length())*6*size)/2,y);
  lcd.print(text);
}

void frame() {
  lcd.fillScreen(NAVY);
  lcd.fillRect(0,0,320,35,CARD);
  line("JJ SMARTPRICE R",10,2,PURPLE);
}

void notice(const String &title,const String &detail="") {
  frame();
  line(title,93,2);
  line(detail,129,1,MINT);
}

bool jpgOutput(int16_t x,int16_t y,uint16_t w,uint16_t h,uint16_t *pixels) {
  if(x+w>320 || y+h>193) return false;
  lcd.drawRGBBitmap(x,y,pixels,w,h);
  return true;
}

String jpgPath(unsigned slot) { return "/slide"+String(slot)+".jpg"; }

bool drawSlide(unsigned slot) {
  if(!fsReady) return false;
  File file=LittleFS.open(jpgPath(slot));
  if(!file || !file.size() || file.size()>MAX_JPG) return false;
  const size_t length=file.size();
  auto *data=static_cast<uint8_t*>(malloc(length));
  if(!data) return false;
  bool ok=file.read(data,length)==length && TJpgDec.drawJpg(0,0,data,length)==JDR_OK;
  free(data);
  return ok;
}

void standby() {
  frame();
  if(!drawSlide(slide)) {
    frame();
    line(slideMessages[slide],95,2);
    line("Leitor de precos",129,1,MINT);
  }
  lcd.fillRect(0,192,320,48,CARD);
  line(idleText,208,2,MINT);
  nextSlide=millis()+SLIDE_MS;
}

String money(double amount) {
  String value(amount,2);
  value.replace('.',',');
  return "R$ "+value;
}

void productScreen(JsonObjectConst product,JsonObjectConst label) {
  frame();
  String name=displayText(product["name"]|"Produto");
  if(name.length()>25) {
    int split=name.lastIndexOf(' ',25);
    if(split<1) split=25;
    line(name.substring(0,split),57,2);
    String second=name.substring(split);
    second.trim();
    line(second,79,2);
  } else line(name,69,2);
  bool weighed=!label["total"].isNull();
  line(money(weighed ? label["total"].as<double>() : product["price"].as<double>()),117,4,MINT);
  String unit=product["unit"]|"";
  if(weighed && !label["weight"].isNull()) {
    String weight(label["weight"].as<double>(),3);
    weight.replace('.',',');
    line(weight+" kg  |  "+money(product["price"].as<double>())+"/kg",175,1);
  } else if(!weighed && unit.length()) line("Por "+unit,175,1);
}

int get(const String &path,String &body) {
  if(WiFi.status()!=WL_CONNECTED) return -1;
  WiFiClient client;
  HTTPClient http;
  if(!http.begin(client,server+path)) return -1;
  http.setConnectTimeout(1100);
  http.setTimeout(1600);
  int code=http.GET();
  if(code>0) body=http.getString();
  http.end();
  return code;
}

void offline() {
  online=false;
  showingResult=false;
  notice("Terminal offline",server);
}

void lookup(const String &code) {
  String body;
  int status=get("/api/price?code="+encode(code)+"&id="+identity+"&terminal="+encode(terminal),body);
  nextProbe=millis()+PROBE_MS;
  if(status<=0) { offline(); return; }
  online=true;
  showingResult=true;
  resultUntil=millis()+RESULT_MS;
  JsonDocument doc;
  DeserializationError error=deserializeJson(doc,body);
  if(status==200 && !error && doc["product"].is<JsonObjectConst>()) {
    productScreen(doc["product"].as<JsonObjectConst>(),doc["label"].as<JsonObjectConst>());
  } else if(status==404 && !error && doc.containsKey("product")) notice("Produto nao encontrado",code);
  else if(status==401 || status==403) notice("Terminal nao autorizado","Confira a licenca e o limite no servidor");
  else if(status==422 || status==400) notice("Codigo invalido",code);
  else if(status==503) notice("Catalogo indisponivel","Verifique o servidor SmartPrice");
  else notice("Erro na consulta","Verifique o endereco do servidor");
}

void scanInput() {
  while(scanner.available()) {
    unsigned char c=scanner.read();
    if(c=='\r'||c=='\n') {
      if(!ignoreUntilEol && barcode.length()) {
        String code=barcode;
        barcode="";
        lookup(code);
      }
      barcode="";
      ignoreUntilEol=false;
    } else if(c<32 || c==127 || barcode.length()>=96) {
      barcode="";
      ignoreUntilEol=true;
    } else if(!ignoreUntilEol) barcode+=char(c);
  }
}

void showPortal() {
  String page=F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>JJ SmartPrice R</title><style>body{font:16px system-ui;background:#121426;color:#f5f4ff;max-width:500px;margin:24px auto;padding:0 16px}label{display:block;margin:12px 0}input,button,select{box-sizing:border-box;width:100%;padding:10px;margin:4px 0;border-radius:7px}button{background:#aa91ff;color:#121426;font-weight:bold}</style><h1>JJ SmartPrice R</h1><form method='post' action='/save'>");
  page+="<label>Wi-Fi 2,4 GHz<input required name='ssid' maxlength='32' value=\""+html(ssid)+"\"></label>";
  page+=F("<label>Senha do Wi-Fi<input type='password' name='password' maxlength='64' placeholder='Em branco mantém a senha se a rede for a mesma'></label><label><input style='width:auto' type='checkbox' name='open' value='1'> Rede sem senha</label>");
  page+="<label>Endereço do servidor<input required name='server' maxlength='100' placeholder='192.168.1.10:8780' value=\""+html(server)+"\"></label>";
  page+="<label>Nome do terminal<input required maxlength='48' name='terminal' value=\""+html(terminal)+"\"></label>";
  page+="<label>Mensagem de espera<input maxlength='25' name='idle' value=\""+html(idleText)+"\"></label>";
  page+=F("<button>Salvar e reiniciar</button></form><h2>Imagens de espera</h2><p>Envie JPG comum (baseline), de 320 × 192 px e até 64 KiB. O terminal alterna três posições.</p>");
  for(unsigned i=0;i<SLIDE_COUNT;++i) {
    page+="<form method='post' enctype='multipart/form-data' action='/image"+String(i)+"'><label>Imagem "+String(i+1)+"<input required type='file' name='file' accept='image/jpeg'></label><button>Enviar imagem</button></form>";
  }
  portal.send(200,"text/html; charset=utf-8",page);
}

bool validServer(const String &url) {
  if(!url.startsWith("http://")) return false;
  const String authority=url.substring(7);
  const int colon=authority.indexOf(':');
  String host=colon<0 ? authority : authority.substring(0,colon);
  if(!host.length()) return false;
  for(size_t i=0;i<host.length();++i) {
    char c=host[i];
    if(!isalnum((unsigned char)c) && c!='.' && c!='-') return false;
  }
  if(colon<0) return true;
  String port=authority.substring(colon+1);
  if(!port.length()||port.length()>5) return false;
  for(size_t i=0;i<port.length();++i) if(!isDigit(port[i])) return false;
  return port.toInt()>0 && port.toInt()<65536;
}

void savePortal() {
  String newSsid=portal.arg("ssid"), newPassword=portal.arg("password"), newServer=portal.arg("server");
  String newTerminal=portal.arg("terminal"), newIdle=portal.arg("idle");
  newServer.trim();
  if(newServer.indexOf("://")<0) newServer="http://"+newServer;
  while(newServer.endsWith("/")) newServer.remove(newServer.length()-1);
  if(!newSsid.length() || newSsid.length()>32 || newPassword.length()>64 ||
     !newTerminal.length() || newTerminal.length()>48 || newIdle.length()>50 ||
     newServer.length()>107 || !validServer(newServer)) {
    portal.send(400,"text/plain; charset=utf-8","Confira os campos. Use IP ou nome do servidor, com a porta se necessário.");
    return;
  }
  if(portal.hasArg("open")) newPassword="";
  else if(!newPassword.length() && newSsid==ssid) newPassword=password;
  if(newIdle=="") newIdle="Passe o produto";
  JsonDocument config;
  config["ssid"]=newSsid; config["password"]=newPassword; config["server"]=newServer;
  config["terminal"]=newTerminal; config["idle"]=newIdle;
  String settings;
  serializeJson(config,settings);
  if(prefs.putString("config",settings)!=settings.length()) {
    portal.send(500,"text/plain; charset=utf-8","Falha ao gravar configuração.");
    return;
  }
  portal.send(200,"text/plain; charset=utf-8","Configuração salva. O terminal vai reiniciar e testar a rede.");
  restartAt=millis()+900;
}

void handleUpload(unsigned slot) {
  HTTPUpload &upload=portal.upload();
  if(upload.status==UPLOAD_FILE_START) {
    if(uploadFile) uploadFile.close();
    uploadSlot=slot; uploadOk=false; uploadSize=0;
    if(fsReady) {
      LittleFS.remove("/upload.tmp");
      uploadFile=LittleFS.open("/upload.tmp","w");
      uploadOk=bool(uploadFile);
    }
  } else if(upload.status==UPLOAD_FILE_WRITE && uploadOk && uploadSlot==int(slot)) {
    uploadSize+=upload.currentSize;
    if(uploadSize>MAX_JPG || uploadFile.write(upload.buf,upload.currentSize)!=upload.currentSize) uploadOk=false;
  } else if(upload.status==UPLOAD_FILE_END) {
    if(uploadFile) uploadFile.close();
    if(!uploadOk || uploadSize==0) return;
    File file=LittleFS.open("/upload.tmp");
    uint16_t w=0,h=0;
    auto *data=static_cast<uint8_t*>(malloc(uploadSize));
    uploadOk=file && data && file.read(data,uploadSize)==uploadSize &&
             TJpgDec.getJpgSize(&w,&h,data,uploadSize)==JDR_OK && w==320 && h==192;
    file.close();
    free(data);
    if(uploadOk) {
      // LittleFS renomeia o temporário sobre o arquivo anterior.
      uploadOk=LittleFS.rename("/upload.tmp",jpgPath(slot));
      slide=slot;
    }
  } else if(upload.status==UPLOAD_FILE_ABORTED) {
    if(uploadFile) uploadFile.close();
    uploadOk=false;
    if(fsReady) LittleFS.remove("/upload.tmp");
  }
}

void beginPortal() {
  if(inPortal) return;
  inPortal=true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apName.c_str(),apKey.c_str());
  portal.on("/",HTTP_GET,showPortal);
  portal.on("/save",HTTP_POST,savePortal);
  for(unsigned i=0;i<SLIDE_COUNT;++i) {
    String route="/image"+String(i);
    portal.on(route.c_str(),HTTP_POST,[i]() {
      if(uploadOk && uploadSlot==int(i)) {
        portal.sendHeader("Location","/");
        portal.send(303,"text/plain","");
      } else portal.send(400,"text/plain; charset=utf-8","Imagem recusada. Use JPG baseline de 320 x 192 e no máximo 64 KiB.");
    },[i]() { handleUpload(i); });
  }
  portal.begin();
  frame();
  line("CONFIGURAR TERMINAL",58,2);
  line(apName,92,2);
  line("Senha: "+apKey,126,2,MINT);
  line("Abra http://192.168.4.1",175,2);
}

void setup() {
  Serial.begin(115200);
  scanner.setRxBufferSize(512);
  scanner.begin(9600,SERIAL_8N1,RX_SCANNER,TX_SCANNER);
  pinMode(SETUP_BUTTON,INPUT_PULLUP);
  pinMode(TFT_BL,OUTPUT);
  digitalWrite(TFT_BL,HIGH);
  lcdBus.begin(TFT_SCK,TFT_MISO,TFT_MOSI,TFT_CS);
  lcd.begin(27000000);
  lcd.setRotation(1);
  lcd.setTextWrap(false);
  TJpgDec.setJpgScale(1);
  TJpgDec.setSwapBytes(false);
  TJpgDec.setCallback(jpgOutput);
  fsReady=LittleFS.begin(true);
  prefs.begin("smartprice",false);
  char id[13];
  snprintf(id,sizeof(id),"%012llx",static_cast<unsigned long long>(ESP.getEfuseMac()&0xffffffffffffULL));
  identity=id;
  apName="SmartPrice-"+identity.substring(8);
  apKey=prefs.getString("apkey","");
  if(apKey.length()<8) {
    char key[11];
    snprintf(key,sizeof(key),"R-%08lx",static_cast<unsigned long>(esp_random()));
    apKey=key;
    prefs.putString("apkey",apKey);
  }
  JsonDocument config;
  deserializeJson(config,prefs.getString("config","{}"));
  ssid=config["ssid"]|"";
  password=config["password"]|"";
  server=config["server"]|"";
  terminal=config["terminal"]|"JJ SmartPrice R";
  idleText=config["idle"]|"Passe o produto";
  if(!ssid.length() || !validServer(server)) { beginPortal(); return; }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(),password.c_str());
  notice("Conectando",ssid);
}

void loop() {
  if(inPortal) {
    portal.handleClient();
    if(restartAt && reached(restartAt)) ESP.restart();
    delay(2);
    return;
  }
  if(digitalRead(SETUP_BUTTON)==LOW) {
    if(!buttonSince) buttonSince=millis();
    if(millis()-buttonSince>=3000) { beginPortal(); return; }
  } else buttonSince=0;
  if(WiFi.status()!=WL_CONNECTED && online) offline();
  scanInput();
  if(reached(nextProbe)) {
    String body;
    int status=get("/api/status",body);
    bool reachable=status==200;
    nextProbe=millis()+PROBE_MS;
    if(reachable!=online || (!reachable && !showingResult)) {
      if(!reachable) offline();
      else { online=true; showingResult=false; standby(); }
    }
  }
  if(online && ((showingResult && reached(resultUntil)) || (!showingResult && reached(nextSlide)))) {
    if(!showingResult) slide=(slide+1)%SLIDE_COUNT;
    showingResult=false;
    standby();
  }
  delay(2);
}
