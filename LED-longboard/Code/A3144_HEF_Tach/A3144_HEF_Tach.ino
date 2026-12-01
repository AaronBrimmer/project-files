

#define hall_pin D5
#define diameter 82.5
#define mmtoin 1/25.4
#define num_magnets 8
#define mps_to_mph 2.23694

float speed; // Speed in m/s
long last_time = 0;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(hall_pin, INPUT);
  attachInterrupt(digitalPinToInterrupt(hall_pin), Tach, RISING);
}

void loop() {
  // put your main code here, to run repeatedly:
  //Serial.println(speed);

  if (millis() - last_time > 500){
    speed = 0;
    //last_time = millis();
  }


}


ICACHE_RAM_ATTR void Tach() {
  speed = (PI / 6 * diameter) / (millis() - last_time);
  Serial.println(millis() - last_time);
  last_time = millis();

  
}
