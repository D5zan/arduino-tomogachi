#include <LiquidCrystal.h>

LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

// Taster
const int pins[3] = {8, 9, 10};

// Statuswerte
int hunger = 100;
int leben = 100;
int freude = 100;

// Timer
unsigned long hungerTimer = 0;
unsigned long freudeTimer = 0;
unsigned long anzeigeTimer = 0;
unsigned long animationStart = 0;
unsigned long idleTimer = 0;

// Spielzustand
bool gameOver = false;
bool zeigeFreude = false;
bool idlePosition = false;

// 0 = Normal
// 1 = Essen
// 2 = Medizin
// 3 = Spielen
// 4 = Kopfschuetteln

int aktion = 0;
int ablehnung = 0;
int letzterFrame = -1;

// Taster entprellen
bool letzteKnoepfe[3] = {HIGH, HIGH, HIGH};
bool stabileKnoepfe[3] = {HIGH, HIGH, HIGH};

unsigned long entprellZeit[3] = {0, 0, 0};

// Normaler Charakter oben links
byte tamaOL[8] = {
  B00001,
  B00011,
  B00111,
  B01111,
  B11000,
  B11010,
  B11000,
  B11001
};

// Normaler Charakter oben rechts
byte tamaOR[8] = {
  B10000,
  B00000,
  B11100,
  B11110,
  B00011,
  B01011,
  B00011,
  B10011
};

// Koerper unten links
byte tamaUL[8] = {
  B11111,
  B11111,
  B11111,
  B01111,
  B01111,
  B00111,
  B01100,
  B00000
};

// Koerper unten rechts
byte tamaUR[8] = {
  B11111,
  B11111,
  B11111,
  B11110,
  B11110,
  B11100,
  B00110,
  B00000
};

// Offener Mund links
byte essenOL[8] = {
  B00001,
  B00011,
  B00111,
  B01111,
  B11000,
  B11010,
  B11111,
  B11100
};

// Offener Mund rechts
byte essenOR[8] = {
  B10000,
  B00000,
  B11100,
  B11110,
  B00011,
  B01011,
  B11111,
  B00111
};

// Trauriges Gesicht links
byte traurigOL[8] = {
  B00001,
  B00011,
  B00111,
  B01111,
  B11000,
  B11010,
  B11001,
  B11010
};

// Trauriges Gesicht rechts
byte traurigOR[8] = {
  B10000,
  B00000,
  B11100,
  B11110,
  B00011,
  B01011,
  B10011,
  B01011
};

// Ganzer Apfel
byte apfelGanz[8] = {
  B00100,
  B00010,
  B01010,
  B11111,
  B11111,
  B11111,
  B01110,
  B00000
};

// Angebissener Apfel
byte apfelHalb[8] = {
  B00100,
  B00000,
  B01000,
  B11100,
  B11100,
  B11110,
  B01110,
  B00000
};

// Apfelrest
byte apfelRest[8] = {
  B00000,
  B00000,
  B00000,
  B00000,
  B01000,
  B01100,
  B01100,
  B00000
};

// Medizinflasche
byte medizin[8] = {
  B01110,
  B01110,
  B00100,
  B01110,
  B11011,
  B10001,
  B11011,
  B11111
};

// Heilungskreuz
byte kreuz[8] = {
  B00000,
  B00100,
  B00100,
  B11111,
  B00100,
  B00100,
  B00000,
  B00000
};

// Herz
byte herz[8] = {
  B00000,
  B01010,
  B11111,
  B11111,
  B11111,
  B01110,
  B00100,
  B00000
};

// Spielball
byte ball[8] = {
  B00000,
  B01110,
  B11011,
  B11111,
  B11011,
  B01110,
  B00000,
  B00000
};

// Statuswerte anzeigen
void statsAnzeigen() {

  if (aktion == 4) return;

  char zeile[14];

  lcd.setCursor(0, 0);

  snprintf(zeile, sizeof(zeile),
           "Hunger: %3d%% ", hunger);

  lcd.print(zeile);

  lcd.setCursor(0, 1);

  if (aktion == 2) {
    snprintf(zeile, sizeof(zeile),
             "Leben:  %3d%% ", leben);
  }
  else if (aktion == 3 || zeigeFreude) {
    snprintf(zeile, sizeof(zeile),
             "Freude: %3d%% ", freude);
  }
  else {
    snprintf(zeile, sizeof(zeile),
             "Leben:  %3d%% ", leben);
  }

  lcd.print(zeile);
}

