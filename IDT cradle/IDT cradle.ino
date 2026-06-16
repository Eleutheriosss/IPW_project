#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>
#include <Servo.h>

// ================= WIFI =================

const char* ssid = "Nothing";
const char* password = "Krishna@123";

// ================= PINS =================

#define DHT_PIN D1
#define DHT_TYPE DHT11

#define SOUND_DO_PIN D2
#define SERVO_PIN D6

// =========================================

#define TEMP_ALERT 35.0

DHT dht(DHT_PIN, DHT_TYPE);
Servo cradleServo;
ESP8266WebServer server(80);

float temperature = 0;
float humidity = 0;

bool soundDetected = false;
bool alertActive = false;

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;

// =========================================

String getHTML()
{
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta http-equiv="refresh" content="2">
<title>Smart Cradle Dashboard</title>

<style>

body{
  font-family:Arial;
  background:#f2f4f7;
  text-align:center;
  padding:20px;
}

h1{
  color:#333;
}

.container{
  display:flex;
  flex-wrap:wrap;
  justify-content:center;
  gap:20px;
}

.card{
  width:250px;
  background:white;
  border-radius:15px;
  padding:20px;
  box-shadow:0 3px 10px rgba(0,0,0,0.15);
}

.value{
  font-size:30px;
  font-weight:bold;
  color:#0077cc;
}

.alert{
  color:red;
  font-weight:bold;
}

.normal{
  color:green;
  font-weight:bold;
}

</style>
</head>

<body>

<h1>Smart Cradle Dashboard</h1>

<div class="container">

<div class="card">
<h2>Temperature</h2>
<div class="value">
)rawliteral";

  html += String(temperature,1);

  html += R"rawliteral(
°C
</div>
</div>

<div class="card">
<h2>Humidity</h2>
<div class="value">
)rawliteral";

  html += String(humidity,0);

  html += R"rawliteral(
%
</div>
</div>

<div class="card">
<h2>Baby Sound</h2>
<div class="value">
)rawliteral";

  html += (soundDetected ? "CRY DETECTED" : "QUIET");

  html += R"rawliteral(
</div>
</div>



</div>

</div>

</body>
</html>
)rawliteral";

  return html;
}

// =========================================

void handleRoot()
{
  server.send(200, "text/html", getHTML());
}

// =========================================

void setup()
{
  Serial.begin(115200);

  pinMode(SOUND_DO_PIN, INPUT);

  cradleServo.attach(SERVO_PIN);
  cradleServo.write(0);

  dht.begin();

  Serial.println();
  Serial.println("Connecting WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;

  while(WiFi.status() != WL_CONNECTED && attempts < 30)
  {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if(WiFi.status() == WL_CONNECTED)
  {
    Serial.println("WiFi Connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.begin();

    Serial.println("Web Server Started");
  }
  else
  {
    Serial.println("WiFi Failed");
  }
}

// =========================================

void loop()
{
  server.handleClient();

  unsigned long now = millis();

  if(now - lastRead >= READ_INTERVAL)
  {
    lastRead = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if(!isnan(h) && !isnan(t))
    {
      humidity = h;
      temperature = t;
    }

    soundDetected = (digitalRead(SOUND_DO_PIN) == LOW);

    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print(" C  Hum: ");
    Serial.print(humidity);
    Serial.print("%  Sound: ");
    Serial.println(soundDetected ? "CRY" : "QUIET");
  }

  bool triggerAlert =
      (temperature > TEMP_ALERT) ||
      soundDetected;

  if(triggerAlert)
  {
    alertActive = true;
    cradleServo.write(90);
  }
  else
  {
    alertActive = false;
    cradleServo.write(0);
  }

  delay(100);
}