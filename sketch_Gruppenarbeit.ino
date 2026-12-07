//Quellcode Gruppenarbeit "Back to the roots"
//Autoren: Michele D'Auria, Adrian Eberhard, Patrizia Ellis Huber, Jan Liechti,

//Präprozessor-Anweisungen
#include <LiquidCrystal.h> //Bibliothek für LCD-Display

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

  //LiquidCrystal Variable für das LCD-Display (rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(52, 50, 48, 46, 44, 42);

  //Globale Variablen
int feuchtStand = 100; //Variable um die Zustandsänderungen zu prüfen
int feuchtMessung; //Type long(!) constraint by the map function used later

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
  //LCD-Display
  lcd.begin(16, 2);
  //Passive Buzzer
  pinMode(buzzerPin, OUTPUT);

  //Festlegen des Startzustands
  //Sensoren
  analogWrite(bodensensorPin, 0);
  analogWrite(distanzsensorPin, 0);
  //RGB LED
  analogWrite(redledPin, 0);
  analogWrite(greenledPin, 0);
  analogWrite(blueledPin, 0);
  //LCD-Display
  lcd.clear()
  //Passive Buzzer
  digitalWrite(buzzerPin, 0);
}

void loop() {

  //Ermitteln der Bodenfeuchtigkeit und umrechnen in Prozentwert
  DEBUG_PRINTLN(millis());
  feuchtMessung = analogRead(bodensensorPin);
  DEBUG_PRINT("Analog read:");
  DEBUG_PRINTLN(feuchtMessung);
  feuchtMessung = map(feuchtMessung, 0, 1023, 0, 100);
  DEBUG_PRINT("Analog converted:");
  DEBUG_PRINTLN(feuchtMessung);

  //Zustandsänderung
  if (feuchtStand == 50 && feuchtMessung == 49){
    output1(HIGH);
    output2(HIGH);
    output3(HIGH);
    feuchtStand == feuchtMessung;
  }
  else if (feuchtStand == 20 && feuchtMessung == 19){
    output1(HIGH);
    output2(HIGH);
    output3(HIGH);
    feuchtStand == feuchtMessung;
  }
  else if (feuchtStand == 10 && feuchtMessung == 9){
    output1(HIGH);
    output2(HIGH);
    output3(HIGH);
    feuchtStand == feuchtMessung;
  }
  else if (feuchtStand == 1 && feuchtMessung == 0){
    output1(HIGH);
    output2(HIGH);
    output3(HIGH);
    feuchtStand == feuchtMessung;
  }
  else if (feuchtMessung > feuchtStand){
    output1(HIGH);
    output2(HIGH);
    output3(HIGH);
    feuchtStand == feuchtMessung;
  }
  else{
    feuchtStand == feuchtMessung;
  }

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
    lcd.clear();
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
    lcd.clear(); 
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
    lcd.clear();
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
    lcd.clear();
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
    lcd.clear();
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
  delay(300000); //Bodenfeuchtigkeit wird jede 5 Minute gemessen
}
