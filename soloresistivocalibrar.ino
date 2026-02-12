#define LEVEL_PIN 34   // Pin del sensor resistivo

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=== CALIBRACION SENSOR RESISTIVO ===");
  Serial.println("Mueve el sensor de VACIO a LLENO");
  Serial.println("ADC:");
}

void loop() {
  int adcValue = analogRead(LEVEL_PIN);

  Serial.println(adcValue);

  delay(200); // lectura cada 200 ms
}
