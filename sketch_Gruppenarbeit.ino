//Quellcode Gruppenarbeit "Back to the roots"
//Autoren: Michele D'Auria, Adrian Eberhard, Patrizia Ellis Huber, Jan Liechti

//Präprozessor-Anweisungen
#include <LiquidCrystal.h> //Bibliothek für LCD-Display
#include <StaticThreadController.h>  //Bibliothek für Multithreading : https://github.com/ivanseidel/ArduinoThread
#include <Thread.h>  //Bibliothek für Multithreading
#include <ThreadController.h>  //Bibliothek für Multithreading
#include <Bonezegei_DS1307.h>  //Bibliothek für RTC : https://github.com/bonezegei/Bonezegei_DS1307/tree/main

//Symbolische Konstanten, globale Variablen
  //Debug Konfiguration
#define DEBUG
#ifdef DEBUG
#define DEBUG_PRINTLN(x) Serial.println(x)
#define DEBUG_PRINT(x) Serial.print(x)
#else
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINT(x)
#endif
  //Sensoren
#define bodensensorPin 0 //Analog
#define distanzsensorPin 1 //Analog
  //RGB LED
#define redledPin 2
#define greenledPin 3
#define blueledPin 4
  //Buzzer
#define buzzerPin 7
  //Knopf
#define knopf1 8
#define knopf2 9

  //LiquidCrystal Objekt für das LCD-Display (rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(52, 50, 48, 46, 44, 42);
  //Threads Objekt
Thread bodensensorThread = Thread();
  //RTC Objekt
Bonezegei_DS1307 uhr;

  //Globale Variablen
int feuchtStand = 100; //Variable um die Zustandsänderungen zu prüfen
int feuchtMessung = 1000; //Type long(!) constraint by the map function used later
const int bodenTrocken = 520;
const int bodenNass = 260;
//const int SOIL_SAMPLES = 16;                  // Mittelwert gegen Rauschen??
const unsigned long bodenInterval = 15000;  //Dauer zwischen zwei Messungen der Bodenfeuchtigkeit
unsigned long vergangeneZeit;  //Für kurze Anzeige ohne delay()
const int bodenfeuchtigkeitAnzeigeDauer = 2500;  //Dauer der Anzeige Bodenfeuchtigkeit !! muss kleiner als bodenInterval sein
unsigned long knopfStartZeit;
long langerDruck = 3000;
bool knopfGedrueckt = false;
bool langerDruckAktiv = false;

  //Wochentag-Array
char wochentag [7][3] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"} ;


  //Emojis für LCD-Display
byte happyfaceTL[8] = {
  B00111, B01000, B10000, B10100, B11010, B10000, B10000, B10000};
byte happyfaceTR[8] = {
  B11100, B00010, B00001, B00101, B01011, B00001, B00001, B00001};
byte happyfaceBL[8] = {
  B10000, B10111, B10100, B10010, B10001, B01000, B00111, B00000};
byte happyfaceBR[8] = {
  B00001, B11101, B00101, B01001, B10001, B00010, B11100, B00000};

byte normalfaceTL[8] = {
  B00111, B01000, B10000, B10000, B10100, B10110, B10000, B10000};
byte normalfaceTR[8] = {
  B11100, B00010, B00001, B00001, B01001, B01101, B00001, B00001};
byte normalfaceBL[8] = {
  B10000, B10100, B10011, B10000, B10000, B01000, B00111, B00000};
byte normalfaceBR[8] = {
  B00001, B00101, B11001, B00001, B00001, B00010, B11100, B00000};

byte sadfaceTL[8] = {
  B00111, B01000, B10000, B10100, B10010, B10100, B10000, B10000};
byte sadfaceTR[8] = {
  B11100, B00010, B00001, B00101, B01001, B00101, B00001, B00001};
byte sadfaceBL[8] = {
  B10000, B10001, B10011, B10100, B10000, B01000, B00111, B00000};
byte sadfaceBR[8] = {
  B00001, B10001, B11001, B00101, B00001, B00010, B11100, B00000};

byte angryfaceTL[8] = {
  B00111, B01000, B11000, B10000, B11100, B10110, B10110, B10000};
byte angryfaceTR[8] = {
  B11100, B00010, B00010, B00001, B00111, B01101, B01101, B00001};
byte angryfaceBL[8] = {
  B10000, B10000, B10011, B10100, B10000, B01000, B00111, B00000};
byte angryfaceBR[8] = {
  B00001, B00001, B11001, B00101, B00001, B00010, B11100, B00000};

byte deadfaceTL[8] = {
  B00111, B01000, B11000, B10000, B11010, B10100, B11010, B10000};
byte deadfaceTR[8] = {
  B11100, B00010, B00011, B00001, B01011, B00101, B01011, B00001};
byte deadfaceBL[8] = {
  B10000, B10111, B10000, B10000, B10000, B01000, B00111, B00000};
byte deadfaceBR[8] = {
  B00001, B11101, B10101, B10101, B01001, B00010, B11100, B00000};

