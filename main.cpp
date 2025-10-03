#include <Arduino.h>
#include <LiquidCrystal.h>

// Pines LCD
const int rs = 7, en = 6, d4 = 5, d5 = 4, d6 = 3, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// Botones y buzzer
const int botonSalto1 = 8;   
const int botonAgachar1 = 10; 
const int botonSalto2 = 11; 
const int botonAgachar2 = 12;
const int buzzer = 22;

// Juego
int jugador1Fila = 1, jugador1Col = 0;
int jugador2Fila = 1, jugador2Col = 8;
bool saltando1 = false, agachado1 = false;
bool saltando2 = false, agachado2 = false;
unsigned long tiempoSalto1 = 0, tiempoSalto2 = 0;
unsigned long duracionSalto = 500;

// Obstáculos
const int maxObst = 3;
int obstaculosFila[maxObst];
int obstaculosCol[maxObst];
int numObst = maxObst;

// Velocidad
unsigned long tiempoAnterior = 0;
unsigned long velocidad = 300;

// Puntaje
unsigned long puntaje = 0;
int contadorPasos = 0;
unsigned long puntajeFinal1 = 0;
unsigned long puntajeFinal2 = 0;

// Estado de jugadores
bool vivo1 = true;
bool vivo2 = true;

// Estado general
bool enJuego = false;
bool gameOver = false;
int modoJuego = 1;
int opcionMenu = 1; 

// Animación
unsigned long lastAnim = 0;
int frameJugador1 = 5;
int frameJugador2 = 5;
const unsigned long intervaloFrame = 200;

// Variables nuevas arriba
unsigned long ultimoPunto = 0;   // para controlar el tiempo del puntaje
int intervaloPuntaje = 1000;     // cada 1 segundo suma punto       
int velocidadMinima = 100;       // límite mínimo de velocidad
int puntuacion = 0;


// -------------------------------
// Música
// -------------------------------
int melodiaMenu[] = {
  262, 294, 330, 349,   // Do, Re, Mi, Fa
  392, 440, 494, 523,   // Sol, La, Si, Do
  523, 494, 440, 392,   // Do, Si, La, Sol
  349, 330, 294, 262,   // Fa, Mi, Re, Do
  262, 392, 330, 523    // Tonada alegre final (Do–Sol–Mi–Do)
};

int duracionMenu[] = {
  200, 200, 200, 200,   // Primer subida
  200, 200, 200, 400,   // Subida alegre hasta Do
  200, 200, 200, 400,   // Bajada
  200, 200, 200, 400,   // Vuelta al inicio
  150, 150, 200, 600    // Remate final
};

int notasMenu = sizeof(melodiaMenu) / sizeof(melodiaMenu[0]);


// Melodía para cuando inicia el juego
int melodiaJuego[] = {
  262, 330, 392, 523, 392, 330, 262,   // Do–Mi–Sol–Do–Sol–Mi–Do
  294, 349, 440, 349, 294,             // Re–Fa–La–Fa–Re
  330, 392, 330, 262,    
  523, 494, 440, 392, 330, 294, 262,   // Escala descendente
  262, 330, 392, 330, 262,             // Tonada de subida/bajada                // Ascendente rápida
  523, 392, 330, 262                   // Final suave              // Mi–Sol–Mi–Do
};

int duracionJuego[] = {
  200, 200, 200, 400, 200, 200, 400,   // primera frase
  200, 200, 400, 200, 400,             // segunda frase
  200, 200, 200, 600,
  200, 200, 200, 200, 200, 200, 400,   // Escala descendente
  200, 200, 200, 200, 400,             // Subida/bajada
  150, 150, 150, 400,                  // Ascendente rápida
  200, 200, 200, 600                 // cierre
};
int notasJuego = sizeof(melodiaJuego) / sizeof(melodiaJuego[0]);

int notaActual = 0;
unsigned long inicioNota = 0;
bool musicaMenuActiva = false;
bool musicaJuegoActiva = false;

void reproducirMusica(int melodia[], int duraciones[], int total, bool &activa) {
  if (!activa) return;
  if (millis() - inicioNota >= (unsigned long)duraciones[notaActual]) {
    notaActual = (notaActual + 1) % total;
    tone(buzzer, melodia[notaActual]);
    inicioNota = millis();
  }
}

// -------------------------------
// Reiniciar juego
void reiniciarJuego() {
  lcd.clear();
  jugador1Fila = 1; jugador1Col = 0;
  jugador2Fila = 1; jugador2Col = (modoJuego == 2) ? 3 : 0;
  puntaje = 0;
  contadorPasos = 0;
  saltando1 = saltando2 = false;
  agachado1 = agachado2 = false;
  gameOver = false;
  vivo1 = true;
  vivo2 = (modoJuego == 2);
  puntajeFinal1 = 0;
  puntajeFinal2 = 0;

  for (int i = 0; i < numObst; i++) {
    obstaculosCol[i] = 15 + i * 5;
    obstaculosFila[i] = random(0, 2);
  }

  enJuego = true;
}