// Charakter auf dem Display platzieren
void charakterZeichnen() {

  lcd.setCursor(14, 0);
  lcd.write(byte(4));
  lcd.write(byte(5));

  lcd.setCursor(14, 1);
  lcd.write(byte(2));
  lcd.write(byte(3));
}

// Normalen Charakter anzeigen
void charakterAnzeigen(bool mundOffen) {

  // Normalen Koerper wiederherstellen
  lcd.createChar(2, tamaUL);
  lcd.createChar(3, tamaUR);

  if (mundOffen) {

    lcd.createChar(4, essenOL);
    lcd.createChar(5, essenOR);
  }
  else if (hunger <= 20 ||
           freude <= 20 ||
           leben <= 30) {

    lcd.createChar(4, traurigOL);
    lcd.createChar(5, traurigOR);
  }
  else {

    lcd.createChar(4, tamaOL);
    lcd.createChar(5, tamaOR);
  }

  charakterZeichnen();
}

// ========================================
// NEU: IDLE-ANIMATION
// ========================================

void idleAnimation() {

  // Nur bewegen, wenn keine Aktion laeuft
  if (aktion != 0 || gameOver) return;

  // Bewegung alle 450 Millisekunden
  if (millis() - idleTimer < 450) return;

  idleTimer = millis();

  idlePosition = !idlePosition;

  // Aufrechte Position
  if (!idlePosition) {

    charakterAnzeigen(false);
    return;
  }

  // Gebeugte Position
  byte obenLinks[8];
  byte obenRechts[8];
  byte untenLinks[8];
  byte untenRechts[8];

  byte* gesichtLinks = tamaOL;
  byte* gesichtRechts = tamaOR;

  // Trauriges Gesicht beibehalten
  if (hunger <= 20 ||
      freude <= 20 ||
      leben <= 30) {

    gesichtLinks = traurigOL;
    gesichtRechts = traurigOR;
  }

  // Kopf einen Pixel nach unten bewegen
  obenLinks[0] = B00000;
  obenRechts[0] = B00000;

  for (int i = 1; i < 8; i++) {

    obenLinks[i] = gesichtLinks[i - 1];
    obenRechts[i] = gesichtRechts[i - 1];
  }

  // Uebergang zwischen Kopf und Koerper
  untenLinks[0] = gesichtLinks[7];
  untenRechts[0] = gesichtRechts[7];

  // Koerper nach unten bewegen
  for (int i = 1; i < 6; i++) {

    untenLinks[i] = tamaUL[i - 1];
    untenRechts[i] = tamaUR[i - 1];
  }

  // Beine beugen
  untenLinks[6] = B01110;
  untenRechts[6] = B01110;

  untenLinks[7] = B00000;
  untenRechts[7] = B00000;

  // Neue Position anzeigen
  lcd.createChar(4, obenLinks);
  lcd.createChar(5, obenRechts);
  lcd.createChar(2, untenLinks);
  lcd.createChar(3, untenRechts);

  charakterZeichnen();
}

// Idle-Animation zuruecksetzen
void idleZuruecksetzen() {

  idlePosition = false;
  idleTimer = millis();

  charakterAnzeigen(false);
}

// Gegenstand anzeigen
void symbolAnzeigen(byte symbol[], int zeile) {

  lcd.setCursor(13, 0);
  lcd.print(" ");

  lcd.setCursor(13, 1);
  lcd.print(" ");

  lcd.createChar(6, symbol);

  lcd.setCursor(13, zeile);
  lcd.write(byte(6));
}

// Gegenstand entfernen
void symbolEntfernen() {

  lcd.setCursor(13, 0);
  lcd.print(" ");

  lcd.setCursor(13, 1);
  lcd.print(" ");
}

