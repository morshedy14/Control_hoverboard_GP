

// *******************************************************************
//  Arduino Nano 5V example code
//  for   https://github.com/EmanuelFeru/hoverboard-firmware-hack-FOC
//
//  Copyright (C) 2019-2020 Emanuel FERU <aerdronix@gmail.com>
//
// *******************************************************************
// INFO:
// • This sketch uses the the Serial Software interface to communicate and send commands to the hoverboard
// • The built-in (HW) Serial interface is used for debugging and visualization. In case the debugging is not needed,
//   it is recommended to use the built-in Serial interface for full speed perfomace.
// • The data packaging includes a Start Frame, checksum, and re-syncronization capability for reliable communication
// 
// The code starts with zero speed and moves towards +
//
// CONFIGURATION on the hoverboard side in config.h:
// • Option 1: Serial on Right Sensor cable (short wired cable) - recommended, since the USART3 pins are 5V tolerant.
//   #define CONTROL_SERIAL_USART3
//   #define FEEDBACK_SERIAL_USART3
//   // #define DEBUG_SERIAL_USART3
// • Option 2: Serial on Left Sensor cable (long wired cable) - use only with 3.3V devices! The USART2 pins are not 5V tolerant!
//   #define CONTROL_SERIAL_USART2
//   #define FEEDBACK_SERIAL_USART2
//   // #define DEBUG_SERIAL_USART2
// *******************************************************************

// ########################## DEFINES ##########################
#define HOVER_SERIAL_BAUD   115200      // [-] Baud rate for HoverSerial (used to communicate with the hoverboard)
#define SERIAL_BAUD         9600      // [-] Baud rate for built-in Serial (used for the Serial Monitor)
#define START_FRAME         0xABCD     	// [-] Start frme definition for reliable serial communication
#define TIME_SEND           100         // [ms] Sending time interval
#define SPEED_MAX      200         // [-] Maximum speed for testing
#define SPEED_STEP 50                   // [-] Speed step
 
//#define DEBUG_RX                        // [-] Debug received data. Prints all bytes to serial (comment-out to disable)

#include <SoftwareSerial.h>
SoftwareSerial HoverSerial(2,3);        // RX, TX

// Global variables
uint8_t idx = 0;                        // Index for new data pointer
uint16_t bufStartFrame;                 // Buffer Start Frame
byte *p;                                // Pointer declaration for the new received data
byte incomingByte;
byte incomingBytePrev;

typedef struct{
   uint16_t start;
   int16_t  steer;
   int16_t  speed;
   uint16_t checksum;
} SerialCommand;
SerialCommand Command;

typedef struct{
   uint16_t start;
   int16_t  cmd1;
   int16_t  cmd2;
   int16_t  speedR_meas;
   int16_t  speedL_meas;
   int16_t  batVoltage;
   int16_t  boardTemp;
   uint16_t cmdLed;
   
   uint16_t checksum;
} SerialFeedback;
SerialFeedback Feedback;
SerialFeedback NewFeedback;
////////////////////////////
char data = 's';
char prev_data = 's';
int SPEED = 0;
int STEER = 0;
int counter =0;
// ########################## SETUP ##########################
void setup() 
{
  Serial.begin(SERIAL_BAUD);
  Serial.println("Hoverboard Serial v1.0");

  HoverSerial.begin(HOVER_SERIAL_BAUD);
  pinMode(LED_BUILTIN, OUTPUT);
  
}

// ########################## SEND ##########################
void Send(int16_t uSteer, int16_t uSpeed)
{
  // Create command
  Command.start    = (uint16_t)START_FRAME;
  Command.steer    = (int16_t)uSteer;
  Command.speed    = (int16_t)uSpeed;
  Command.checksum = (uint16_t)(Command.start ^ Command.steer ^ Command.speed);

  // Write to Serial
  HoverSerial.write((uint8_t *) &Command, sizeof(Command)); 
}

