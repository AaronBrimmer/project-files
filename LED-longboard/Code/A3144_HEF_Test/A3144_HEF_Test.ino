

#define hall_pin D1

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(hall_pin, INPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.println(digitalRead(hall_pin));

}