//Funktionsprototypen
void wrapper(); //wrapper-Funktion: Thread funktioniert nur mit callback-Funktionen ohne args
int messen_bodenfeuchtigkeit(int *);  //nicht wirklich nötig, weil die Funktion erst nach der Funktion wrapper aufgerufen wird
void anzeigen_bodenfeuchtigkeit();  ////nicht wirklich nötig, weil die Funktion erst nach der Funktion wrapper aufgerufen wird
void anpassen_zeit();  //Funktion zur Anpassung des Datums und der Uhr

//Setup Funktion
void setup() {
  //Init Serial
  Serial.begin(9600);
  //Sensoren
  pinMode(bodensensorPin, INPUT);
  pinMode(distanzsensorPin, INPUT);
  //RGB LED
  pinMode(redledPin, OUTPUT);
  pinMode(greenledPin, OUTPUT);
  pinMode(blueledPin, OUTPUT);
  //Passive Buzzer
  pinMode(buzzerPin, OUTPUT);
  //Knopf
  pinMode(knopf1, INPUT_PULLUP);
  pinMode(knopf2, INPUT_PULLUP);
  //LCD-Display
  lcd.begin(16, 2);

  //Setup Bondensensor Thread
  bodensensorThread.setInterval(bodenInterval);
  bodensensorThread.onRun(wrapper);
  //Setup Uhr
  uhr.begin();
  uhr.setFormat(24);
  uhr.setTime("15:25:35");
  uhr.setDate("12/23/2026");
  uhr.setDay(3);
  DEBUG_PRINTLN(uhr.convert(uhr.getHour()));

  //Festlegen des Startzustands
  //Sensoren
  analogWrite(bodensensorPin, 0);
  analogWrite(distanzsensorPin, 0);
  //RGB LED
  analogWrite(redledPin, 0);
  analogWrite(greenledPin, 0);
  analogWrite(blueledPin, 0);
  //Knopf
  digitalWrite(knopf1, HIGH);
  digitalWrite(knopf2, HIGH);
  //LCD-Display
  lcd.clear();
  //Passive Buzzer
  digitalWrite(buzzerPin, LOW);
}

void loop() {
  DEBUG_PRINT(uhr.getDay());
  if(digitalRead(knopf1) == LOW){  //Knopf wird gedrückt
    if(knopfGedrueckt == false){  //Knopf war vorher nicht gedrückt (change of state)
        //Knopf wird gedrückt
        knopfGedrueckt = true;
        knopfStartZeit = millis();
    }
    if((millis() - knopfStartZeit > langerDruck) && (langerDruckAktiv == false)){
        DEBUG_PRINT("Langer Druck.");
        langerDruckAktiv = true;
        anpassen_zeit();
    }
  }
  else{
    if (knopfGedrueckt == true){
        if(langerDruckAktiv == true){
            langerDruckAktiv = false; //Reset den langerDruckAktiv-Variabel
        }
        else{
            DEBUG_PRINT("Kurzer Druck.");
        }
    knopfGedrueckt = false;  //Reset den Knopf
    }
  }

  //Uhranzeige
  lcd.home();
  lcd.print(wochentag[uhr.getDay()]);
  lcd.print(", ");
  lcd.print(uhr.getDate());
  lcd.print(".");
  lcd.print(uhr.getMonth());
  lcd.print(".");
  lcd.print(uhr.getYear());
  lcd.setCursor(0,1);
  lcd.print(uhr.getHour());
  lcd.print(":");
  lcd.print(uhr.getMinute());
  lcd.print(":");
  lcd.print(uhr.getSeconds());


  //Messen der Bodenfeuchtigkeit
  if(bodensensorThread.shouldRun()){
    vergangeneZeit = millis();
    DEBUG_PRINTLN("Vergangene Zeit: ");
    DEBUG_PRINT(vergangeneZeit);
    bodensensorThread.run();
  }

}

void wrapper(){
    messen_bodenfeuchtigkeit(&feuchtMessung);
    anzeigen_bodenfeuchtigkeit();
}

int messen_bodenfeuchtigkeit(int * feuchtMessung){
  int messwert;
  //Ermitteln der Bodenfeuchtigkeit und umrechnen in Prozentwert
  DEBUG_PRINTLN(millis());
  messwert = analogRead(bodensensorPin);
  DEBUG_PRINT("Analog read:");
  DEBUG_PRINTLN(*feuchtMessung);
  *feuchtMessung = map(messwert, bodenNass, bodenTrocken, 0, 100);
  DEBUG_PRINT("Analog converted:");
  DEBUG_PRINTLN(*feuchtMessung);
}