// ########################## RECEIVE ##########################
void Receive()
{
    // Check for new data availability in the Serial buffer
    if (HoverSerial.available()) {
        incomingByte 	  = HoverSerial.read();                                   // Read the incoming byte
        bufStartFrame	= ((uint16_t)(incomingByte) << 8) | incomingBytePrev;       // Construct the start frame
    }
    else {
        return;
    }

  // If DEBUG_RX is defined print all incoming bytes
  #ifdef DEBUG_RX
        Serial.println(incomingByte);
        return;
    #endif

    // Copy received data
    if (bufStartFrame == START_FRAME) {	                    // Initialize if new data is detected
        p       = (byte *)&NewFeedback;f
        *p++    = incomingBytePrev;
        *p++    = incomingByte;
        idx     = 2;	
    } else if (idx >= 2 && idx < sizeof(SerialFeedback)) {  // Save the new received data
        *p++    = incomingByte; 
        idx++;
    }	
    
    // Check if we reached the end of the package
    if (idx == sizeof(SerialFeedback)) {
        uint16_t checksum;
        checksum = (uint16_t)(NewFeedback.start ^ NewFeedback.cmd1 ^ NewFeedback.cmd2 ^ NewFeedback.speedR_meas ^ NewFeedback.speedL_meas
                            ^ NewFeedback.batVoltage ^ NewFeedback.boardTemp ^ NewFeedback.cmdLed);

        // Check validity of the new data
        if (NewFeedback.start == START_FRAME && checksum == NewFeedback.checksum) {
            // Copy the new data
            memcpy(&Feedback, &NewFeedback, sizeof(SerialFeedback));

            // Print data to built-in Serial
//            Serial.print("1: ");   Serial.print(Feedback.cmd1);
//            Serial.print(" 2: ");  Serial.print(Feedback.cmd2);
//            Serial.print(" 3: ");  Serial.print(Feedback.speedR_meas);
//            Serial.print(" 4: ");  Serial.print(Feedback.speedL_meas);
//            Serial.print(" 5: ");  Serial.print(Feedback.batVoltage);
//            Serial.print(" 6: ");  Serial.print(Feedback.boardTemp);
//            Serial.print(" 7: ");  Serial.println(Feedback.cmdLed);
        } else {
          Serial.println("Non-valid data skipped");
        }
        idx = 0;    // Reset the index (it prevents to enter in this if condition in the next cycle)
    }

    // Update previous states
    incomingBytePrev = incomingByte;
}

// ########################## LOOP ##########################

unsigned long iTimeSend = 0;
int iTest = 0;
int iStep = SPEED_STEP;

void loop(void)
{ 
  unsigned long timeNow = millis();
   
  // Check for new received data
 Receive();

  // Send commands
if (iTimeSend > timeNow) return;
 iTimeSend = timeNow + TIME_SEND;
 motion();
// Send(0,400);

  // Blink the LED
  digitalWrite(LED_BUILTIN, (timeNow%2000)<1000);

}


//////////////////// Stop Function //////////////////////////////////////
void stop(int step_speed){
  
  if (STEER > 0 ){
    STEER -= step_speed ;
    }else if (STEER < 0){
      STEER += step_speed;
      }
      
    if (SPEED > 0 ){
    SPEED -= step_speed ;
    }else if (SPEED < 0){
      SPEED += step_speed;
      }
  }
///////////////////////////////////////////////////////////////////////

