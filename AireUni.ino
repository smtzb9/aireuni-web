/*
 * ============================================================
 *  AireUni - Estacion de monitoreo de calidad del aire interior
 *  ESP32 + MQ-135 + DHT22 + Pantalla TFT ILI9341
 *  Arquitectura Edge-AIoT
 *  Proyecto academico - Ingenieria en Computacion, UAEMex
 * ============================================================
 */

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <DHT.h>

// ---------------- Pantalla TFT ----------------
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST   4
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

// ---------------- Sensor DHT22 ----------------
#define DHTPIN 5
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ---------------- Sensor MQ-135 ----------------
#define MQ_PIN 32

// ---------------- LEDs y zumbador ----------------
#define LED_VERDE    26
#define LED_AMARILLO 27
#define LED_ROJO     14
#define BUZZER       25

// ---------------- Umbrales de clasificacion ----------------
#define UMBRAL_BUENO   1000
#define UMBRAL_REGULAR 2500

// ---------------- Buffer para promedio movil ----------------
#define BUFFER 10
int lecturas[BUFFER];
int indexBuf = 0;

// Linea base calibrada al arranque
int lineaBase = 0;

// ---------------- Colores (formato RGB565) ----------------
#define NEGRO      0x0000
#define VERDE_N    0x07E0
#define ROJO_N     0xF800
#define AMARILLO_N 0xFFE0
#define CYAN_N     0x07FF
#define GRIS       0x4208
#define BLANCO     0xFFFF
#define VERDE_OSC  0x0320
#define ROJO_OSC   0x6000
#define AMAR_OSC   0x6320

// ============================================================
//  PROCESAMIENTO DE SENAL
// ============================================================

// Promedio movil: filtra el ruido de las lecturas del sensor
int promedioMovil(int nueva) {
  lecturas[indexBuf] = nueva;
  indexBuf = (indexBuf + 1) % BUFFER;
  long suma = 0;
  for (int i = 0; i < BUFFER; i++) suma += lecturas[i];
  return suma / BUFFER;
}

// Compensacion termica e higrometrica (logica adaptativa AIoT)
// Ajusta la lectura del MQ-135 segun la temperatura y humedad,
// ya que estos factores afectan la sensibilidad del sensor.
int compensar(int mq, float temp, float hum) {
  float factorTemp = 1.0 + (temp - 25.0) * 0.02;   // referencia 25 C
  float factorHum  = 1.0 + (hum - 50.0) * 0.01;    // referencia 50 %
  int compensado = (int)(mq / (factorTemp * factorHum));
  return compensado;
}

// ============================================================
//  INTERFAZ GRAFICA
// ============================================================

void dibujarUI(float temp, float hum, int mq) {
  tft.fillScreen(NEGRO);

  // Titulo
  tft.setTextColor(CYAN_N);
  tft.setTextSize(2);
  tft.setCursor(70, 8);
  tft.print("AIREUNI");

  tft.drawFastHLine(0, 30, 320, GRIS);

  // Temperatura
  tft.setTextColor(GRIS);
  tft.setTextSize(1);
  tft.setCursor(10, 40);
  tft.print("TEMPERATURA");
  tft.setTextColor(0xFB6C);
  tft.setTextSize(2);
  tft.setCursor(10, 52);
  tft.print(temp, 1);
  tft.print(" C");

  // Humedad
  tft.setTextColor(GRIS);
  tft.setTextSize(1);
  tft.setCursor(170, 40);
  tft.print("HUMEDAD");
  tft.setTextColor(CYAN_N);
  tft.setTextSize(2);
  tft.setCursor(170, 52);
  tft.print(hum, 1);
  tft.print(" %");

  tft.drawFastHLine(0, 78, 320, GRIS);

  // Indice de calidad del aire
  tft.setTextColor(GRIS);
  tft.setTextSize(1);
  tft.setCursor(10, 86);
  tft.print("CALIDAD DEL AIRE (indice)");
  tft.setTextColor(AMARILLO_N);
  tft.setTextSize(2);
  tft.setCursor(10, 98);
  tft.print(mq);

  // Barra de progreso
  int barWidth = map(constrain(mq, 0, 4095), 0, 4095, 0, 300);
  uint16_t barColor = mq < UMBRAL_BUENO ? VERDE_N : (mq < UMBRAL_REGULAR ? AMARILLO_N : ROJO_N);
  tft.fillRoundRect(10, 120, 300, 10, 3, GRIS);
  tft.fillRoundRect(10, 120, barWidth, 10, 3, barColor);

  tft.drawFastHLine(0, 138, 320, GRIS);

  // Estado y mensaje
  String estado;
  uint16_t colorEstado, colorFondo;
  String mensaje;

  if (mq < UMBRAL_BUENO) {
    estado = "  BUENO";
    colorEstado = VERDE_N;
    colorFondo  = VERDE_OSC;
    mensaje = "Aire en buen estado :)";
  } else if (mq < UMBRAL_REGULAR) {
    estado = " REGULAR";
    colorEstado = AMARILLO_N;
    colorFondo  = AMAR_OSC;
    mensaje = "Considera ventilar";
  } else {
    estado = "   MALO";
    colorEstado = ROJO_N;
    colorFondo  = ROJO_OSC;
    mensaje = "Ventila INMEDIATAMENTE";
  }

  tft.fillRoundRect(10, 145, 300, 40, 5, colorFondo);
  tft.drawRoundRect(10, 145, 300, 40, 5, colorEstado);
  tft.setTextColor(colorEstado);
  tft.setTextSize(3);
  tft.setCursor(20, 154);
  tft.print(estado);

  tft.setTextColor(GRIS);
  tft.setTextSize(1);
  tft.setCursor(10, 200);
  tft.print(mensaje);

  tft.setTextColor(0x2945);
  tft.setCursor(280, 225);
  tft.print("v1.0");
}