// -------------------------------
// Dibujar pantalla
void dibujar() {
  lcd.clear();

  // Obstáculos
  for (int i = 0; i < numObst; i++) {
    int col = obstaculosCol[i];
    int fila = obstaculosFila[i];
    if (col >= 0 && col < 16) {
      if (fila == 1) {
        lcd.setCursor(col, 1); lcd.write(byte(7)); 
      } else {
        lcd.setCursor(col, 0); lcd.write(byte(1)); 
        lcd.setCursor(col, 1); lcd.write(byte(2)); 
      }
    }
  }

  // Jugador 1
  if (vivo1) {
    if (agachado1) {
      bool chuzoEncima = false;
      for (int i = 0; i < numObst; i++) {
        if (obstaculosCol[i] == jugador1Col && obstaculosFila[i] == 0) chuzoEncima = true;
      }
      lcd.setCursor(jugador1Col, 1);
      lcd.write(chuzoEncima ? byte(4) : byte(3));
    } else {
      lcd.setCursor(jugador1Col, jugador1Fila);
      lcd.write(byte(frameJugador1));
    }
  }

  // Jugador 2
  if (modoJuego == 2 && vivo2) {
    if (agachado2) {
      bool chuzoEncima = false;
      for (int i = 0; i < numObst; i++) {
        if (obstaculosCol[i] == jugador2Col && obstaculosFila[i] == 0) chuzoEncima = true;
      }
      lcd.setCursor(jugador2Col, 1);
      lcd.write(chuzoEncima ? byte(4) : byte(3));
    } else {
      lcd.setCursor(jugador2Col, jugador2Fila);
      lcd.write(byte(frameJugador2));
    }
  }

  // Puntaje global (extremo derecho)
  lcd.setCursor(11, 0);
  lcd.print("P:");
  lcd.print(puntaje);
}

// -------------------------------
// Actualizar lógica
void actualizar() {
  if (gameOver) return;

  for (int i = 0; i < numObst; i++) {
    obstaculosCol[i]--;
    if (obstaculosCol[i] < 0) {
      obstaculosCol[i] = 15;
      obstaculosFila[i] = random(0, 2);

      // Aumentar puntaje cuando un obstáculo salió de la pantalla
      if (vivo1 || vivo2) {
        puntaje++;
      }
    }
  }

  if (saltando1 && millis() - tiempoSalto1 > duracionSalto) {
    jugador1Fila = 1; saltando1 = false;
  }
  if (modoJuego == 2 && saltando2 && millis() - tiempoSalto2 > duracionSalto) {
    jugador2Fila = 1; saltando2 = false;
  }

  // Colisiones J1
  if (vivo1) {
    for (int i = 0; i < numObst; i++) {
      if (obstaculosCol[i] == jugador1Col) {
        if (obstaculosFila[i] == 1) { // roca suelo
          if (jugador1Fila == 1 && !saltando1) { 
            vivo1 = false; puntajeFinal1 = puntaje; 
          }
        } else { // chuzo
          if (!agachado1) { 
            vivo1 = false; puntajeFinal1 = puntaje; 
          }
        }
      }
    }
  }

  // Colisiones J2
  if (modoJuego == 2 && vivo2) {
    for (int i = 0; i < numObst; i++) {
      if (obstaculosCol[i] == jugador2Col) {
        if (obstaculosFila[i] == 1) {
          if (jugador2Fila == 1 && !saltando2) { 
            vivo2 = false; puntajeFinal2 = puntaje; 
          }
        } else {
          if (!agachado2) { 
            vivo2 = false; puntajeFinal2 = puntaje; 
          }
        }
      }
    }
  }

  // Game over total
  if (!vivo1 && (!vivo2 || modoJuego == 1)) {
    gameOver = true;
    enJuego = false;
  }
}

// -------------------------------
// Dibujar menú selección
void dibujarMenu() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(opcionMenu == 1 ? "> 1 Jugador" : "  1 Jugador");
  lcd.setCursor(0, 1);
  lcd.print(opcionMenu == 2 ? "> 2 Jugadores" : "  2 Jugadores");
}

