/**************************************************************************************************
 *
 * PROYECTO:    Robot seguidor de lneas negras
 *
 * DESCRIPCION: Este proyecto consiste en el desarrollo de un robot capaz de seguir una linea
 *              negra utilizando dos motores de corriente continua y dos sensores infrarrojos
 *              TCRT5000.
 *
 *              El sistema esta controlado por un arduino nano que recibe las lecturas de los
 *              sensores conectados a las entradas analogicas A6 y A7. A partir de esos valores
 *              el programa utiliza un algoritmo de tipo perceptron para decidir hacia donde
 *              va.
 *
 *              Para controlar los motores se utiliza un modulo L298N que permite regular su
 *              velocidad mediante señales PWM y cambiar el sentido de giro cuando es necesario.
 *
 *              Tambien cuenta con funciones para realizar pruebas calibrar los sensores y
 *              observar sus lecturas desde el monitor serial del arduino IDE.
 *
 * INSTITUCION: Universidad Nacional Arturo Jauretche (UNAJ)
 *
 * MATERIA:     Arquitectura y Organizacion de Computadoras
 *
 * PROFESOR:    Julian Marchueta
 *
 * AUTOR:       Walter Corach
 *
 * FECHA:       Octubre 2026
 *
 * VERSION:     0.5
 *
 **************************************************************************************************/


#include <EEPROM.h>

// ==================================================
// PINES DE SENSORES Y DRIVER
// ==================================================

// Sensores TCRT5000: salidas analogicas y digitales
const int sensorIzquierdoAnalog = A7;
const int sensorDerechoAnalog  = A6;
// La salida digital de los TCRT5000 estan conectados y sin usar por ahora
const int sensorIzquierdoDigital = 11;
const int sensorDerechoDigital = 12;


// Driver L298N
const int ENA = 9;
const int IN1 = 7;
const int IN2 = 8;

const int ENB = 3;
const int IN3 = 4;
const int IN4 = 5;

// ==================================================
// CONFIGURACION DE CONSTANTES
// ==================================================

const int VELOCIDAD_BASE = 85;

/*
BLANCO_IZQ, NEGRO_IZQ, BLANCO_DER y NEGRO_DER 
son valores que se carga a mano viendo que dio el motitor serie
con la opcion P (P de print)
*/

const int BLANCO_IZQ = 28;
const int NEGRO_IZQ  = 229;

const int BLANCO_DER = 60;
const int NEGRO_DER  = 427;

const byte IZQUIERDA = 0;
const byte AVANZAR   = 1;
const byte DERECHA   = 2;

/*
MAX_MUESTRAS
Es la cantidad de muestras maximas que tomo
lo dejo en 40 ya que con mas me daba problemas
*/
const int MAX_MUESTRAS = 40;
const int EPOCAS = 100;
const float TASA_APRENDIZAJE = 0.1;

const unsigned int FIRMA_EEPROM = 0xCA71;

// ==================================================
// DATOS DE ENTRENAMIENTO
// ==================================================

struct Muestra {
  float izquierda;
  float derecha;
  byte etiqueta;
};

Muestra muestras[MAX_MUESTRAS];
int cantidadMuestras = 0;

/*
Tres clases, cada una tiene dos pesos y un sesgo.
pesos[clase][0] = peso del sensor izquierdo
pesos[clase][1] = peso del sensor derecho
pesos[clase][2] = sesgo
*/
float pesos[3][3] = {0};

struct ModeloGuardado {
  unsigned int firma;
  float pesos[3][3];
};

bool modeloValido = false;
bool modoAutomatico = false;

// ==================================================
// MOTORES
// ==================================================

// El nombre ya lo dice todo no?
void avanzar(int velocidadIzq, int velocidadDer) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, velocidadIzq);
  analogWrite(ENB, velocidadDer);
}

void girarIzquierda(int velocidad) {
  // Se detiene el motor izquierdo.
  // El derecho impulsa el robot hacia adelante.
  analogWrite(ENA, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, velocidad);
}

void girarDerecha(int velocidad) {
  // Se detiene el motor derecho.
  // El izquierdo impulsa el robot hacia adelante.
  analogWrite(ENB, 0);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, velocidad);
}

// El nombre ya lo dice todo no?
void detener() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ==================================================
// LECTURA Y NORMALIZACION DE SENSORES
// ==================================================

