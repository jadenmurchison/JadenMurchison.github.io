#include <LiquidCrystal_I2C.h>
#include <Wire.h>
LiquidCrystal_I2C lcd(0x27,16,2);  // set the LCD address to 0x27 for a 16 chars and 2 line display

// when setting up lcd, SDA pin goes to A4, SDL pin goes to A5
// when setting up tmp34, left side is ground, right side is voltage, middle is analog pin (A0) [will burn if polarity is messed up]

int rled = 6;
int buzz = 7;
int tmp = A0;
int tadc; // adc value from 0-1023
float vtemp; //convert adc value to voltage
float tempc; //convert voltage to temp C
int tempf; //convert voltage to temp F

void setup()
{
  Serial.begin(9600); //initialize serial moniter
  lcd.init();  // initialize the lcd 
  lcd.backlight();

  pinMode(rled, OUTPUT);
  pinMode(buzz, OUTPUT);

}

void loop()
{
  int tadc = analogRead(tmp);
  float vtemp = tadc * (5.0 / 1023.0);
  float tempc = 100*(vtemp - 0.5);
  tempf = int((tempc * 9.0/5.0) + 32);
  Serial.print("temp in c: ");
  Serial.println(tempc);
  Serial.print("temp in f: ");
  Serial.println(tempf);
  lcd.setCursor(0,0); // set at first character, first line
  lcd.print("Temp in C:");
  lcd.print(tempc); 
  lcd.setCursor(0,1); // set at first character, second line
  lcd.print("Temp in F:");
  lcd.print(tempf); 

   if (tempf <= 80 || tempf >= 90)
  {
    digitalWrite(rled,HIGH);
    // digitalWrite(buzz,HIGH);
    tone(buzz, 2000); 
  }
  else
  {
    digitalWrite(rled,LOW);
    // digitalWrite(buzz,LOW);
    noTone(buzz);
  }
  delay(1000);

}