// -------------------------------
// Setup
void setup() {
  pinMode(botonSalto1, INPUT_PULLUP);
  pinMode(botonAgachar1, INPUT_PULLUP);
  pinMode(botonSalto2, INPUT_PULLUP);
  pinMode(botonAgachar2, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);

  lcd.begin(16, 2);

  // Caracteres
  byte crouchChuzoChar[8] = {B00100,B00100,B01110,B00100,B01110,B11111,B10101,B11111};
  lcd.createChar(4, crouchChuzoChar);
  byte cadenaChar[8] = {B00100,B00100,B00100,B00100,B00100,B00100,B00100,B00100};
  lcd.createChar(1, cadenaChar);
  byte chuzoChar[8] = {B00100,B00100,B01110,B00100,B00000,B00000,B00000,B00000};
  lcd.createChar(2, chuzoChar);
  byte crouchChar[8] = {B00000,B00000,B00000,B00000,B01110,B11111,B10101,B11111};
  lcd.createChar(3, crouchChar);
  byte playerRun1[8] = {B00100,B01110,B10100,B01110,B00101,B00100,B01110,B01010};
  lcd.createChar(5, playerRun1);
  byte playerRun2[8] = {B00100,B01110,B00101,B01110,B10100,B00100,B01010,B01010};
  lcd.createChar(6, playerRun2);
  byte rocaChar[8] = {B11111,B10101,B11111,B11011,B11111,B10101,B11111,B11011};
  lcd.createChar(7, rocaChar);

  dibujarMenu();
  randomSeed(analogRead(0));
  lastAnim = millis();
}

// -------------------------------
// Loop
void loop() {
  // Menú selección
  if (!enJuego && !gameOver) {
    musicaMenuActiva = true;
    musicaJuegoActiva = false;
    reproducirMusica(melodiaMenu, duracionMenu, notasMenu, musicaMenuActiva);

    if (digitalRead(botonSalto1) == LOW) {
      opcionMenu = (opcionMenu == 1) ? 2 : 1;
      dibujarMenu();
      delay(300);
    }
    if (digitalRead(botonAgachar1) == LOW) {
      modoJuego = opcionMenu;
      reiniciarJuego();
      musicaMenuActiva = false;
      musicaJuegoActiva = true;
      notaActual = 0;
      inicioNota = millis();
      return;
    }
    return;
  }

  // Música en juego
  if (enJuego && !gameOver) {
    reproducirMusica(melodiaJuego, duracionJuego, notasJuego, musicaJuegoActiva);
  }

  // Animación
  if (vivo1 && !saltando1 && !agachado1 && enJuego) {
    if (millis() - lastAnim > intervaloFrame) {
      frameJugador1 = (frameJugador1 == 5) ? 6 : 5;
      lastAnim = millis();
    }
  }
  if (modoJuego == 2 && vivo2 && !saltando2 && !agachado2 && enJuego) {
    if (millis() - lastAnim > intervaloFrame) {
      frameJugador2 = (frameJugador2 == 5) ? 6 : 5;
      lastAnim = millis();
    }
  }

  // Controles J1
  if (vivo1) {
    if (digitalRead(botonSalto1) == LOW && !saltando1 && !agachado1) {
      saltando1 = true; jugador1Fila = 0; tiempoSalto1 = millis();
    }
    agachado1 = (digitalRead(botonAgachar1) == LOW);
  }

  // Controles J2
  if (modoJuego == 2 && vivo2) {
    if (digitalRead(botonSalto2) == LOW && !saltando2 && !agachado2) {
      saltando2 = true; jugador2Fila = 0; tiempoSalto2 = millis();
    }
    agachado2 = (digitalRead(botonAgachar2) == LOW);
  }

  if (millis() - tiempoAnterior > velocidad) {
    tiempoAnterior = millis();
    actualizar();
    if (!gameOver) dibujar();
  }
  // Control del puntaje por tiempo
if (millis() - ultimoPunto >= intervaloPuntaje) {
  ultimoPunto = millis();
  puntuacion++;

  // Aumentar dificultad cada 14 puntos
    if (puntuacion % 14 == 0 && velocidad > velocidadMinima) {
      velocidad -= 30;  // el juego se acelera gradualmente
    }
  }
  // Game Over final
  if (gameOver) {
    musicaJuegoActiva = false;
    noTone(buzzer);

    lcd.clear();
    if (modoJuego == 1) {
      lcd.setCursor(2, 0); lcd.print("GAME OVER");
      lcd.setCursor(0, 1); lcd.print("P:"); lcd.print(puntajeFinal1);
    } else {
      lcd.setCursor(0, 0);
      if (puntajeFinal1 > puntajeFinal2) lcd.print("J1 WIN");
      else lcd.print("J1 LOSE");

      lcd.setCursor(9, 0);
      if (puntajeFinal2 > puntajeFinal1) lcd.print("J2 WIN");
      else lcd.print("J2 LOSE");

      lcd.setCursor(0, 1);
      lcd.print("P1:"); lcd.print(puntajeFinal1);

      lcd.setCursor(9, 1);
      lcd.print("P2:"); lcd.print(puntajeFinal2);
    }

  delay(500);
  if (digitalRead(botonSalto1) == LOW || digitalRead(botonSalto2) == LOW) {
    // 🔄 Reinicio de variables al empezar de nuevo
    puntuacion = 0;
    velocidad = 300;   // tu velocidad inicial
    ultimoPunto = millis();

    gameOver = false; 
    enJuego = false; 
    opcionMenu = 1;
    dibujarMenu();
  }
  }
}