// Acoto los valores recibidos
float limitar(float valor) {
  if (valor < 0.0) return 0.0;
  if (valor > 1.0) return 1.0;
  return valor;
}

// Ahora normalizo lectura
float normalizar(int lectura, int blanco, int negro) {
  return limitar(
    (float)(lectura - blanco) / (float)(negro - blanco)
  );
}

// Leo los valores analogicos y los normalizo entre 1 y 0
void leerSensores(float &izq, float &der) {
  int lecturaIzq = analogRead(sensorIzquierdoAnalog);
  int lecturaDer = analogRead(sensorDerechoAnalog);

  izq = normalizar(lecturaIzq, BLANCO_IZQ, NEGRO_IZQ);
  der = normalizar(lecturaDer, BLANCO_DER, NEGRO_DER);
}

// ==================================================
// PERCEPTRON: PREDICCION
// ==================================================

// Intenta predecir el funcionamiento del robot y devuelve 0 para Izq, 1 para Avance y 2 para Der
byte predecir(float izq, float der) {
  byte mejorClase = IZQUIERDA;
  float mejorPuntuacion =
    pesos[IZQUIERDA][0] * izq +
    pesos[IZQUIERDA][1] * der +
    pesos[IZQUIERDA][2];

  for (byte clase = AVANZAR; clase <= DERECHA; clase++) {
    float puntuacion =
      pesos[clase][0] * izq +
      pesos[clase][1] * der +
      pesos[clase][2];

    if (puntuacion > mejorPuntuacion) {
      mejorPuntuacion = puntuacion;
      mejorClase = clase;
    }
  }

  return mejorClase;
}

// Control del movimiento del roboto
void ejecutarAccion(byte accion) {
  if (accion == IZQUIERDA) {
    girarIzquierda(VELOCIDAD_BASE);
  } else if (accion == AVANZAR) {
    avanzar(VELOCIDAD_BASE, VELOCIDAD_BASE);
  } else {
    girarDerecha(VELOCIDAD_BASE);
  }
}

// ==================================================
// GUARDAR Y CARGAR EL MODELO EN EEPROM
// ==================================================

void guardarModelo() {
  ModeloGuardado guardado;
  guardado.firma = FIRMA_EEPROM;

  for (byte c = 0; c < 3; c++) {
    for (byte j = 0; j < 3; j++) {
      guardado.pesos[c][j] = pesos[c][j];
    }
  }

  EEPROM.put(0, guardado);
  Serial.println(F("Modelo guardado en memoria EEPROM."));
}

bool cargarModelo() {
  ModeloGuardado guardado;
  EEPROM.get(0, guardado);

  if (guardado.firma != FIRMA_EEPROM) {
    return false;
  }

  for (byte c = 0; c < 3; c++) {
    for (byte j = 0; j < 3; j++) {
      pesos[c][j] = guardado.pesos[c][j];
    }
  }

  return true;
}

// ==================================================
// CAPTURAR EJEMPLOS
// ==================================================

void capturarMuestra(byte etiqueta) {
  detener();
  modoAutomatico = false;

  if (cantidadMuestras >= MAX_MUESTRAS) {
    Serial.println(F("Memoria de ejemplos llena."));
    Serial.println(F("Reiniciar para comenzar otra recopilacion de datos."));
    return;
  }

  // Doy un tiempo de respiro para estabilizar la lectura de los sensores y que no mida cualquier fruta
  delay(100);

  float izq, der;
  leerSensores(izq, der);

  muestras[cantidadMuestras].izquierda = izq;
  muestras[cantidadMuestras].derecha = der;
  muestras[cantidadMuestras].etiqueta = etiqueta;

  cantidadMuestras++;

  Serial.print(F("Ejemplo guardado: "));
  if (etiqueta == IZQUIERDA) Serial.print(F("I"));
  if (etiqueta == AVANZAR)   Serial.print(F("A"));
  if (etiqueta == DERECHA)   Serial.print(F("D"));

  Serial.print(F(" | Sensor izq: "));
  Serial.print(izq, 3);
  Serial.print(F(" | Sensor der: "));
  Serial.println(der, 3);

  Serial.print(F("Total de ejemplos: "));
  Serial.println(cantidadMuestras);
}

