//Quellcode Gruppenarbeit "Back to the roots"
//Autor: Michele D'Auria

//Preprocessor
#include <LiquidCrystal.h> //Library for LCD-Display
#include <StaticThreadController.h>  //Library for Multithreading : https://github.com/ivanseidel/ArduinoThread
#include <Thread.h>  //Library for Multithreading
#include <ThreadController.h>  //Library for Multithreading
#include <RTClib.h>  //Library for RTC : https://github.com/adafruit/RTClib/tree/master
#include <DHT.h>  //Library for Temperatur and air humidity sensor: https://github.com/adafruit/DHT-sensor-library/tree/master
#include <pitches.h>  //Header file with pitches for buzzer
#include "LcdCustomEmojis.h"  //Header file for the emojis

//Symbolic constants, global Variables
    //Debug Configuration
#define DEBUG
#ifdef DEBUG
#define DEBUG_PRINTLN(x) Serial.println(x)
#define DEBUG_PRINT(x) Serial.print(x)
#else
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINT(x)
#endif
    //Sensor
#define soilMoisturePin 0 //Analog
#define distanzsensorPin 1 //Analog
    //RGB LED
#define redledPin 2
#define greenledPin 3
#define blueledPin 4
    //Buzzer
#define buzzerPin 7
#define REST 0
    //Button
#define button1 8
#define button2 9
    //Temperatur and air humidity sensor
#define dhtPin 10
#define dhtType DHT11

  //LiquidCrystal Objekt für das LCD-Display (rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(52, 50, 48, 46, 44, 42);
  //Threads Objekt
Thread bodensensorThread = Thread();
Thread sound_neverGiveYouUpThread = Thread();
  //RTC Objekt
RTC_DS1307 rtc;
  //DHT OBjekt
DHT dht(dhtPin, dhtType);

  //Globale Variablen
int feuchtStand = 100; //Variable um die Zustandsänderungen zu prüfen
int feuchtMessung = 1000; //Type long(!) constraint by the map function used later
const int bodenTrocken = 520;
const int bodenNass = 260;
//const int SOIL_SAMPLES = 16;                  // Mittelwert gegen Rauschen??
const unsigned long bodenInterval = 20000; //900000;  //Dauer zwischen zwei Messungen der Bodenfeuchtigkeit (15 minutes)
const unsigned long soundInterval = 40000; //3600000; //Dauer zwischen zwei Never Gonna Give You Up (1 hour)
unsigned long vergangeneZeit;  //Für kurze Anzeige ohne delay()
const int bodenfeuchtigkeitAnzeigeDauer = 2500;  //Dauer der Anzeige Bodenfeuchtigkeit !! muss kleiner als bodenInterval sein
unsigned long knopfStartZeit;
long langerDruck = 3000;
bool buttonPushed = false;
bool langerDruckAktiv = false;
int screenNumber = 0;
//RTC Variable
DateTime now;
//Pointers
int * ptrFeuchtStand = &feuchtStand;

  //Wochentag-Array
char wochentag [7][3] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};


//Funktionsprototypen
void wrapper(); //wrapper-Funktion: Thread funktioniert nur mit callback-Funktionen ohne args
int measure_soilHumidity();  //nicht wirklich nötig, weil die Funktion erst nach der Funktion wrapper aufgerufen wird
void screen_soilHumidityChange(int * ptrFeuchtStand);
void configure_dateTime();  //Funktion zur Anpassung des Datums und der Uhr
void screen_dateTime();  //Funktion für die Anzeige vom Datum/von der Zeit
bool digitalReadDebounced(int pinNumber);  //Alternative zur Funktion DigitalRead
void add_one_time_unit(int position);  //Funktion zur Einstellung des Datums/der Zeit
void screen_airTempHumidity(); // Funktion für die Anzeige von der Temperatur und Luftfeuchtigkeit

