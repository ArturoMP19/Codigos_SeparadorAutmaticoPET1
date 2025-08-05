#include <Servo.h>                   // Librería para controlar servos
#include <Wire.h>                    // Librería para comunicación I2C
#include <LiquidCrystal_I2C.h>       // Librería para controlar LCD I2C

Servo servo1;                        // Primer servomotor (compuerta 1)
Servo servo2;                        // Segundo servomotor (compuerta 2)

LiquidCrystal_I2C lcd(0x27, 20, 4);  // Dirección I2C de la LCD (20 columnas, 4 filas)

const int trigPin = 5;               // Pin de trigger del sensor ultrasónico
const int echoPin = 6;               // Pin de eco del sensor ultrasónico

const int ledVerde = 3;              // LED verde (sistema activo)
const int ledRojo = 4;               // LED rojo (sistema ocupado/error)

unsigned long startMillis = 0;       // Tiempo de inicio para la detección
const unsigned long period = 5000;   // Tiempo máximo para detectar (5 segundos)
const unsigned long tiempoMaximo = 10000; // Tiempo máximo total para cerrar (10 segundos)

bool detectando = false;             // ¿Está el sistema detectando?
bool sensorDesactivado = false;      // ¿Se desactivó el sensor por error?
bool esperandoDeteccion = false;     // ¿Está esperando que algo pase frente al sensor?

void setup() {
    Serial.begin(9600);              // Inicia comunicación serial para recibir comandos
    Serial.println("Para q aparezca Serial Monitor en wokmi XD");

    servo1.attach(9);                // Conecta el servomotor 1 al pin 9
    servo2.attach(10);               // Conecta el servomotor 2 al pin 10

    pinMode(trigPin, OUTPUT);        // Configura trigPin como salida
    pinMode(echoPin, INPUT);         // Configura echoPin como entrada

    pinMode(ledVerde, OUTPUT);       // LED verde como salida
    pinMode(ledRojo, OUTPUT);        // LED rojo como salida

    digitalWrite(ledVerde, HIGH);    // Enciende LED verde (sistema activo)
    digitalWrite(ledRojo, LOW);      // Apaga LED rojo

    servo1.write(0);                 // Compuertas cerradas al inicio
    servo2.write(0);

    lcd.init();                      // Inicializa la pantalla LCD
    lcd.backlight();                 // Enciende retroiluminación
    lcd.setCursor(0,1);
    lcd.print("Iniciando Sistema...");
    delay(500);

    lcd.clear();
    lcd.print("En funcionamiento");
    lcd.setCursor(0,2);
    lcd.print("Estado: Iniciado");
}

void loop() {
    if (sensorDesactivado) return;   // Si el sensor está desactivado, detiene el sistema

    if (Serial.available() > 0) {    // Si llega un dato desde Python...
        String comando = Serial.readStringUntil('\n'); // Lee hasta salto de línea
        comando.trim();              // Limpia espacios
        Serial.println("Recibido: " + comando);

        if (comando == "Activar") {  // Si el comando recibido es "Activar"
            Serial.println("Activando Deteccion");

            lcd.clear();
            lcd.print("Haciendo Deteccion");
            lcd.setCursor(0, 2);
            lcd.print("Estado: Detectando");

            digitalWrite(ledVerde, LOW);   // Apaga LED verde
            digitalWrite(ledRojo, HIGH);   // Enciende LED rojo (detección en curso)

            servo1.write(90);              // Abre compuertas
            servo2.write(90);

            detectando = true;             // Activa bandera de detección
            esperandoDeteccion = true;     // Activa espera de detección
            startMillis = millis();        // Guarda el tiempo de inicio
        }
    }

    if (detectando) {                      // Si está en modo detección...
        long distancia = leerDistancia();  // Lee la distancia del sensor

        if (distancia > 0 && distancia < 10 && esperandoDeteccion) {
            // Si un objeto se acerca a menos de 10 cm...
            esperandoDeteccion = false;

            Serial.println("Cerrando Compuertas (Hubo Detección)");

            lcd.clear();
            lcd.print("Cerrando Compuertas");
            lcd.setCursor(0, 2);
            lcd.print("Estado: En espera");

            digitalWrite(ledVerde, HIGH);  // Enciende LED verde
            digitalWrite(ledRojo, LOW);    // Apaga LED rojo

            servo1.write(0);               // Cierra compuertas
            servo2.write(0);
        }

        if (millis() - startMillis >= tiempoMaximo) {
            // Si pasaron más de 10 segundos...
            if (distancia > 0 && distancia < 10) {
                // Si aún hay objeto: desactiva el sensor
                sensorDesactivado = true;
                detectando = false;
                esperandoDeteccion = false;

                Serial.println("Finalizado: Sistema desactivado (seguía detectando)");

                lcd.clear();
                lcd.print("Sistema No Disponible");
                lcd.setCursor(0, 2);
                lcd.print("Estado: Finalizado");

                servo1.write(0);
                servo2.write(0);

                digitalWrite(ledVerde, LOW);
                digitalWrite(ledRojo, HIGH);
            } else {
                // Si no hay objeto: simplemente termina el ciclo
                detectando = false;
                Serial.println("Finalizado: Tiempo máximo alcanzado, sin detección");
            }
        }
    }

    if (esperandoDeteccion && millis() - startMillis >= period) {
        // Si pasaron 5 segundos sin detectar nada, se cierra igual
        esperandoDeteccion = false;
        detectando = false;

        Serial.println("Cerrando Compuertas (Sin Detección)");

        lcd.clear();
        lcd.print("Cerrando Compuertas");
        lcd.setCursor(0,2);
        lcd.print("Estado: En espera");

        digitalWrite(ledVerde, HIGH);
        digitalWrite(ledRojo, LOW);

        servo1.write(0);
        servo2.write(0);
    }
}

// Función para leer la distancia del sensor ultrasónico
long leerDistancia() {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    long duracion = pulseIn(echoPin, HIGH);            // Tiempo de retorno del pulso
    long distancia = duracion * 0.034 / 2;              // Conversión a cm
    return distancia;
}