// ==================================================
// ENTRENAMIENTO DEL PERCEPTRON
// ==================================================

void entrenar() {
  detener();
  modoAutomatico = false;

  if (cantidadMuestras < 3) {
    Serial.println(F("Faltan ejemplos. Captura varias muestras primero."));
    return;
  }

  // Verifica que haya al menos un ejemplo de cada clase
  bool hayClase[3] = {false, false, false};

  for (int i = 0; i < cantidadMuestras; i++) {
    hayClase[muestras[i].etiqueta] = true;
  }

  if (!hayClase[IZQUIERDA] ||
      !hayClase[AVANZAR] ||
      !hayClase[DERECHA]) {
    Serial.println(F("Necesitas ejemplos de Izquierda, Avance y Derecha."));
    return;
  }

  // Reiniciar los pesos antes de volver a entrenar
  for (byte c = 0; c < 3; c++) {
    for (byte j = 0; j < 3; j++) {
      pesos[c][j] = 0.0;
    }
  }

  int errores = 0;

  for (int epoca = 0; epoca < EPOCAS; epoca++) {
    errores = 0;

    for (int i = 0; i < cantidadMuestras; i++) {
      float izq = muestras[i].izquierda;
      float der = muestras[i].derecha;
      byte correcta = muestras[i].etiqueta;

      byte predicha = predecir(izq, der);

      if (predicha != correcta) {
        errores++;

        // Ajusto los pesos de la respuesta correcta
        pesos[correcta][0] += TASA_APRENDIZAJE * izq;
        pesos[correcta][1] += TASA_APRENDIZAJE * der;
        pesos[correcta][2] += TASA_APRENDIZAJE;

        // Penalizar la clase que se equivoco
        pesos[predicha][0] -= TASA_APRENDIZAJE * izq;
        pesos[predicha][1] -= TASA_APRENDIZAJE * der;
        pesos[predicha][2] -= TASA_APRENDIZAJE;
      }
    }

    if (errores == 0) {
      break;
    }
  }

  int aciertos = 0;

  for (int i = 0; i < cantidadMuestras; i++) {
    byte predicha = predecir(
      muestras[i].izquierda,
      muestras[i].derecha
    );

    if (predicha == muestras[i].etiqueta) {
      aciertos++;
    }
  }

  float porcentaje = 100.0 * aciertos / cantidadMuestras;

  modeloValido = true;
  guardarModelo();

  Serial.println(F("Entrenamiento terminado."));
  Serial.print(F("Aciertos sobre ejemplos guardados: "));
  Serial.print(porcentaje, 1);
  Serial.println(F("%"));

  Serial.println(F("Usa P para ver los pesos y G para iniciar."));
  Serial.println(F("OJO: El porcentaje no garantiza el rendimiento en pista."));
}

// ==================================================
// INFORMACION Y DIAGNOSTICO
// ==================================================

void imprimirEstado() {
  detener();

  int rawIzq = analogRead(sensorIzquierdoAnalog);
  int rawDer = analogRead(sensorDerechoAnalog);

  float izq = normalizar(rawIzq, BLANCO_IZQ, NEGRO_IZQ);
  float der = normalizar(rawDer, BLANCO_DER, NEGRO_DER);

  Serial.println(F("\n--- Estado del robotto y los sensores ---"));

  Serial.print(F("Lectura cruda izquierda: "));
  Serial.println(rawIzq);

  Serial.print(F("Lectura cruda derecha: "));
  Serial.println(rawDer);

  Serial.print(F("Normalizado izquierda: "));
  Serial.println(izq, 3);

  Serial.print(F("Normalizado derecha: "));
  Serial.println(der, 3);

  Serial.print(F("Ejemplos en RAM: "));
  Serial.println(cantidadMuestras);

  Serial.print(F("Modelo disponible: "));
  Serial.println(modeloValido ? F("SI") : F("NO"));

  Serial.println(F("Pesos [sensor izq, sensor der, sesgo]:"));

  for (byte c = 0; c < 3; c++) {
    Serial.print(F("Clase "));
    if (c == IZQUIERDA) Serial.print(F("I: "));
    if (c == AVANZAR)   Serial.print(F("A: "));
    if (c == DERECHA)   Serial.print(F("D: "));

    Serial.print(pesos[c][0], 4);
    Serial.print(F(", "));
    Serial.print(pesos[c][1], 4);
    Serial.print(F(", "));
    Serial.println(pesos[c][2], 4);
  }
}

