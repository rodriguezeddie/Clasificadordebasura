# ♻️ Clasificador Inteligente de Residuos  
### Basado en IA FOMO (Edge Impulse) + ESP32-S3 + NXP MCXN947

Este proyecto implementa un sistema embebido capaz de **clasificar residuos en tiempo real** utilizando visión artificial y un modelo de Machine Learning desplegado en una **ESP32-S3 con cámara**.  
La información de clasificación se envía por **UART** hacia una **MCXN947**, la cual procesa los datos y los muestra en una **pantalla OLED 128×64**, incluyendo **íconos** y texto **en tipografía grande**, ideal para un prototipo de interfaz física.

---

## 🧠 1. Modelo de IA entrenado en Edge Impulse

El modelo fue entrenado utilizando la plataforma **Edge Impulse**, empleando la arquitectura:

### ✔ **FOMO — Fast Or Minimal Object Detection**

- Es un modelo optimizado para microcontroladores.
- Permite detección rápida con muy bajo consumo de memoria.
- Perfecto para la ESP32-S3 con cámara.

### ✔ Clases reconocidas:
1. **Metal**  
2. **Papel-Cartón**  
3. **Plástico**

Cada clase fue entrenada con imágenes recolectadas por el usuario, realizando:
- Recolección de dataset para cada categoría  
- Balanceo y limpieza de datos  
- Entrenamiento del modelo  
- Validación y pruebas con imágenes reales  
- Exportación del modelo en formato (*C++ Library / Arduino Library*)

El modelo FOMO genera salidas tipo:

B,<label>,<score>,<x>,<y>,<w>,<h>
Ejemplo:
B,plastico,0.87,10,20,30,40



---

## 📷 2. Captura y clasificación en la ESP32-S3

Se utilizó la tarjeta:

### ✔ **ESP32-S3 AI Camera (DFRobot DFR1154)**

Funciones realizadas en la ESP:
- Inicialización de cámara OV3660  
- Captura continua de imágenes a 96×96 / 160×160  
- Preprocesamiento de imagen  
- Evaluación mediante el modelo FOMO  
- Envío por **UART** de cada clasificación detectada  

Baud rate: **115200 8N1**

---

## 🔄 3. Comunicación con la MCXN947

Se utilizó **Flexcomm0 (LPUART0)** de la MCXN947:

| Señal      | MCXN947 (J8) | ESP32-S3 |
|------------|--------------|----------|
| RX         | P0_12        | TX       |
| TX         | P0_13        | RX       |
| GND        | GND          | GND      |

La MCXN947 recibe cada línea enviada por la ESP32-S3, valida el formato y la envía al módulo de interfaz gráfica.

---

## 🖥️ 4. Interfaz en OLED 128×64

La MCU MCXN947 procesa el label recibido y:

- Normaliza texto (`PAPEL CARTON`, `PLASTICO`, `METAL`)
- Selecciona un **ícono de 16×16** según la clase
- Muestra texto **en fuente 16×16 grande**, fácil de leer
- Imprime la probabilidad (`P=0.87`)
- Opcionalmente dibuja bounding box o coordenadas

Ejemplo visual:
[ICONO PLÁSTICO] PLASTICO
P=0.87

---

## 🧱 5. Hardware utilizado

- **ESP32-S3 AI Camera (DFRobot DFR1154)**
- **NXP MCXN947-EVK**
- **OLED SSD1306 128×64 I2C**
- Cables dupont  
- UART 115200, 3.3V

---

## 📡 6. Arquitectura general del sistema

  +---------------------------+
  |       Edge Impulse        |
  |  Entrenamiento (FOMO)     |
  +-------------+-------------+
                |
                v
  +---------------------------+
  |      ESP32-S3 + Cámara    |
  | - Captura de imagen       |
  | - Clasificación AI        |
  | - Envío UART (B,label..)  |
  +-------------+-------------+
                |
   UART 115200  |
                v
  +---------------------------+
  |       NXP MCXN947         |
  | - Recepción UART          |
  | - Parsing de datos        |
  | - Interfaz OLED 128x64    |
  | - Iconos + Texto 16x16    |
  +-------------+-------------+
                |
                v
  +---------------------------+
  |        Usuario final      |
  +---------------------------+


---

## 🧪 7. Resultados obtenidos

- Sistema funcional capaz de **clasificar residuos en tiempo real**
- Exactitud aproximada según dataset: **15–30% inicial**, ajustable con más entrenamiento
- Comunicación UART estable y sin pérdidas
- Interfaz visual clara con iconos e info ampliada
- Código portable para futuros proyectos de clasificación

---

## 📁 8. Archivos incluidos en este repositorio

- `esp32_cam_classifier/`  
  Código Arduino/ESP-IDF de la ESP32-S3 con modelo FOMO

- `mcxn947_oled_uart/`  
  Código MCU:
  - Lectura UART
  - Interfaz OLED
  - Iconos 16×16
  - Texto grande

- `README.md` (este archivo)

---

## 🚀 9. Mejoras futuras

- Añadir una **banda transportadora** automatizada
- Activar un **relé o servo** para separar residuos físicamente
- Enviar resultados a la nube vía **MQTT / WiFi / Thread**
- Entrenar un modelo **FOMO-Quantized** para mejorar velocidad
- Añadir **más clases** (vidrio, orgánico, etc.)

---

## ✔️ Conclusión

Este proyecto demuestra cómo combinar:

- **IA embebida (Edge Impulse)**  
- **Visión artificial en microcontroladores**  
- **Clasificación de objetos en tiempo real**  
- **Interfaz gráfica en sistemas de bajo consumo**

Para crear un prototipo funcional de **clasificador inteligente de residuos**, ideal para aplicaciones sostenibles, educativas y de automatización.

---