void anzeigen_bodenfeuchtigkeit(){
  lcd.clear();
  while(millis() - vergangeneZeit < bodenfeuchtigkeitAnzeigeDauer){
  //Zustand
    if (50 <= feuchtMessung && feuchtMessung <= 100){
        //RGB
        analogWrite(redledPin, 0);
        analogWrite(greenledPin, 255);
        analogWrite(blueledPin, 0);
        DEBUG_PRINTLN("Between 50 and 100");
        //LCD Display
        lcd.createChar(0, happyfaceTL); //Speichert das Emoji im Register
        lcd.createChar(1, happyfaceTR);
        lcd.createChar(2, happyfaceBL);
        lcd.createChar(3, happyfaceBR);
        lcd.write(byte(0));
        lcd.write(byte(1));
        lcd.setCursor(3,0);
        lcd.print("Slurp, slurp,");
        lcd.setCursor(0,1);
        lcd.write(byte(2));
        lcd.write(byte(3));
        lcd.setCursor(3,1);
        lcd.print("slurp!");
    }
    else if (20 <= feuchtMessung && feuchtMessung <= 49){
        //RGB
        analogWrite(redledPin, 255);
        analogWrite(greenledPin, 160);
        analogWrite(blueledPin, 0);
        DEBUG_PRINTLN("Between 20 and 49");
        //LCD Display
        lcd.createChar(0, normalfaceTL); //Speichert das Emoji im Register
        lcd.createChar(1, normalfaceTR);
        lcd.createChar(2, normalfaceBL);
        lcd.createChar(3, normalfaceBR);
        lcd.write(byte(0));
        lcd.write(byte(1));
        lcd.setCursor(3,0);
        lcd.print("Slurp...");
        lcd.setCursor(0,1);
        lcd.write(byte(2));
        lcd.write(byte(3));
    }
    else if (10 <= feuchtMessung && feuchtMessung <= 19){
        //RGB
        analogWrite(redledPin, 255);
        analogWrite(greenledPin, 255);
        analogWrite(blueledPin, 0);
        DEBUG_PRINTLN("Between 10 and 19");
        //LCD Display
        lcd.createChar(0, sadfaceTL); //Speichert das Emoji im Register
        lcd.createChar(1, sadfaceTR);
        lcd.createChar(2, sadfaceBL);
        lcd.createChar(3, sadfaceBR);
        lcd.write(byte(0));
        lcd.write(byte(1));
        lcd.setCursor(3,0);
        lcd.print("Where are");
        lcd.setCursor(0,1);
        lcd.write(byte(2));
        lcd.write(byte(3));
        lcd.setCursor(3,1);
        lcd.print("you, Human?");
    }
    else if (1 <= feuchtMessung && feuchtMessung <= 9){
        //RGB
        analogWrite(redledPin, 255);
        analogWrite(greenledPin, 0);
        analogWrite(blueledPin, 0);
        DEBUG_PRINTLN("Between 1 and 9");
        //LCD Display
        lcd.createChar(0, angryfaceTL); //Speichert das Emoji im Register
        lcd.createChar(1, angryfaceTR);
        lcd.createChar(2, angryfaceBL);
        lcd.createChar(3, angryfaceBR);
        lcd.write(byte(0));
        lcd.write(byte(1));
        lcd.setCursor(3,0);
        lcd.print("Hey Human!");
        lcd.setCursor(0,1);
        lcd.write(byte(2));
        lcd.write(byte(3));
        lcd.setCursor(3,1);
        lcd.print("Water, now!");
    }
    else{
        //RGB
        analogWrite(redledPin, 140);
        analogWrite(greenledPin, 0);
        analogWrite(blueledPin, 255);
        DEBUG_PRINTLN("Is 0");
        //LCD Display
        lcd.createChar(0, deadfaceTL); //Speichert das Emoji im Register
        lcd.createChar(1, deadfaceTR);
        lcd.createChar(2, deadfaceBL);
        lcd.createChar(3, deadfaceBR);
        lcd.write(byte(0));
        lcd.write(byte(1));
        lcd.setCursor(3,0);
        lcd.print("Why are you");
        lcd.setCursor(0,1);
        lcd.write(byte(2));
        lcd.write(byte(3));
        lcd.setCursor(3,1);
        lcd.print("so evil?");
    }
  }
  lcd.clear();
}

void anpassen_zeit(){
    bool quit = 0;
    int tag = uhr.getDay();
    bool numberChanged = false;
    bool lastButtonState = true;
    unsigned long lastDebounceTime;
    int debounceDelay = 50;
    lcd.home();
    lcd.blink();
    DEBUG_PRINT("quit boolean: ");
    DEBUG_PRINTLN(quit);  
    while (quit == 0){
        if(millis() - lastDebounceTime > debounceDelay){
            if(digitalRead(knopf2) != lastButtonState){
                lastButtonState = digitalRead(knopf2);
                lastDebounceTime = millis();
                if(digitalRead(knopf2) == LOW){
                    tag = (tag + 1)%7;
                    uhr.setDay(tag);
                    lcd.print(wochentag[uhr.getDay()]);
                    lcd.home();
                    DEBUG_PRINT("New Tag:");
                    DEBUG_PRINTLN(tag);
                }
            }
        }
    }
}
