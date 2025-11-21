//NOTE: MAIN BREADBORD -> BOTH players have access/are directly connected     

//#include <Wire.h>
// NOTE: internal pull up will be too slow and unreliable
// use own pull-up resistors (2.2k ohms) at SDA and SCL pins (A4, A5)
// have SDA and SCL pins on MAIN BREADBORD so they can all link up together (Arduinos and LCDs)

#include <LiquidCrystal_I2C.h>

//ALL PIN NUMBERS ARE ARBRITRARY FOR RIGHT NOW !!
#define gameSwitch 2 // on MAIN BREADBOARD
#define startButton 4 // on MAIN BREADBOARD
#define p1Action 3 //for PLAYER ONE
#define p1LED 5 //for PLAYER ONE

//mode and speed select:
#define setterDial A0 //on MAIN BREADBOARD but not used by P2

//RGB LED on MAIN BREADBOARD
#define RGB_R A1
#define RGB_G A2
#define RGB_B A3

#define empty A5 //should NEVER have anything plugged in! for random seed generation

//set up of LCD
LiquidCrystal_I2C lcdP1(0x26, 16, 2);

//global variables
int gamePower;
bool winner = false;
int gameState = 0;
int gameMode;
int level = 1;
int speedMS;
int dialVal;

int movNum = 1;
int incDec = 1;
int goalNum;

//prevention of calling interrupts within interrupts :) hahahahahahahahahahahahahaha
bool powerCheck = false;
bool penalPoint = false;

void setup() {
  //pin modes
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);
  pinMode(p1LED, OUTPUT);

  pinMode(gameSwitch, INPUT_PULLUP);
  pinMode(startButton, INPUT);
  pinMode(p1Action, INPUT);
  pinMode(setterDial, INPUT);

  //communication
  Serial.begin(9600);
  //Wire.begin(1); //1 since player 1. 2 will be player 2, LCDs will be 0x27, 0x28
  //Wire.onReceive(eventRecieved);
  //Wire.onRequest(eventRequested);
  
  //interrupt for on or off switch -- interrupt so it can be shut off whenever
  attachInterrupt(digitalPinToInterrupt(gameSwitch), gameSwitchFlipped, CHANGE);

  //interrupt by player action button
  attachInterrupt(digitalPinToInterrupt(p1Action), actionButtonPress, RISING);

  //generate random seed
  randomSeed(analogRead(empty));

  //TROUBLESHOOTING
  Serial.println("STARTING STATUS:");

  Serial.println("----I/O----");
  Serial.print("gameSwitch (Power): "); Serial.print("\t"); Serial.println(digitalRead(gameSwitch));
  Serial.print("p1LED (Winner Light): "); Serial.print("\t"); Serial.println(digitalRead(p1LED));
  Serial.print("setterDial: "); Serial.print("\t"); Serial.println(analogRead(setterDial));
  
}

void loop() {
  // checking if on or off status
  if (powerCheck == true) {
    Serial.print("On/Off: ");
    Serial.println(gamePower);
    powerCheck = false;
    powerChange();
  }
}

//turning game on and off
//restructure to flip a boolean function, go back to loop, then within the loop make sure the boolean is switched BACK to make it only a one time thing
void gameSwitchFlipped() { //INTERRUPT
  gamePower = digitalRead(gameSwitch);
  powerCheck = true;
}

void powerChange() { //called only by the loop so its #safe but now it cant power off mid game ........... cries
  if (gamePower == HIGH) {
    //turn on LCD
    lcdP1.init();
    lcdP1.display();
    lcdP1.backlight();
    //reset values
    winner = false;
    gameState = 0;
    //no need to send to P2 as they have their own independent function for on/off
    level = 1;
    gameStateCheck();
  }
  if (gamePower == LOW) {
    //turn off LCD
    lcdP1.noDisplay();
    lcdP1.noBacklight();
  }
}

void gameStateCheck() {
  //Wire.beginTransmission(2);
  //Wire.write(gameState); // sending the gameState (move)
  //Wire.endTransmission();
  delay(50);
  Serial.print("Game State: ");
  Serial.println(gameState);
  goalNum = random(1, 10); //pre-loading the goal number to give more time to send it to P2
  switch (gameState) {
    case 0: //start screen
      lcdP1.clear();
      startScreen();
      break;
    case 1: //game mode select
      lcdP1.clear();
      modeSelect();
      break;
    case 2: //manual speed set mode
      lcdP1.clear();
      levelSet();
      break;
    case 3: //manual game mode
      //goalNum will be sent to P2 upon request (after they get the gameState recieved)

      manualGame();
      break;
    case 4: //scaling game mode
      level = 1;

      scalingGame();
      break;
    case 5: //SECRET GAME MODE
      level = 1;

      lcdP1.clear();
      lcdP1.setCursor(8, 1);
      lcdP1.print(goalNum);
      lcdP1.setCursor(8, 0);
      secretMode();
      break;
  }
}

