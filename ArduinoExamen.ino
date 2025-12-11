#include <Stepper.h>  //libreria necesaria para controlar el motor paso a paso

#define PROXIMIDAD_PIN 2
#define PIEZO_PIN A1
#define LM35_PIN A0

//onfiguración del motor paso a paso
//Indica cuántos pasos necesita el motor para girar una vuelta completa (2038 pasos del motor)
const int pasosPorRevolucion = 2038;
Stepper miMotor(pasosPorRevolucion, 8, 10, 9, 11);  //Se crea el objeto miMotor, que permitirá moverlo con comandos como step()

int obstaculo = HIGH;
int obstaculoAnterior = HIGH;

float temperatura = 0;  //guarda la temperatura actual del LM35.

int umbralPiezo = 120;  //Es el nivel mínimo que debe detectar el sensor piezoeléctrico para considerar que ocurrió un golpe real

bool motorActivo = false;  //indica si el motor está encendido.
bool emergencia = false;   //indica si el sistema está en modo emergencia (por un golpe)

//Define la temperatura mínima para que el ventilador encienda.
const float TEMPERATURA_UMBRAL = 28.0;

// Controla cada cuánto tiempo se leen los sensores
unsigned long tiempoAnterior = 0;
const unsigned long INTERVALO_LECTURA = 100;  //Evita leer demasiado rápido y saturar el Arduino

// CONTROL DE GOLPES
// variable booleana, Indica si ya se detectó un golpe reciente
//Sirve para evitar que el mismo golpe active varias veces el modo emergencia
//Funciona como un filtro contra falsos repetidos
bool golpeDetectado = false;

//Guarda el tiempo en milisegundos en que ocurrió el último golpe
//Se usa para evitar detectar golpes demasiado seguidos
unsigned long ultimoGolpe = 0;

//Configura el sensor IR como entrada
//Inicia el monitor serial para mostrar mensajes en la computadora
//Ajusta la velocidad del motor paso a paso
void setup() {
  pinMode(PROXIMIDAD_PIN, INPUT_PULLUP);
  Serial.begin(9600);
  miMotor.setSpeed(3);  // Velocidad un poquito mayor para que no se trabe

  Serial.println("SVI");  //SISTEMA DE VENTILACION INICIADO
}

//Es el “ciclo principal” del programa
void loop() {
  //devuelve los milisegundos desde que se enciende el arduino
  if (millis() - tiempoAnterior >= INTERVALO_LECTURA) {

    tiempoAnterior = millis();  //Actualiza el tiempo de referencia para la siguiente lectura

    leerSensores();      //Llama a la función que lee todos los sensores (IR, piezo y temperatura)
    controlarSistema();  //Llama a la función que decide si el motor se enciende o apaga según los sensores
    manejarMotor();      //Llama a la función que realmente mueve el motor si está activo y es seguro hacerlo
  }
}

//Esta función lee todos los sensores y actualiza variables como obstaculo, temperatura y emergencia
void leerSensores() {

  //Lee el valor del sensor IR
  //LOW → hay un objeto cercaf
  //HIGH → no hay objeto
  int lecturaIR = digitalRead(PROXIMIDAD_PIN);

  // Anti-rebote del IR
  //Si el valor cambió respecto a la última lectura, espera 20 ms y lee otra vez para evitar lecturas falsas
  if (lecturaIR != obstaculoAnterior) {
    delay(20);
    lecturaIR = digitalRead(PROXIMIDAD_PIN);
  }

  //Actualiza la variable global obstaculo con el valor actual del sensor IR
  obstaculo = lecturaIR;

  //Comprueba si hubo un cambio de estado en el sensor IR (llegO o se retirO un objeto)
  if (obstaculo != obstaculoAnterior) {

    //Si detecta un obstaculo:
    //Muestra mensaje en Serial
    //Apaga motor por seguridad
    if (obstaculo == LOW) {
      Serial.println("ODC");  // OBSTaCULO DETECTADO CERCA

      if (motorActivo) {
        Serial.println("MDS");  //MOTOR DETENIDO POR SEGURIDAD (OBSTACULO)
        detenerMotor();
      }

      //Si el obstaculo se retira:
      //Muestra mensaje y reactiva el motor solo si no hay emergencia y la temperatura es alta
    } else {
      Serial.println("OR");  // OBSTaACULO RETIRADO

      if (!emergencia && temperatura > TEMPERATURA_UMBRAL) {
        Serial.println("MR");  //  MOTOR REACTIVADO
        activarMotor();
      }
    }

    obstaculoAnterior = obstaculo;  //Guarda el valor actual para compararlo en la siguiente lectura
  }

  // convierte la lectura analógica del LM35 en grados Celsius
  int lecturaTemp = analogRead(LM35_PIN);
  temperatura = (5.0 * lecturaTemp * 100.0) / 1024.0;

  // piezo
  int valorPiezo = analogRead(PIEZO_PIN);

  // Solo se activa si el golpe es suficientemente fuerte
  // Evita repetir el mismo golpe varias veces
  // Asegura 300 ms entre golpes
  if (valorPiezo > umbralPiezo && !golpeDetectado && millis() - ultimoGolpe > 300) {
    golpeDetectado = true;
    ultimoGolpe = millis();
    Serial.println("GDP");   // GOLPE DETECTADO

  } 
  else if (valorPiezo < umbralPiezo - 20) {

    if (golpeDetectado) {
      Serial.println("GNDP");  
    }
    golpeDetectado = false;
  }

  
}

//CONTROL AUTOMATICO DEL SISTEMA
//Si hay emergencia → no hace nada
//Si hay obstaculo → no hace nada
//Si la temperatura supera el umbral → motor se enciende
//Si la temperatura esta normal → motor se apaga
void controlarSistema() {

  if (emergencia) return;
  if (obstaculo == LOW) return;

  if (temperatura > TEMPERATURA_UMBRAL) {

    if (!motorActivo) {
      Serial.println("TA");
      Serial.println("MP");  //MOTOR PRENDIDO
      activarMotor();
    }

  } else {

    if (motorActivo) {
      Serial.println("TN");
      Serial.println("MA");
      detenerMotor();
    }
  }
}

//motor
//Solo mueve el motor si:
//Esta activo
//No hay emergencia
//No hay obstáculo
void manejarMotor() {

  if (motorActivo && !emergencia && obstaculo == HIGH) {
    miMotor.step(5);  //Da 5 pasos del motor cada ciclo (movimiento suave)
  }
}

//Esto se usa en todas las funciones de control para encender o apagar el motor de manera ordenada
void activarMotor() {
  motorActivo = true;
}

void detenerMotor() {
  motorActivo = false;
}
