/* =========================================================
   CONTROL PID DE NIVEL ESP32
   Mide SIEMPRE boya y ultrasonico
   LabVIEW selecciona sensor de control
   modoSensor = 0 -> Boya
   modoSensor = 1 -> Ultrasonico
   ========================================================= */

#define LEVEL_PIN 34

// Puente H
#define IN1 26
#define IN2 27
#define ENA 25

// Ultrasonico
#define TRIG_PIN 19
#define ECHO_PIN 18

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// Wifi network station credntials
#define WIFI_SSID "XTRIM_WAXSTUDIO"
#define WIFI_PASSWORD "WaxStudio"
// Telegram BOT Token (Get from Botfather)
#define BOT_TOKEN "8597425077:AAGyvH3zebJbFLX-mkqkzfvF6sdOKQCxwjA"

// Use @myidbot (IDBot) to find out the chat ID of an individual or a group
// Also note that you need to click "start" on a bot before it can
// message you
#define CHAT_ID "6640107197"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

/* ---------- BOYA ---------- */
const int SENSOR_VACIO = 555;   // ADC → 0 %
const int SENSOR_LLENO = 100 ;   // ADC → 100 %
const float OFFSET_VACIO = 0;

/* ---------- ULTRASONICO ---------- */
const float DIST_VACIO = 9.0;  // cm → 0 %
const float DIST_LLENO = 3.0;   // cm → 100 %

/* ---------- PID ---------- */
float Kp = 25;
float Ki = 12.5;
float Kd = 0.05;

float setpoint = 0.0;
float integral = 0;
float lastError = 0;

float nivel_boya = 0;
float nivel_ultra = 0;

/* ---------- Selector ---------- */
int modoSensor = 0;   // 0=boya, 1=ultrasonico
int telegram = 0;
int modo = 0;
int motor =0;
/* ---------- Límites ---------- */
const int PWM_MAX = 255;
const int PWM_MIN = 170;

const float ZONA_CERCANA = 3.0;
const float I_MIN = -60;
const float I_MAX = 180;

/* ---------- Ventana ---------- */
const unsigned long VENTANA_MS = 2000;
unsigned long lastTime = 0;

/* ========================================================= */

float leerNivelUltrasonico() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duracion == 0) return 0;

  float distancia = duracion * 0.0343 / 2.0;
  distancia = constrain(distancia, DIST_LLENO, DIST_VACIO);

  float nivel = (DIST_VACIO - distancia) * 100.0 /
                (DIST_VACIO - DIST_LLENO);

  return constrain(nivel, 0, 100);
}

/* ========================================================= */

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  // Solo llenado
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  ledcSetup(0, 5000, 8);
  ledcAttachPin(ENA, 0);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  lastTime = millis();

   // attempt to connect to Wifi network:
  Serial.print("Connecting to Wifi SSID ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT); // Add root certificate for api.telegram.org
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(500);
  }
  Serial.print("\nWiFi connected. IP address: ");
  Serial.println(WiFi.localIP());

  Serial.print("Retrieving time: ");
  configTime(0, 0, "pool.ntp.org"); // get UTC time via NTP
  time_t now = time(nullptr);
  while (now < 24 * 3600)
  {
    Serial.print(".");
    delay(100);
    now = time(nullptr);
  }
  Serial.println(now);

  bot.sendMessage(CHAT_ID, "Hola companeros estamos en linea", "");
  delay(3000);
  bot.sendMessage(CHAT_ID, "empezamos? ", "");
}

/* ========================================================= */

void loop() {

  /* ===== Lectura LabVIEW =====
     Formato: setpoint,modo\n
     Ejemplo: 60,0  |  60,1
  */
 if (Serial.available()) {
  setpoint   = Serial.parseFloat();
  modoSensor = Serial.parseInt();
  telegram   = Serial.parseInt();
  modo       = Serial.parseInt();
  motor      = Serial.parseInt();

  setpoint   = constrain(setpoint, 0, 100);
  modoSensor = constrain(modoSensor, 0, 1);
  telegram   = constrain(telegram, 0, 1);
  modo       = constrain(modo, 0, 1);
  motor      = constrain(motor, 0, 1);
}

 

  static int lastTelegram = -1;

static int telegram_prev = 0;

if (telegram == 1 && telegram_prev == 0) {
  // SOLO cuando se presiona el botón
  char msg[40];
  snprintf(msg, sizeof(msg), "Setpoint: %.1f %%", setpoint);
  bot.sendMessage(CHAT_ID, msg, "");
}

telegram_prev = telegram;

int pwmSalida = 0;

/* ================= MANUAL ================= */
  if (modo == 0) {
    integral = 0;
    lastError = 0;

    pwmSalida = (motor == 1) ? 255 : 0;
  }

  /* ================= AUTOMÁTICO ================= */
  else {

    int lectura = analogRead(LEVEL_PIN);
    lectura = constrain(lectura, SENSOR_LLENO, SENSOR_VACIO);

    float nivel_boya_crudo =
      (float)(SENSOR_VACIO - lectura) * 100.0 /
      (SENSOR_VACIO - SENSOR_LLENO);

     nivel_boya =
      (nivel_boya_crudo - OFFSET_VACIO) * 100.0 /
      (100.0 - OFFSET_VACIO);

    nivel_boya = constrain(nivel_boya, 0, 100);

     nivel_ultra = leerNivelUltrasonico();

    float nivel_control =
      (modoSensor == 0) ? nivel_boya : nivel_ultra;

    unsigned long now = millis();
    float dt = (now - lastTime) / 1000.0;
    lastTime = now;
    if (dt <= 0) dt = 0.01;

    float error = setpoint - nivel_control;

    if (abs(error) < ZONA_CERCANA) integral = 0;
    else integral += error * dt;

    integral = constrain(integral, I_MIN, I_MAX);

    float derivative = (error - lastError) / dt;
    lastError = error;

    float pid = Kp * error + Ki * integral + Kd * derivative;

    int pwmPID = constrain(pid, 0, PWM_MAX);
    if (pwmPID > 0 && pwmPID < PWM_MIN) pwmPID = PWM_MIN;

    unsigned long tVentana = millis() % VENTANA_MS;

    if (error > ZONA_CERCANA) pwmSalida = pwmPID;
    else if (error > 0) {
      float duty = error / ZONA_CERCANA;
      pwmSalida = (tVentana < duty * VENTANA_MS) ? PWM_MIN : 0;
    }
    else pwmSalida = 0;
  }

  ledcWrite(0, pwmSalida);



  /* ===== ENVÍO A LABVIEW ===== */
  Serial.print(nivel_boya,0);
  Serial.print(",");
  Serial.print(nivel_ultra,0);
  Serial.print(",");
  Serial.print(modoSensor);
  Serial.print(",");
  Serial.println(pwmSalida);

  delay(400);
}