//Setup Funktion
void setup() {

  //Initial setup (Serial, PinMode, etc.)
  //Init Serial
  Serial.begin(9600);
  //Sensoren
  pinMode(soilMoisturePin, INPUT);
  pinMode(distanzsensorPin, INPUT);
  //RGB LED
  pinMode(redledPin, OUTPUT);
  pinMode(greenledPin, OUTPUT);
  pinMode(blueledPin, OUTPUT);
  //Passive Buzzer
  pinMode(buzzerPin, OUTPUT);
  //Knopf
  pinMode(button1, INPUT_PULLUP);
  pinMode(button2, INPUT_PULLUP);
  //LCD-Display
  lcd.begin(16, 2);
  //Temperatur- und Luftfeuchtigkeitssensor
  pinMode(dhtPin, INPUT);
  dht.begin();

  //Setup Bondensensor Thread
  bodensensorThread.setInterval(bodenInterval);
  bodensensorThread.onRun(wrapper);

  //Setup sound_neverGiveYouUpThread
  sound_neverGiveYouUpThread.setInterval(soundInterval);
  sound_neverGiveYouUpThread.onRun(sound_neverGiveYouUp);

  //Setup Uhr
  if (! rtc.begin()) {  //Prüft die Verbindung mit RTC Module
    lcd.print("No RTC found");  
    while (1) delay(10);
  }

  if (! rtc.isrunning()) {
    // When time needs to be set on a new device, or after a power loss, this line sets the RTC with an explicit date & time:
    rtc.adjust(DateTime(2027, 1, 1, 8, 0, 0));
  }

  //Festlegen des Startzustands
  //Sensoren
  analogWrite(soilMoisturePin, 0);
  analogWrite(distanzsensorPin, 0);
  //RGB LED
  analogWrite(redledPin, 0);
  analogWrite(greenledPin, 0);
  analogWrite(blueledPin, 0);
  //Knopf
  digitalWrite(button1, HIGH);
  digitalWrite(button2, HIGH);
  //LCD-Display
  lcd.clear();
  lcd.createChar(7, degreeSymbol);  //Save degree symbol in slot 8 of LCD's memory
  //Passive Buzzer
  digitalWrite(buzzerPin, LOW);
}

void loop() {

  //Update time object
  now = rtc.now();

  //Check if button1 is pushed long or shortly
  if(digitalRead(button1) == LOW){  //button1 is pushed
    if(buttonPushed == false){  //button was not pushed before (change of state)
        //button is pushed
        DEBUG_PRINTLN("Loop: setting buttonPushed to true.");
        buttonPushed = true;
        knopfStartZeit = millis();
    }
    if((millis() - knopfStartZeit > langerDruck) && (langerDruckAktiv == false)){
        if(screenNumber == 0){
            DEBUG_PRINTLN("Langer Druck. Enter Config Mode");
            DEBUG_PRINTLN("Loop: setting langerDruckAktiv to true.");
            langerDruckAktiv = true;
            DEBUG_PRINTLN("Loop: starting configure_dateTime.");
            configure_dateTime();
            DEBUG_PRINTLN("Loop: ending configure_dateTime.");
        }
    }
  }
  else{
    if (buttonPushed == true){
        if(langerDruckAktiv == true){
            DEBUG_PRINTLN("Loop: setting langerDruckAktiv to false.");
            langerDruckAktiv = false; //Reset den langerDruckAktiv-Variabel
        }
        else{
            DEBUG_PRINTLN("Kurzer Druck. Change screen");
            lcd.clear();
            screenNumber = (screenNumber + 1)%3;
        }
    DEBUG_PRINTLN("Loop: setting kopfGedrueckt to false.");    
    buttonPushed = false;  //Reset den Knopf
    }
  }

  switch(screenNumber){
      case 0:{
          screen_dateTime();
          break;
      }
      case 1:{
          screen_airTempHumidity();
          break;
      }
      case 2:{
          screen_soilHumidity();
      }
  }

  //Messen der Bodenfeuchtigkeit
  if(bodensensorThread.shouldRun()){
    vergangeneZeit = millis();
    DEBUG_PRINTLN("Vergangene Zeit: ");
    DEBUG_PRINT(vergangeneZeit);
    bodensensorThread.run();
  }



}

void wrapper(){
    //Wrapper function for the Thread, because the Thread can not have a function with an argument. No input. No output.
    feuchtMessung = measure_soilHumidity();
    screen_soilHumidityChange(&feuchtStand);
}

