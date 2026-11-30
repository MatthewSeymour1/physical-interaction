const int led = 5; // Led positive terminal to the digital pin 9.              
const int sensor = D0; // signal pin of sensor to digital pin 5.                         
int val = LOW;                 

void  setup() { // Void setup is ran only once after each powerup or reset of the Arduino  board.
  Serial.begin(9600); 
  pinMode(led, OUTPUT); // Led is determined as an output here.    
  pinMode(sensor, INPUT); // PIR motion sensor is determined is an input here. 
  delay(60000);
}

void loop(){ // Void loop is ran over and  over and consists of the main program.
  val = digitalRead(sensor);   
  Serial.println(val);
  // if  (val == HIGH) {           
  //   digitalWrite(led, HIGH);   
  //   delay(500);  // Delay of led is 500             
  // } 
  // else {
  //     digitalWrite(led, LOW);
  //     delay(500);               
  // }
}
