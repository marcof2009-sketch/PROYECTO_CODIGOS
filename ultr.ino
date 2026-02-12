#define TRIG 19
#define ECHO 18

long duracion;
float distancia;

void setup() {
  Serial.begin(115200);
  
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
}

void loop() {
  // Asegurarse que TRIG esté en LOW
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  // Pulso de 10 microsegundos
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // Leer tiempo del ECHO
  duracion = pulseIn(ECHO, HIGH, 30000); // timeout 30ms

  // Calcular distancia en cm
  distancia = duracion * 0.0343 / 2;

  if (duracion == 0) {
    Serial.println("Sin lectura");
  } else {
    Serial.print("Distancia: ");
    Serial.print(distancia);
    Serial.println(" cm");
  }

  delay(500);
}