// Kopfschuetteln mit individuellen Antworten
void kopfSchuetteln(int frame) {

  byte links[8];
  byte rechts[8];

  for (int i = 0; i < 8; i++) {

    unsigned int kopf =
      ((unsigned int)tamaOL[i] << 5) |
      tamaOR[i];

    if (frame % 2 == 0) {

      kopf = (kopf << 1) & 1023;
    }
    else {

      kopf = kopf >> 1;
    }

    links[i] = (kopf >> 5) & 31;
    rechts[i] = kopf & 31;
  }

  lcd.createChar(4, links);
  lcd.createChar(5, rechts);

  charakterZeichnen();

  lcd.setCursor(0, 0);
  lcd.print("Nein!        ");

  lcd.setCursor(0, 1);

  // Futter abgelehnt
  if (ablehnung == 1) {

    lcd.print("Kein Hunger! ");
  }

  // Medizin abgelehnt
  else if (ablehnung == 2) {

    lcd.print("Bin gesund!  ");
  }

  // Spielen abgelehnt
  else if (ablehnung == 3) {

    lcd.print("Bin happy!   ");
  }
}

// Taster erkennen
bool gedrueckt(int nummer) {

  bool zustand = digitalRead(pins[nummer]);

  if (zustand != letzteKnoepfe[nummer]) {

    entprellZeit[nummer] = millis();
  }

  letzteKnoepfe[nummer] = zustand;

  if (millis() - entprellZeit[nummer] >= 30) {

    if (zustand != stabileKnoepfe[nummer]) {

      stabileKnoepfe[nummer] = zustand;

      if (zustand == LOW) {

        return true;
      }
    }
  }

  return false;
}

// Aktion starten
void aktionStarten(int neueAktion) {

  // Idle-Animation unterbrechen
  idleZuruecksetzen();

  aktion = neueAktion;
  animationStart = millis();
  letzterFrame = -1;

  statsAnzeigen();
}

// Spiel neu starten
void neuStarten() {

  hunger = 100;
  leben = 100;
  freude = 100;

  gameOver = false;
  zeigeFreude = false;
  idlePosition = false;

  aktion = 0;
  ablehnung = 0;
  letzterFrame = -1;

  hungerTimer = millis();
  freudeTimer = millis();
  anzeigeTimer = millis();
  idleTimer = millis();

  for (int i = 0; i < 3; i++) {

    letzteKnoepfe[i] = digitalRead(pins[i]);
    stabileKnoepfe[i] = letzteKnoepfe[i];
    entprellZeit[i] = millis();
  }

  lcd.clear();

  statsAnzeigen();
  charakterAnzeigen(false);
}

// Game Over
void gestorben() {

  gameOver = true;
  aktion = 0;

  lcd.clear();

  lcd.setCursor(3, 0);
  lcd.print("GAME OVER");

  lcd.setCursor(0, 1);
  lcd.print("Alle 3 druecken");
}

// Einrichtung
void setup() {

  for (int i = 0; i < 3; i++) {

    pinMode(pins[i], INPUT_PULLUP);
  }

  lcd.begin(16, 2);

  lcd.createChar(0, tamaOL);
  lcd.createChar(1, tamaOR);
  lcd.createChar(2, tamaUL);
  lcd.createChar(3, tamaUR);

  neuStarten();
}

// ========================================
// HAUPTPROGRAMM
// ========================================

