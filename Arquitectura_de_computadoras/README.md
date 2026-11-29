# 🤖 Robot Seguidor de Línea con Arduino Nano y Perceptrón

Proyecto académico desarrollado para la materia **Arquitectura y Organización de Computadoras** de la Universidad Nacional Arturo Jauretche (UNAJ).

El objetivo es construir un robot autónomo capaz de seguir una línea negra utilizando dos sensores infrarrojos y un algoritmo de aprendizaje supervisado (Perceptrón).

## 📸 El proyecto

![https://github.com/due204/Facultad/blob/main/Arquitectura_de_computadoras/Final_R.png](https://github.com/due204/Facultad/blob/main/Arquitectura_de_computadoras/Final_R.png)

Robot móvil con tracción diferencial, capaz de interpretar las lecturas de sus sensores y decidir entre tres acciones: girar a la izquierda, avanzar o girar a la derecha.

## 🛠️ Componentes utilizados

| Componente | Función |
|---|---|
| Arduino Nano | Unidad de control |
| 2 × TCRT5000 | Detección de línea |
| L298N | Control de motores (Puente H) |
| Chasis Smart Car | Estructura y tracción |
| 2 × Motores DC | Movimiento |
| 2 × Baterías 18650 | Alimentación |

## ⚙️ Conexiones

### Sensores TCRT5000

| Sensor | Pin Arduino |
|---|---|
| Izquierdo (AO) | A7 |
| Derecho (AO) | A6 |

Las salidas digitales de los sensores están conectadas a los pines 11 y 12, pero actualmente no se utilizan en el programa.

### Driver L298N

| Pin L298N | Pin Arduino Nano |
|---|---|
| ENA | D9 (PWM) |
| IN1 | D7 |
| IN2 | D8 |
| ENB | D3 (PWM) |
| IN3 | D4 |
| IN4 | D5 |

## 🧠 ¿Cómo funciona?

El sistema utiliza un **Perceptrón multiclase** implementado en C++.

Las lecturas analógicas de ambos sensores se normalizan entre 0.0 y 1.0 para facilitar su procesamiento.

El modelo trabaja con tres clases:

- **I — Izquierda:** corrige la trayectoria hacia la izquierda.
- **A — Avanzar:** mantiene el movimiento hacia adelante.
- **D — Derecha:** corrige la trayectoria hacia la derecha.

Durante el entrenamiento se recopilan ejemplos, se ajustan los pesos del modelo y se utiliza una tasa de aprendizaje de 0.1 durante un máximo de 100 épocas.

Una vez entrenado, el modelo se almacena en la memoria EEPROM del Arduino Nano para conservar los pesos incluso después de desconectar la alimentación.

## 🎮 Comandos disponibles

La comunicación se realiza mediante el Monitor Serie del Arduino IDE, a una velocidad de **9600 baudios**.

| Comando | Función |
|---|---|
| `I` | Capturar ejemplo de giro izquierdo |
| `A` | Capturar ejemplo de avance |
| `D` | Capturar ejemplo de giro derecho |
| `T` | Entrenar el Perceptrón y guardar el modelo |
| `G` | Activar el modo autónomo |
| `X` | Detener el robot |
| `P` | Mostrar lecturas, estado y pesos |
| `V` | Consultar lecturas normalizadas de los sensores |

## 🚀 Puesta en marcha

1. Conectar el Arduino Nano a la computadora.
2. Abrir el archivo `seguidor_de_lineas.ino` utilizando Arduino IDE.
3. Seleccionar la placa Arduino Nano y el puerto correspondiente.
4. Cargar el programa.
5. Abrir el Monitor Serie a 9600 baudios.

### Calibración

Antes de entrenar el modelo es necesario calibrar los sensores.

Se deben obtener las lecturas sobre una superficie blanca y sobre la línea negra, y actualizar las siguientes constantes del código:

```cpp
const int BLANCO_IZQ = 28;
const int NEGRO_IZQ  = 229;

const int BLANCO_DER = 60;
const int NEGRO_DER  = 427;
```

Los valores mostrados son los utilizados en la configuración actual del proyecto.

### Entrenamiento

![https://github.com/due204/Facultad/blob/main/Arquitectura_de_computadoras/Entrenado_perceptron.png](https://github.com/due204/Facultad/blob/main/Arquitectura_de_computadoras/Entrenado_perceptron.png)

Con el robot conectado, se deben colocar los sensores en distintas posiciones representativas del recorrido y capturar ejemplos mediante los comandos:

- `I`: posiciones donde debe girar a la izquierda.
- `A`: posiciones donde debe avanzar.
- `D`: posiciones donde debe girar a la derecha.

El programa permite almacenar hasta 40 ejemplos en RAM y necesita contar con al menos un ejemplo de cada clase.

Una vez recopiladas las muestras, enviar `T` para iniciar el entrenamiento.

Finalmente, utilizar `G` para activar el modo autónomo.

**Importante:** después de reiniciar el Arduino, el modelo se recupera desde la EEPROM, pero el robot permanece detenido hasta recibir el comando `G`.

## 🏁 Intersecciones y detección de meta

Se incorporó un mecanismo temporal para diferenciar las intersecciones del circuito de la zona de llegada.

- Si ambos sensores detectan negro, el robot continúa avanzando.
- Si la detección simultánea supera los 100 ms, se interpreta como llegada a la meta y se detienen los motores.

Estos valores pueden necesitar ajustes dependiendo de la velocidad del robot y las dimensiones del circuito.

## 📚 Tecnologías y conceptos aplicados

- Arduino Nano (ATmega328P).
- Programación en C++.
- Electrónica digital y analógica.
- Sensores infrarrojos.
- Modulación PWM.
- Control de motores mediante puente H.
- Aprendizaje supervisado.
- Algoritmo Perceptrón.
- Memoria EEPROM.
- Comunicación serie.

## 🎯 Objetivo académico

Aplicar los conocimientos adquiridos en la materia mediante la construcción de un sistema electrónico funcional, integrando hardware, software y conceptos básicos de inteligencia artificial.

## 👨‍💻

Universidad Nacional Arturo Jauretche (UNAJ)

Materia: Arquitectura y Organización de Computadoras.

## 📄 Licencia

GPLv3. Proyecto académico y experimental. El código fuente se encuentra disponible para consulta, estudio y aprendizaje.
