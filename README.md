# AireUni 🌬️

**Estación de monitoreo y alerta de calidad del aire interior basada en ESP32 con arquitectura Edge-AIoT.**

AireUni es un dispositivo embebido autónomo, de bajo costo y fácil despliegue, capaz de adquirir en tiempo real variables ambientales (gases, temperatura y humedad), procesarlas localmente mediante un algoritmo de clasificación con lógica adaptativa, y emitir señales visuales y sonoras intuitivas que indican cuándo ventilar un espacio.

---

## 📋 Características principales

- **Monitoreo en tiempo real** de calidad del aire (MQ-135), temperatura y humedad (DHT22).
- **Procesamiento en el borde (Edge)**: filtrado de ruido por promedio móvil y compensación dinámica.
- **Lógica adaptativa AIoT**: calibración automática de línea base y compensación térmica/higrométrica.
- **Interfaz visual** en pantalla TFT a color de 2.8".
- **Semáforo LED** (verde / amarillo / rojo) y zumbador para alertas inmediatas.
- **Arquitectura preparada** para futura sinergia cloud-edge y modelos TinyML.

---

## 🔧 Hardware utilizado

| Componente | Función |
|---|---|
| ESP32 DevKit (WROOM-32) | Microcontrolador con WiFi/BT y procesamiento en el borde |
| Sensor MQ-135 | Detección de gases y contaminantes del aire |
| Sensor DHT22 | Temperatura y humedad ambiental |
| Pantalla TFT ILI9341 2.8" | Visualización de datos en tiempo real |
| LEDs (verde, amarillo, rojo) | Indicador tipo semáforo |
| Zumbador activo | Alerta sonora |
| Divisor de voltaje (10kΩ + 20kΩ) | Acondicionamiento de señal del MQ-135 a 0–3.3V |

---

## 🔌 Conexiones (Pinout)

| Componente | Pin ESP32 |
|---|---|
| TFT CS | GPIO 15 |
| TFT DC | GPIO 2 |
| TFT RESET | GPIO 4 |
| TFT MOSI | GPIO 23 |
| TFT SCK | GPIO 18 |
| TFT MISO | GPIO 19 |
| TFT VCC / LED | 3.3V |
| DHT22 DATA | GPIO 5 |
| MQ-135 AO (vía divisor) | GPIO 32 |
| LED Verde | GPIO 26 |
| LED Amarillo | GPIO 27 |
| LED Rojo | GPIO 14 |
| Zumbador | GPIO 25 |

---

## ⚙️ Guía de compilación

### Requisitos
- [Arduino IDE](https://www.arduino.cc/en/software) (o PlatformIO)
- Soporte para placas ESP32 instalado (vía Boards Manager)

### Librerías necesarias
Instalar desde el Library Manager de Arduino IDE:
- `Adafruit GFX Library`
- `Adafruit ILI9341`
- `DHT sensor library` (by Adafruit)
- `Adafruit Unified Sensor`

### Pasos
1. Clonar o descargar este repositorio.
2. Abrir `AireUni.ino` en Arduino IDE.
3. Seleccionar la placa **ESP32 Dev Module** en `Tools → Board`.
4. Seleccionar el puerto correcto en `Tools → Port`.
5. Compilar y subir (botón →).

---

## 🧠 Algoritmo de decisión

El sistema clasifica la calidad del aire en tres niveles mediante umbrales dinámicos:

| Estado | Índice | Acción |
|---|---|---|
| 🟢 BUENO | < 1000 | Aire en buen estado |
| 🟡 REGULAR | 1000 – 2500 | Considerar ventilación |
| 🔴 MALO | > 2500 | Ventilar inmediatamente |

El valor del MQ-135 se procesa con:
1. **Promedio móvil** (ventana de 10 lecturas) para filtrar ruido.
2. **Calibración de línea base** automática al arranque.
3. **Compensación térmica e higrométrica** para adaptarse a condiciones ambientales variables.

---

## 🗺️ Hoja de ruta AIoT

- [x] Adquisición y procesamiento de señal en el borde
- [x] Lógica adaptativa con compensación dinámica
- [ ] Registro histórico en tarjeta SD
- [ ] Conectividad WiFi para dashboard remoto
- [ ] Modelo TinyML para predicción de ventilación

---

## 👤 Autor

Proyecto académico — Ingeniería en Computación, UAEMex.

## 📄 Licencia

MIT License — uso libre con atribución.