void startScreen() {
  Serial.println("Start Screen");
  lcdP1.setCursor(0, 0);
  lcdP1.print(" PRESS START");
  while(digitalRead(startButton)== LOW) {
    lcdP1.setCursor(0, 0);
    lcdP1.print(" ");
    delay(300);
    lcdP1.setCursor(0, 0);
    lcdP1.print(">");
    delay(300);
  }
  gameState = 1;
  Serial.println("Going to Mode Select");
  gameStateCheck();
}

void modeSelect() {
  Serial.print("Mode Select");
  lcdP1.setCursor(0, 0);
  lcdP1.print("Select Game Mode:");
  lcdP1.setCursor(0, 1);
  lcdP1.print(" MANUAL  SCALING"); //space to allocate for arrows

  Serial.print(digitalRead(startButton));
  
  while(digitalRead(startButton) == LOW) { //wait for confirmation via startButton push
    //reading potentiometer left or right for game mode select
    dialVal = map(analogRead(setterDial), 0, 1023, 1, 3);
    int halfSec = 0;
    Serial.println(analogRead(setterDial));
    Serial.println(dialVal);
    while((450<analogRead(setterDial))&&(analogRead(setterDial)<600)) {
      Serial.println("In SECRET MODE Zone");
      delay(500); //if dial is in the center for 3 seconds
      if((analogRead(setterDial)<450)||(analogRead(setterDial)>600)) {
        break;        
      }
      halfSec++;
      if(halfSec == 6) {
        Serial.println("SECRET MODE UNLOCKED");
        lcdP1.clear();
        for(int i = 0; i<5; i++) { //flicker for dramatic effect
          lcdP1.noBacklight();
          delay(100);
          lcdP1.backlight();
          delay(120);
        }
        lcdP1.setCursor(0,0);
        lcdP1.print("SECRET MODE:");
        lcdP1.setCursor(0, 1);
        lcdP1.print("CHAOS");
        gameMode = 3;
        dialVal = 4;
        delay(3000); //wait for player to confirm then resets back to normal
        break;
      }
    }
    if(((analogRead(setterDial)<362)||(analogRead(setterDial)>662))&&(dialVal == 3)) { //SORRY IT LOOKS SO BAD ...
      //resets back to normal if no longer in the chaos zone when it previously was
      lcdP1.clear();
      lcdP1.setCursor(0, 0);
      lcdP1.print("Pick your game mode:");
      lcdP1.setCursor(0, 1);
      lcdP1.print(" MANUAL  SCALING");       
    }
    if (dialVal == 1) { //display
      lcdP1.setCursor(8, 1);
      lcdP1.print(" ");
      lcdP1.setCursor(0,1);
      lcdP1.print(">");
      gameMode = 1;
    }
    else if (dialVal == 2) {
      lcdP1.setCursor(0,1);
      lcdP1.print(" ");
      lcdP1.setCursor(8, 1);
      lcdP1.print(">");
      gameMode = 2;
    }
    else if (dialVal == 4) {
      break;
    }
  }
  //while loop breaks once button is pressed or chaos mode is confirmed
  Serial.println("Game mode confirmed.");
  if (gameMode == 1) { //manual mode
    lcdP1.setCursor(0,1);
    lcdP1.print("/");
    gameState = 2;
    delay(350);
    Serial.println("Setting the speed");
    gameStateCheck();
    Serial.println("Speed set");
    gameState = 3;
    delay(350);
  }
  else if (gameMode == 2) {
    lcdP1.setCursor(8,1);
    lcdP1.print("/");
    gameState = 4;
    delay(350);
  }
  else if (gameMode == 3) {
    lcdP1.clear();
    lcdP1.setCursor(0,0);
    lcdP1.print("C H A O S");
    gameState = 5;
    delay(350);
  }
  gameStateCheck();
}

void levelSet() {
  lcdP1.clear();
  while(digitalRead(startButton) == LOW) { //wait for confirmation via startButton push
    level = map(analogRead(setterDial), 0, 1023, 1, 5);
    Serial.print(level);
    lcdP1.setCursor(0,0);
    lcdP1.print("Level: ");
    lcdP1.print(level);
  }
}

void gameCountdown() { //separate function to give time to the 2nd player
  lcdP1.clear();
  lcdP1.setCursor(0,0);
  lcdP1.print("Press Start");
  analogWrite(RGB_R, 255);
  analogWrite(RGB_G, 0);
  analogWrite(RGB_B, 0);

  while(digitalRead(startButton) == LOW) { //based on shared start button to let both players start simultaneously
    //
  }
  lcdP1.clear();
  lcdP1.setCursor(8,0);
  lcdP1.print("3");
  delay(1000);

  analogWrite(RGB_R, 255);
  analogWrite(RGB_G, 255);
  
  lcdP1.setCursor(8,0);
  lcdP1.print("2");
  delay(1000);

  lcdP1.setCursor(8,0);
  lcdP1.print("1");
  delay(1000);

  analogWrite(RGB_R, 0);
  analogWrite(RGB_G, 255);

  lcdP1.setCursor(8,0);
  lcdP1.print("GO!");
  lcdP1.clear();
  lcdP1.setCursor(0,0);
  lcdP1.print("Lvl ");
  lcdP1.print(level);
  delay(250);
}