int measure_soilHumidity(){
    //Funtion to measure the soil humidity. Input: pointer to the variable feuchtMessung. No input. Output: measured value
    //BEGIN FUNCTION MEASURE_SOILHUMIDITY

  int messwert;

  DEBUG_PRINTLN(millis());
  messwert = analogRead(soilMoisturePin);  //Analog measure of the soil humidity
  DEBUG_PRINT("Analog read:");
  DEBUG_PRINTLN(messwert);
  messwert =  map(messwert, bodenNass, bodenTrocken, 0, 100);  //Conversion to percent
  DEBUG_PRINT("Analog converted:");
  DEBUG_PRINTLN(messwert);

  //END FUNCTION MEASURE_SOILHUMIDITY
  return messwert;
}

void configure_dateTime(){
    //Funktion zur Einstellung des Datums/der Zeit. Wird mit einem langen Druck auf *button1* aktiviert bzw. beendet. Mit kurzem Druck auf *button2* wird das Datum bzw. die Zeit angepasst.
    DEBUG_PRINTLN("ANFANG DER FUNKTION CONFIGURE_DATETIME.");
    bool quit = 0;
    int item = 0;  // 0 = Tag, 1 = Monat, 2 = Jahr, 3 = Stunde, 4 = Minute, 5 = Sekunde

    unsigned long knopfStartZeit;
    long langerDruck = 3000;
    bool button1Gedrueckt = true;
    bool button2Gedrueckt = false;
    bool langerDruckAktiv = true;

    lcd.setCursor(5,0);
    lcd.blink();

    do{
        //Prüft, ob button1 lang oder kurz gedrückt wird
        if(digitalRead(button1) == LOW){  //Knopf wird gedrückt
            if(button1Gedrueckt == false){  //Knopf war vorher nicht gedrückt (change of state)
                DEBUG_PRINTLN("button1 wird gedrückt (Setting kopfGedrueckt to true).");
                button1Gedrueckt = true;
                knopfStartZeit = millis();
            }
            if((millis() - knopfStartZeit > langerDruck) && (langerDruckAktiv == false)){
                DEBUG_PRINTLN("button1 wird lang gedrückt. ENDE DER FUNKTION configure_dateTime.");
                langerDruckAktiv = true;
                lcd.noBlink();
                return;
            }
        }
        else{
            if (button1Gedrueckt == true){
                if(langerDruckAktiv == true){
                    DEBUG_PRINTLN("button1 wird nach langem Druck losgelassen. (Setting langerDruckAktiv to false).");
                    langerDruckAktiv = false; //Reset den langerDruckAktiv-Variabel
                }
                else{
                    DEBUG_PRINTLN("button1 wurde kurz gedrückt. Item +1");
                    item = (item + 1)%6;
                    DEBUG_PRINT("Case: ");
                    DEBUG_PRINTLN(item);
                }
                DEBUG_PRINTLN("button1 wurde losgelassen. Rücksetzen der Variabel (Setting buttonPushed to false).");
                button1Gedrueckt = false;  //Reset den Knopf
            }
        }
        switch(item){
            case 0:{
                DEBUG_PRINTLN("Switch case 0. = day");
                lcd.setCursor(5,0);  //Set cursor to day
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(2);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
            case 1:{
                DEBUG_PRINTLN("Switch case 1. = month");
                lcd.setCursor(8,0);  //set cursor to month
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(1);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
            case 2:{
                DEBUG_PRINTLN("Switch case 2. = year");
                lcd.setCursor(13,0);  //Set cursor to year
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(0);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
            case 3:{
                DEBUG_PRINTLN("Switch case 3 = hour.");
                lcd.setCursor(1,1);  //Set cursor to hour
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(3);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
            case 4:{
                DEBUG_PRINTLN("Switch case 4 = minutes.");
                lcd.setCursor(4,1);  //Set cursor to minutes
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(4);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
            case 5:{
                DEBUG_PRINTLN("Switch case 5 = seconds.");
                lcd.setCursor(7,1);  //Set cursor to seconds
                if(digitalReadDebounced(button2) == LOW){
                    if (button2Gedrueckt == false){
                        DEBUG_PRINTLN("button2 wird gedrückt. Datum wird um 1 erhöht.");
                        add_one_time_unit(5);
                        lcd.clear();
                        screen_dateTime();
                        button2Gedrueckt = true;
                    }
                }
                else{
                    button2Gedrueckt = false;
                }
                break;
            }
        }
    }while(quit == 0);
}

void add_one_time_unit(int position){    
    //Funktion um das Datum, den Monat, die Stunde, die Minute, die Sekunde um 1 zu erhöhen. Input: position of the element to change (0=year, 1=month, 2=day, 3=hour, 4=minute, 5=second). No output.
    DEBUG_PRINTLN("ANFANG DER FUNKTION ADD_ONE_TIME_UNIT.");

    int updatedItem;
    uint16_t args[6] = {now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second()};

    switch(position){
        case 0:{
            DEBUG_PRINTLN("Add one year.");
            if(args[position] == 99){
                updatedItem = 0;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
            }
        case 1:{
            DEBUG_PRINTLN("Add one month.");
            if(args[position] == 12){
                updatedItem = 1;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
        }
        case 2:{
            DEBUG_PRINTLN("Add one day.");
            if(args[position] == 31){
                updatedItem = 1;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
        }
        case 3:{
            DEBUG_PRINTLN("Add one hour.");
            if(args[position] == 23){
                updatedItem = 0;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
        }
        case 4:{
            DEBUG_PRINTLN("Add one minute.");
            if(args[position] == 59){
                updatedItem = 0;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
        }
        case 5:{
            DEBUG_PRINTLN("Add one second.");
            if(args[position] == 59){
                updatedItem = 0;
            }
            else{
                updatedItem = args[position] + 1;
            }           
            break;
        }
    }
    
    args[position] = updatedItem;

    rtc.adjust(DateTime(args[0], args[1], args[2], args[3], args[4], args[5]));  //Updating RTC
    now = rtc.now();  //Updating now object

    DEBUG_PRINTLN("ENDE DER FUNKTION ADD_ONE_TIME_UNIT.");
}

bool digitalReadDebounced(int pinNumber){
    //Alternative to DigitalRead that takes into account bouncing of buttons.

    unsigned long startTime;
    int debounceDelay = 50;
    
    startTime = millis();

    while(millis() - startTime < debounceDelay){
        continue;
    }
    return digitalRead(pinNumber);
}

    //Screen functions
void screen_soilHumidityChange(int * ptrFeuchtStand){
    //Setup for the screen "Soil humidity change". 
  lcd.clear();
  if (*ptrFeuchtStand < feuchtMessung){
        sound_pacman();
        *ptrFeuchtStand = feuchtMessung;
    }
  else{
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
            DEBUG_PRINTLN(millis());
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
            if(sound_neverGiveYouUpThread.shouldRun()){
                DEBUG_PRINTLN(millis());
                sound_neverGiveYouUpThread.run();
            }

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
  *ptrFeuchtStand = feuchtMessung;
}

void screen_dateTime(){
    //Setup for the screen "Date and Time". No input. No output.

  lcd.home();
  lcd.print(wochentag[now.dayOfTheWeek()]);
  lcd.print(", ");
  if(now.day() < 10){
    lcd.print("0");
  }
  lcd.print(now.day());
  lcd.print(".");
  if(now.month() < 10){
    lcd.print("0");
  }
  lcd.print(now.month());
  lcd.print(".");
  lcd.print(now.year());
  lcd.setCursor(0,1);
  if(now.hour() < 10){
    lcd.print("0");
  }
  lcd.setCursor(4,1);
  lcd.print(now.hour());
  lcd.print(":");
  if(now.minute() < 10){
    lcd.print("0");
  }
  lcd.print(now.minute());
  lcd.print(":");
  if(now.second() < 10){
    lcd.print("0");
  }
  lcd.print(now.second());
}

void screen_airTempHumidity(){
    //Setup for the screen "Temperature and air humidity". No input. No output.
  
  lcd.home();
  lcd.print("Temp.:");
  lcd.setCursor(7,0);
  lcd.print(dht.readTemperature());  //Read Temperature
  lcd.write(byte(7));
  lcd.print("C");
  lcd.setCursor(0,1);
  lcd.print("Air hum.:");
  lcd.setCursor(10,1);
  lcd.print((int)dht.readHumidity());  //Read humidity. Explicit type conversion float to int
  lcd.print("%");
}

void screen_soilHumidity(){
    //Setup for the screen "Soil humidity". No input. No output.
    
  //measure_soilHumidity(&feuchtMessung);

  lcd.home();
  lcd.print("Soil hum.:");
  lcd.setCursor(11,0);
  lcd.print(feuchtMessung);
  sound_happyBirthday();
}

    //Sound functions
void sound_neverGiveYouUp(){
  //https://github.com/MoriancumerSouza/arduino-buzzer-songs
  //Played once an hour when soil humidity is between 19% and 10%

  int tempo = 114;


  // notes of the moledy followed by the duration.
  // a 4 means a quarter note, 8 an eighteenth , 16 sixteenth, so on
  // !!negative numbers are used to represent dotted notes,
  // so -4 means a dotted quarter note, that is, a quarter plus an eighteenth!!
  int melody[] = {

  // Never Gonna Give You Up - Rick Astley
  // Score available at https://musescore.com/chlorondria_5/never-gonna-give-you-up_alto-sax
  // Arranged by Chlorondria
   

  NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16,
  NOTE_FS5,-8, NOTE_FS5,-8, NOTE_E5,-4, NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16,

  NOTE_E5,-8, NOTE_E5,-8, NOTE_D5,-8, NOTE_CS5,16, NOTE_B4,-8, NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16, //18
  NOTE_D5,4, NOTE_E5,8, NOTE_CS5,-8, NOTE_B4,16, NOTE_A4,8, NOTE_A4,8, NOTE_A4,8, 
  NOTE_E5,4, NOTE_D5,2, NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16,
  NOTE_FS5,-8, NOTE_FS5,-8, NOTE_E5,-4, NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16,
  NOTE_A5,4, NOTE_CS5,8, NOTE_D5,-8, NOTE_CS5,16, NOTE_B4,8, NOTE_A4,16, NOTE_B4,16, NOTE_D5,16, NOTE_B4,16,

  NOTE_D5,4, NOTE_E5,8, NOTE_CS5,-8, NOTE_B4,16, NOTE_A4,4, NOTE_A4,8,  //23
  NOTE_E5,4, NOTE_D5,2, REST,4,
  };

  // sizeof gives the number of bytes, each int value is composed of two bytes (16 bits)
  // there are two values per note (pitch and duration), so for each note there are four bytes
  int notes = sizeof(melody) / sizeof(melody[0]) / 2;

  // this calculates the duration of a whole note in ms
  int wholenote = (60000 * 4) / tempo;

  int divider = 0, noteDuration = 0;


  // iterate over the notes of the melody.
  // Remember, the array is twice the number of notes (notes + durations)
  for (int thisNote = 0; thisNote < notes * 2; thisNote = thisNote + 2){

    // calculates the duration of each note
    divider = melody[thisNote + 1];
    if (divider > 0) {
      // regular note, just proceed
      noteDuration = (wholenote) / divider;
    } else if (divider < 0) {
      // dotted notes are represented with negative durations!!
      noteDuration = (wholenote) / abs(divider);
      noteDuration *= 1.5; // increases the duration in half for dotted notes
    }

    // we only play the note for 90% of the duration, leaving 10% as a pause
    tone(buzzerPin, melody[thisNote], noteDuration * 0.9);

    // Wait for the specief duration before playing the next note.
    delay(noteDuration);

    // stop the waveform generation before the next note.
    noTone(buzzerPin);
  }
}

void sound_pacman(){
    //https://projecthub.arduino.cc/tmekinyan/playing-popular-songs-with-arduino-and-a-buzzer-546f4a
    //Played when the plant has been watered

    int melody[] = {
    NOTE_B4, NOTE_B5, NOTE_FS5, NOTE_DS5,
    NOTE_B5, NOTE_FS5, NOTE_DS5, NOTE_C5,
    NOTE_C6, NOTE_G6, NOTE_E6, NOTE_C6, NOTE_G6, NOTE_E6,
    
    NOTE_B4, NOTE_B5, NOTE_FS5, NOTE_DS5, NOTE_B5,
    NOTE_FS5, NOTE_DS5, NOTE_DS5, NOTE_E5, NOTE_F5,
    NOTE_F5, NOTE_FS5, NOTE_G5, NOTE_G5, NOTE_GS5, NOTE_A5, NOTE_B5
    };

    int durations[] = {
    16, 16, 16, 16,
    32, 16, 8, 16,
    16, 16, 16, 32, 16, 8,
    
    16, 16, 16, 16, 32,
    16, 8, 32, 32, 32,
    32, 32, 32, 32, 32, 16, 8
    };

  int size = sizeof(durations) / sizeof(int);

  for (int note = 0; note < size; note++) {
    //to calculate the note duration, take one second divided by the note type.
    //e.g. quarter note = 1000 / 4, eighth note = 1000/8, etc.
    int duration = 1000 / durations[note];
    tone(buzzerPin, melody[note], duration);

    //to distinguish the notes, set a minimum time between them.
    //the note's duration + 30% seems to work well:
    int pauseBetweenNotes = duration * 1.30;
    delay(pauseBetweenNotes);
    
    //stop the tone playing:
    noTone(buzzerPin);
  }
}

void sound_merryChristmas(){
    //https://projecthub.arduino.cc/tmekinyan/playing-popular-songs-with-arduino-and-a-buzzer-546f4a
    int melody[] = {
  NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_G5, NOTE_C5, NOTE_D5,
  NOTE_E5,
  NOTE_F5, NOTE_F5, NOTE_F5, NOTE_F5,
  NOTE_F5, NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_D5, NOTE_D5, NOTE_E5,
  NOTE_D5, NOTE_G5
    };

    int durations[] = {
  8, 8, 4,
  8, 8, 4,
  8, 8, 8, 8,
  2,
  8, 8, 8, 8,
  8, 8, 8, 16, 16,
  8, 8, 8, 8,
  4, 4
    };

  int size = sizeof(durations) / sizeof(int);

  for (int note = 0; note < size; note++) {
    //to calculate the note duration, take one second divided by the note type.
    //e.g. quarter note = 1000 / 4, eighth note = 1000/8, etc.
    int duration = 1000 / durations[note];
    tone(buzzerPin, melody[note], duration);

    //to distinguish the notes, set a minimum time between them.
    //the note's duration + 30% seems to work well:
    int pauseBetweenNotes = duration * 1.30;
    delay(pauseBetweenNotes);
    
    //stop the tone playing:
    noTone(buzzerPin);
  }
}

void sound_happyBirthday(){
    int melody[] = {
  NOTE_C4, NOTE_C4, 
  NOTE_D4, NOTE_C4, NOTE_F4,
  NOTE_E4, NOTE_C4, NOTE_C4, 
  NOTE_D4, NOTE_C4, NOTE_G4,
  NOTE_F4, NOTE_C4, NOTE_C4,
  
  NOTE_C5, NOTE_A4, NOTE_F4, 
  NOTE_E4, NOTE_D4, NOTE_AS4, NOTE_AS4,
  NOTE_A4, NOTE_F4, NOTE_G4,
  NOTE_F4
    };

    int durations[] = {
  4, 8, 
  4, 4, 4,
  2, 4, 8, 
  4, 4, 4,
  2, 4, 8,
  
  4, 4, 4, 
  4, 4, 4, 8,
  4, 4, 4,
  2
    }; 

  int size = sizeof(durations) / sizeof(int);

  for (int note = 0; note < size; note++) {
    //to calculate the note duration, take one second divided by the note type.
    //e.g. quarter note = 1000 / 4, eighth note = 1000/8, etc.
    int duration = 1000 / durations[note];
    tone(buzzerPin, melody[note], duration);

    //to distinguish the notes, set a minimum time between them.
    //the note's duration + 30% seems to work well:
    int pauseBetweenNotes = duration * 1.30;
    delay(pauseBetweenNotes);
    
    //stop the tone playing:
    noTone(buzzerPin);
  }

}