// ==================================================
// COMANDOS DEL PUERTO SERIAL
// ==================================================

void procesarComando(char comando) {
  if (comando >= 'a' && comando <= 'z') {
    comando = comando - 'a' + 'A';
  }

  switch (comando) {
    case 'I':
      capturarMuestra(IZQUIERDA);
      break;

    case 'A':
      capturarMuestra(AVANZAR);
      break;

    case 'D':
      capturarMuestra(DERECHA);
      break;

    case 'T':
      entrenar();
      break;

    case 'P':
      imprimirEstado();
      break;

    case 'G':
      detener();

      if (modeloValido) {
        modoAutomatico = true;
        Serial.println(F("Modo autonomo ACTIVADO."));
        Serial.println(F("OJOTA."));
      } else {
        Serial.println(F("No hay modelos. Capture ejemplos, entrene y termine con T."));
      }
      break;

    case 'X':
      detener();
      modoAutomatico = false;
      Serial.println(F("Robot detenido. Modo de entrenamiento."));
      break;

    case 'V': {
      float izq, der;
      leerSensores(izq, der);

      Serial.print(F("Izq="));
      Serial.print(izq, 3);
      Serial.print(F(" Der="));
      Serial.println(der, 3);
      break;
    }

    default:
      // Ignorar espacios y finales de linea del monitor serial
      break;
  }
}

// ==================================================
// SETUP
// ==================================================

void setup() {
  pinMode(sensorIzquierdoDigital, INPUT);
  pinMode(sensorDerechoDigital, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  detener();

  Serial.begin(9600);

  modeloValido = cargarModelo();

  Serial.println(F("\n=== Comandos y configuracion ==="));
  Serial.println(F("I = Guardar ejemplo izquierdo"));
  Serial.println(F("A = Guardar ejemplo avance"));
  Serial.println(F("D = Guardar ejemplo derecho"));
  Serial.println(F("T = Entrenar y guardar modelo"));
  Serial.println(F("P = Imprimir lecturas y pesos"));
  Serial.println(F("V = Mostrar sensores normalizados"));
  Serial.println(F("G = Iniciar modo autonomo"));
  Serial.println(F("X = Detener y volver a entrenamiento"));

  if (modeloValido) {
    // Pequeña correccion para el robot arranque una vez que tenga un modelo cargado y sin la necesidad del cable USB
    modoAutomatico = false;
    Serial.println(F("Modelo anterior cargado desde EEPROM."));
    Serial.println(F("El robot permanece detenido hasta recibir G."));
  } else {
    Serial.println(F("No hay modelo guardado. Empieza a capturar ejemplos."));
  }
}

// ==================================================
// LOOP PRINCIPAL
// ==================================================

void loop() {
  while (Serial.available() > 0) {
    char comando = Serial.read();

    if (comando != '\n' && comando != '\r' && comando != ' ') {
      procesarComando(comando);
    }
  }

  if (modoAutomatico && modeloValido) {
    float izq, der;
    leerSensores(izq, der);

    // Variable estatica para recordar cuando comenzo a leer negro continuo
    static unsigned long tiempoNegroInicio = 0;
    static bool detectandoMeta = false;

    // Si ambos sensores leen negro
    if (izq > 0.85 && der > 0.85) {
      if (!detectandoMeta) {
        // Registro el momento exacto en que empezo
        tiempoNegroInicio = millis();
        detectandoMeta = true;
      } else {
        // Si lleva mas de 100 milisegundos continuos en negro es la meta
        if (millis() - tiempoNegroInicio > 100) {
          detener();
          modoAutomatico = false;
          Serial.println(F("Meta alcanzada. Robot detenido automaticamente."));
          return;
        }
      }
    } else {
      // Si los sensores vuelven a ver blanco, se reinicia el contador
      detectandoMeta = false;
    }

    // Deteccion de encrucijadas
    if (izq > 0.80 && der > 0.80) {
      avanzar(VELOCIDAD_BASE, VELOCIDAD_BASE);
      return;
    }

    byte accion = predecir(izq, der);
    ejecutarAccion(accion);
  }
}


// https://www.youtube.com/watch?v=ARnBgW5XgSo
// Final del camino. :D