void manualGame() {
  Serial.println("Counting down");
  gameCountdown();
  Serial.println("Manual Game Start");
  lcdP1.setCursor(8, 1);
  lcdP1.print(goalNum);
  lcdP1.setCursor(8, 0);
  while (winner == false) {
    if (penalPoint == true) {
      penalPoint = false;
      penalty();
    }
    if (movNum == 9) {
      incDec = -1;
    }
    if (movNum == 1) {
      incDec = 1;
    }
    speedMS = (-2.86135*log10(level)+3)*100;
    delay(speedMS);
    movNum = movNum + incDec;
    lcdP1.setCursor(8,0);
    lcdP1.print(movNum);
  }
  // winner == true when either player gets it right
  if (gameState = 6) {
    //Wire.beginTransmission(2);
    //Wire.write(9); //sending losing game state to P2
    //Wire.endTransmission();
    gameDone();
  }
  else if (gameState = 9) {
    gameOver();
  }
}

void scalingGame() {
  Serial.println("Counting down");
  gameCountdown();
  Serial.println("Scaling Game Start");
  lcdP1.setCursor(8, 1);
  lcdP1.print(goalNum);
  lcdP1.setCursor(8, 0);
  while (winner == false) {
    if (penalPoint == true) {
      penalPoint = false;
      penalty();
    }
    lcdP1.setCursor(4,0);
  	lcdP1.print(level);
    if (movNum == 9) {
      incDec = -1;
    }
    if (movNum == 1) {
      incDec = 1;
    }
    speedMS = (-2.86135*log10(level)+3)*100;
    delay(speedMS);
    movNum = movNum + incDec;
    lcdP1.setCursor(8,0);
    lcdP1.print(movNum);
  }
  if (gameState = 6) {
    //Wire.beginTransmission(2);
    //Wire.write(9); //sending losing game state to P2
    //Wire.endTransmission();
    gameDone();
  }
  else if (gameState = 9) {
    gameOver();
  }
}

void secretMode() {
  Serial.println("Counting down");
  gameCountdown();
  Serial.println("CHAOS RAAAGH");
  lcdP1.setCursor(8, 1);
  lcdP1.print(goalNum);
  lcdP1.setCursor(8, 0);
  while (winner == false) {
    if (penalPoint == true) {
      penalPoint = false;
      penalty();
    }
    lcdP1.setCursor(4,0);
  	lcdP1.print(level);
    movNum = random(1,10);
    speedMS = (-2.86135*log10(level)+3)*100;
    delay(speedMS);
    lcdP1.setCursor(8,0);
    lcdP1.print(movNum);
  }
  if (gameState = 6) {
    //Wire.beginTransmission(2);
    //Wire.write(9); //sending losing game state to P2
    //Wire.endTransmission();
    gameDone();
  }
  else if (gameState = 9) {
    gameOver();
  }
}

void penalty() {
  Serial.println("WRONG !!!!");
  lcdP1.noBacklight();
  delay(250);
  lcdP1.backlight();
  delay(250);
  lcdP1.noBacklight();
  delay(250);
  lcdP1.backlight();
}

//interrupt by player action button
void actionButtonPress() {
  Serial.println("Button Pressed");
  if (3 <= gameState <= 5) {
      actionCheck();
  }
}

void actionCheck() {
  if (movNum == goalNum) { //if correct
    Serial.println("Right");
    if (gameState == 3) { //if manual game mode
      winner = true;
      gameState = 6;
    }
    if (gameState == 4) { //if scaling
      if (level != 5) {
        level++;
      }
      else {
      winner = true;
      gameState = 6;
      }
    }
    if (gameState == 5) {
      if (level != 5) {
        level++;
      }
      else {
      winner = true;
      gameState = 6;
      }
    }
  }
  else { //if wrong
    Serial.println("LOUD INCORRECT BUZZER SOUND");
    penalPoint = true;  //change to boolean
    //goes back to gameplay functions, will need to embed calling the penalty into that
  }
}

void gameDone() {
  Serial.println("P1 Winner");
  winner = false;
  lcdP1.clear();
  lcdP1.setCursor(1, 0);
  lcdP1.print("YOU WIN!");
  while (digitalRead(startButton) == LOW) {
    //waiting for game start button to go
    digitalWrite(p1LED, 1);
    delay(300);
    digitalWrite(p1LED, 0);
    delay(300);
  }
  gameState = 0;
  lcdP1.clear();
  startScreen();
  //gameStateCheck();
  //no need to go through game state checker since the gameOver function is based on the start button press also :)
}

void gameOver() {
  Serial.println("P1 Loser");
  winner = false;
  lcdP1.clear();
  lcdP1.setCursor(1, 0);
  lcdP1.print("YOU LOSE :(");
  while (digitalRead(startButton) == LOW) {
    //waiting for game start button to go
  }
  gameState = 0;
  lcdP1.clear();
  startScreen();
}
