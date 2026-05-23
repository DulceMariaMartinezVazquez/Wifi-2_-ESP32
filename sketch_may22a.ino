#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include "esp_netif.h"

// ====== WIFI PRINCIPAL ======
const char* target_ssid = "IZZI-228C";
const char* target_pass = "eAhDGHtU";

// ====== PORTAL ======
const char* ap_ssid     = "Cafe Aroma WiFi";
const char* ap_password = "123456789";

const byte DNS_PORT = 53;
IPAddress apIP(192,168,4,1);
DNSServer dnsServer;
WebServer server(80);
bool usuarioAutenticado = false;

const char HTML_PORTAL[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Café Aroma</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;}
body{
  font-family:Arial,sans-serif;
  height:100vh;
  display:flex;
  justify-content:center;
  align-items:center;
  background:linear-gradient(135deg,#8B4513,#D2691E);
}
.box{
  background:white;
  width:90%;
  max-width:380px;
  padding:35px;
  border-radius:20px;
  box-shadow:0 8px 25px rgba(0,0,0,0.25);
  text-align:center;
}
.logo{font-size:55px;margin-bottom:10px;}
h1{color:#8B4513;margin-bottom:10px;}
p{color:#555;margin-bottom:25px;}
input{
  width:100%;
  padding:14px;
  margin-top:12px;
  border:none;
  border-radius:12px;
  background:#f2f2f2;
  font-size:15px;
}
input:focus{outline:none;border:2px solid #8B4513;}
button{
  width:100%;
  padding:14px;
  margin-top:18px;
  border:none;
  border-radius:12px;
  background:#8B4513;
  color:white;
  font-size:16px;
  cursor:pointer;
  transition:0.3s;
}
button:hover{background:#6B3410;}
.footer{margin-top:18px;font-size:13px;color:#888;}
</style>
</head>
<body>
<div class="box">
  <div class="logo">☕</div>
  <h1>Café Aroma</h1>
  <p>Regístrate para acceder al WiFi gratis</p>
  <form action="/login" method="POST">
    <input type="text"  name="nombre" placeholder="Tu nombre" required>
    <input type="email" name="correo" placeholder="Tu correo" required>
    <button type="submit">Conectarse ➜</button>
  </form>
  <div class="footer">Disfruta tu café y navegación ☕</div>
</div>
</body>
</html>
)rawliteral";

const char HTML_EXITO[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Conectando...</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;}
body{
  font-family:Arial,sans-serif;
  background:linear-gradient(135deg,#8B4513,#D2691E);
  height:100vh;
  display:flex;
  justify-content:center;
  align-items:center;
}
.box{
  background:white;
  width:90%;
  max-width:360px;
  padding:35px;
  border-radius:20px;
  text-align:center;
  box-shadow:0 8px 25px rgba(0,0,0,0.25);
}
.logo{font-size:45px;margin-bottom:10px;}
h1{color:#8B4513;margin-bottom:10px;}
.loader{
  margin:20px auto;
  border:5px solid #eee;
  border-top:5px solid #8B4513;
  border-radius:50%;
  width:45px;
  height:45px;
  animation:spin 1s linear infinite;
}
p{color:#666;font-size:14px;}
@keyframes spin{100%{transform:rotate(360deg);}}
</style>
</head>
<body>
<div class="box">
  <div class="logo">☕</div>
  <h1>¡Bienvenido!</h1>
  <div class="loader"></div>
  <p>Conectando a internet...</p>
</div>
<script>
setTimeout(function(){
  window.location.href="https://www.google.com";
},3000);
</script>
</body>
</html>
)rawliteral";

void handlePortal(){
  if(usuarioAutenticado){
    server.send_P(200,"text/html",HTML_EXITO);
  }else{
    server.send_P(200,"text/html",HTML_PORTAL);
  }
}

void handleLogin(){
  if(server.hasArg("nombre") && server.hasArg("correo")){
    String nombre = server.arg("nombre");
    String correo = server.arg("correo");
    Serial.println("\n=== NUEVO CLIENTE ===");
    Serial.print("Nombre: ");
    Serial.println(nombre);
    Serial.print("Correo: ");
    Serial.println(correo);
    usuarioAutenticado = true;
    dnsServer.stop();
    server.send_P(200,"text/html",HTML_EXITO);
  }
}

void setup(){
  Serial.begin(115200);
  WiFi.mode(WIFI_AP_STA);

  Serial.print("Conectando a internet...");
  WiFi.begin(target_ssid, target_pass);
  int contador = 0;
  while(WiFi.status() != WL_CONNECTED && contador < 20){
    delay(500);
    Serial.print(".");
    contador++;
  }

  if(WiFi.status() == WL_CONNECTED){
    Serial.println("\n Conectado!");
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
  }else{
    Serial.println("\n Sin internet.");
  }

  WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("Red: " + String(ap_ssid));

  esp_netif_t *netif_ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if(netif_ap != NULL){
    esp_netif_napt_enable(netif_ap);
    Serial.println(" NAT activado");
  }

  dnsServer.start(DNS_PORT, "*", apIP);
  server.on("/login", HTTP_POST, handleLogin);
  server.onNotFound(handlePortal);
  server.begin();
  Serial.println(" Portal listo");
}

void loop(){
  if(!usuarioAutenticado){
    dnsServer.processNextRequest();
  }
  server.handleClient();
  delay(2);
}