/////////////////////////Motion Function///////////////////////////////
void motion(){
  if (Serial.available()) {
        data  = Serial.read();                                   // Read the incoming byte
      }

      if(data != 'f' && data != 'l' && data != 'r' && data != 'b' && data != 's')
        data = prev_data;
  //joystick();
  Serial.println(data);
  Serial.print("SPEED = ");
  Serial.print(SPEED);
  Serial.print(" ,STEER = ");
  Serial.println(STEER);
  
  if (data == 'f' || prev_data == 'F') {
//    Serial.println("forward");
    if(prev_data != 'f'){
      prev_data = 'F';
      stop(SPEED_STEP);
      Send(STEER, SPEED);
      if (STEER ==0 && SPEED ==0){
      prev_data = 'f';
      }
      
    }
    else{
    SPEED -= SPEED_STEP;
    if(SPEED > -SPEED_MAX){
    Send(STEER, SPEED);
    }
    else{
      SPEED = -SPEED_MAX;
      Send(STEER, SPEED); 
      }
    }
   }
  //else if (data == 'r') {Serial.println("right");Send(-300,0);prev_data='r';}
  else   if (data == 'r' || prev_data == 'R') {
//    Serial.println("Right");
    
    if(prev_data != 'r'){
      prev_data = 'R';
      stop(SPEED_STEP);
      Send(STEER, SPEED);
      if (STEER ==0 && SPEED ==0){
      prev_data = 'r';
      counter =0;
      }
      
    }
    
    else{ 
      STEER = -400;
      SPEED = -200;
      Send(STEER,SPEED);
//    SPEED -= SPEED_STEP;
//    
//    counter++;
//    if(counter <= 5){
//    SPEED = -200;
//    STEER = 0;
//    Send(STEER,SPEED);
//    }
//    else{
//      SPEED = -SPEED_MAX;
//      STEER = 300;
//      Send(STEER, SPEED);
//      }
     }

  }
  //else if (data == 'l') {Serial.println("left");Send(300, 0);prev_data='l';}
  else if (data == 'l' || prev_data == 'L') {
//    Serial.println("Left");
    
    if(prev_data != 'l'){
      prev_data = 'L';
      stop(SPEED_STEP);
      Send(STEER, SPEED);
      if (STEER ==0 && SPEED ==0){
      prev_data = 'l';
      }
      
    }
    
    else{
    STEER = 400;
    SPEED = -200;
    Send(STEER,SPEED);
//   STEER += 50;
//    if(STEER < 450){
//    Send(STEER, 50);
//    }
//    else{
//      STEER = 450;
//      Send(STEER, 250);
//      }
//   
   }
  }
  //else if (data == 'b') {Serial.println("back");Send(0,-300);prev_data='b';}
   else if (data == 'b' || prev_data == 'B') {
//    Serial.println("Backward");
    
    if(prev_data != 'b'){
      prev_data = 'B';
      stop(SPEED_STEP);
      Send(STEER, SPEED);
      if (STEER ==0 && SPEED ==0){
      prev_data = 'b';
      }
      
    }
    else{
    SPEED += SPEED_STEP;
    if(SPEED <  SPEED_MAX){
    Send(STEER, SPEED);
    }
    else{
      SPEED = SPEED_MAX;
      Send(STEER, SPEED);
      }
    }
   
   }
  //else if (data == 's') {Serial.println("stop:");SPEED = 0; Send(0,0);prev_data='s';}
  else if (data == 's'){
    
    stop(SPEED_STEP);
    
    Send(STEER,SPEED);
    prev_data='s';
    
    }
   
  }
////////////////////////////////////////////////////////////////////////////

/*
void joystick(){
   xValue = analogRead(A0);
   yValue = analogRead(A1);
  
     if (xValue >= 520 && xValue <= 1024)    //Forward 
   {
//      Serial.println("Forward:");
      data = 'f';
   }
   else if (xValue >= 505 && xValue <= 520 && yValue >= 520 && yValue <= 1024)    //Right 
   {
//     Serial.println("Right");
     data = 'r';
   }
 
   else if (xValue >= 505 && xValue <= 520 && yValue >= 0 && yValue <= 505)    //Left 
   {    
//     Serial.println("Left");
     data = 'l';
   }
 
   else if (xValue >= 0 && xValue <= 20)   //Backward
   {
//     Serial.println("Backward");
     data = 'b'; 
   }
 
   else   //Stop 
   {
//     Serial.println("Stop");
     data = 's';
   }  
}
 
*/
// ########################## END ##########################  