// ============================================================
//  SEMAFORO LED Y ALERTA SONORA
// ============================================================

void actualizarLEDs(int mq) {
  bool bueno   = mq < UMBRAL_BUENO;
  bool regular = mq >= UMBRAL_BUENO && mq < UMBRAL_REGULAR;
  bool malo    = mq >= UMBRAL_REGULAR;

  digitalWrite(LED_VERDE,    bueno   ? HIGH : LOW);
  digitalWrite(LED_AMARILLO, regular ? HIGH : LOW);
  digitalWrite(LED_ROJO,     malo    ? HIGH : LOW);

  // Alerta sonora solo en estado MALO
  if (malo) {
    digitalWrite(BUZZER, HIGH); delay(150);
    digitalWrite(BUZZER, LOW);  delay(150);
    digitalWrite(BUZZER, HIGH); delay(150);
    digitalWrite(BUZZER, LOW);
  }
}

// ============================================================
//  CONFIGURACION INICIAL
// ============================================================

void setup() {
  Serial.begin(115200);

  pinMode(LED_VERDE,    OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO,     OUTPUT);
  pinMode(BUZZER,       OUTPUT);

  dht.begin();

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(NEGRO);

  // Pantalla de arranque
  tft.setTextColor(CYAN_N);
  tft.setTextSize(3);
  tft.setCursor(55, 90);
  tft.print("AIREUNI");
  tft.setTextColor(GRIS);
  tft.setTextSize(1);
  tft.setCursor(80, 130);
  tft.print("Calibrando linea base...");

  // Calibracion de linea base (promedio de 50 lecturas del aire limpio)
  long suma = 0;
  for (int i = 0; i < 50; i++) {
    suma += analogRead(MQ_PIN);
    delay(50);
  }
  lineaBase = suma / 50;
  Serial.print("Linea base calibrada: ");
  Serial.println(lineaBase);

  delay(1000);
  for (int i = 0; i < BUFFER; i++) lecturas[i] = 0;
}

// ============================================================
//  BUCLE PRINCIPAL
// ============================================================

void loop() {
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  int mqRaw  = analogRead(MQ_PIN);
  int mqProm = promedioMovil(mqRaw);
  int mqComp = compensar(mqProm, temp, hum);   // logica adaptativa AIoT

  if (!isnan(temp) && !isnan(hum)) {
    dibujarUI(temp, hum, mqComp);
    actualizarLEDs(mqComp);
    Serial.printf("Temp: %.1f | Hum: %.1f | MQ_raw: %d | MQ_comp: %d | Base: %d\n",
                  temp, hum, mqProm, mqComp, lineaBase);
  }

  delay(2000);
}