void loop() {

  unsigned long jetzt = millis();

  // Neustart nach Game Over
  if (gameOver) {

    if (digitalRead(8) == LOW &&
        digitalRead(9) == LOW &&
        digitalRead(10) == LOW) {

      delay(500);

      while (digitalRead(8) == LOW ||
             digitalRead(9) == LOW ||
             digitalRead(10) == LOW) {

        delay(10);
      }

      neuStarten();
    }

    return;
  }

  // Alle drei Taster pruefen
  bool futter = gedrueckt(0);
  bool heilen = gedrueckt(1);
  bool spielen = gedrueckt(2);

  // Hunger sinkt alle 20 Sekunden
  if (aktion != 1 &&
      jetzt - hungerTimer >= 20000) {

    hungerTimer = jetzt;

    hunger = max(0, hunger - 5);

    if (hunger <= 20) {

      leben = max(0, leben - 5);
    }

    statsAnzeigen();

    if (aktion == 0) {

      idleZuruecksetzen();
    }
  }

  // Freude sinkt alle 30 Sekunden
  if (aktion != 3 &&
      jetzt - freudeTimer >= 30000) {

    freudeTimer = jetzt;

    freude = max(0, freude - 5);

    if (freude <= 20) {

      leben = max(0, leben - 5);
    }

    statsAnzeigen();

    if (aktion == 0) {

      idleZuruecksetzen();
    }
  }

  // Tod pruefen
  if (leben <= 0) {

    gestorben();
    return;
  }

  // Statusanzeige alle 4 Sekunden wechseln
  if (aktion == 0 &&
      jetzt - anzeigeTimer >= 4000) {

    anzeigeTimer = jetzt;

    zeigeFreude = !zeigeFreude;

    statsAnzeigen();
  }

  // Neue Aktionen
  if (aktion == 0) {

    // Futterknopf D8
    if (futter) {

      if (hunger < 100) {

        aktionStarten(1);
      }
      else {

        ablehnung = 1;
        aktionStarten(4);
      }
    }

    // Medizinknopf D9
    else if (heilen) {

      if (leben < 100) {

        aktionStarten(2);
      }
      else {

        ablehnung = 2;
        aktionStarten(4);
      }
    }

    // Spielknopf D10
    else if (spielen) {

      if (freude < 100) {

        aktionStarten(3);
      }
      else {

        ablehnung = 3;
        aktionStarten(4);
      }
    }
  }

  // Kopfschuettel-Animation
  if (aktion == 4) {

    unsigned long vergangen =
      millis() - animationStart;

    if (vergangen >= 2000) {

      aktion = 0;
      anzeigeTimer = millis();

      symbolEntfernen();
      statsAnzeigen();

      // Idle-Animation wieder starten
      idleZuruecksetzen();
    }
    else {

      int frame = vergangen / 200;

      if (frame != letzterFrame) {

        letzterFrame = frame;

        kopfSchuetteln(frame);
      }
    }

    return;
  }

  // Essen, Medizin und Spielen
  if (aktion != 0) {

    unsigned long vergangen =
      millis() - animationStart;

    int frame = vergangen / 300;

    // Animation nach 3 Sekunden beenden
    if (vergangen >= 3000) {

      // Essen gibt 30 Prozentpunkte
      if (aktion == 1) {

        hunger = min(100, hunger + 30);
        hungerTimer = millis();
      }

      // Medizin gibt 25 Prozentpunkte
      else if (aktion == 2) {

        leben = min(100, leben + 25);
        zeigeFreude = false;
      }

      // Spielen gibt 30 Prozentpunkte
      else if (aktion == 3) {

        freude = min(100, freude + 30);
        hunger = max(0, hunger - 5);

        freudeTimer = millis();
        zeigeFreude = true;
      }

      aktion = 0;
      anzeigeTimer = millis();

      symbolEntfernen();
      statsAnzeigen();

      // Idle-Animation wieder starten
      idleZuruecksetzen();

      return;
    }

    // Animationsbilder wechseln
    if (frame != letzterFrame) {

      letzterFrame = frame;

      // Essanimation
      if (aktion == 1) {

        charakterAnzeigen(frame % 2 == 0);

        if (vergangen < 900) {

          symbolAnzeigen(apfelGanz, 0);
        }
        else if (vergangen < 1800) {

          symbolAnzeigen(apfelHalb, 0);
        }
        else if (vergangen < 2700) {

          symbolAnzeigen(apfelRest, 0);
        }
        else {

          symbolEntfernen();
        }
      }

      // Medizinanimation
      else if (aktion == 2) {

        charakterAnzeigen(false);

        if (vergangen < 1000) {

          symbolAnzeigen(medizin, 0);
        }
        else if (vergangen < 2000) {

          symbolAnzeigen(kreuz, 0);
        }
        else {

          symbolAnzeigen(herz, 0);
        }
      }

      // Spielanimation
      else if (aktion == 3) {

        charakterAnzeigen(frame % 2 == 0);

        symbolAnzeigen(ball, frame % 2);
      }
    }
  }

  // Wenn nichts passiert, automatisch tanzen
  if (aktion == 0) {

    idleAnimation();
  }
}