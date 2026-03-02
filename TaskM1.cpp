#include <avr/interrupt.h>   // Library required for using hardware interrupts

// ---------- Pin Definitions ----------
// Ultrasonic sensor pins
const int trigPin   = 7;     // Trigger pin for ultrasonic sensor
const int echoPin   = 6;     // Echo pin for ultrasonic sensor

// Event-based sensor pins (Pin Change Interrupt group)
const int pirPin    = 8;     // PIR sensor connected to PCINT0
const int btnPin    = 9;     // Push button connected to PCINT1
const int tiltPin   = 10;    // Tilt sensor connected to PCINT2

// Actuator pins
const int redLED    = 3;     // Red LED indicates danger condition
const int yellowLED = 4;     // Yellow LED indicates warning condition
const int timerLED  = 5;     // LED toggled every 3 seconds by timer
const int buzzerPin = 11;    // Buzzer for audible alert

// ---------- Shared State Variables ----------
// These variables are modified inside ISRs, so they are marked volatile
volatile bool pirEvent      = false;  // Set when PIR detects motion
volatile bool tiltEvent     = false;  // Set when tilt sensor is triggered
volatile bool buttonPressed = false;  // Set when push button is pressed
volatile bool timerTick     = false;  // Set every 1 second by timer interrupt

volatile int  timerCount    = 0;      // Counts seconds for 3-second event
volatile bool blinkTimerLED = false;  // Signals timer LED toggle

bool systemArmed = true;               // Tracks whether system is ON or OFF

// ---------- Timer Setup ----------
// Configures Timer1 to generate an interrupt every 1 second
void setupTimer1() {
  cli();                               // Disable interrupts during configuration

  TCCR1A = 0;                          // Clear Timer1 control registers
  TCCR1B = 0;

  OCR1A = 15624;                       // Compare value for 1 second interval
  TCCR1B |= (1 << WGM12);              // Enable CTC (Clear Timer on Compare) mode
  TCCR1B |= (1 << CS12) | (1 << CS10); // Set prescaler to 1024
  TIMSK1 |= (1 << OCIE1A);             // Enable Timer1 compare interrupt

  sei();                               // Re-enable interrupts
}

// ---------- Pin Change Interrupt Setup ----------
// Enables pin change interrupts for PIR, button, and tilt sensor
void setupPCI() {
  PCICR  |= (1 << PCIE0);              // Enable PCINT group for pins D8–D13
  PCMSK0 |= (1 << PCINT0);             // Enable PIR sensor interrupt
  PCMSK0 |= (1 << PCINT1);             // Enable push button interrupt
  PCMSK0 |= (1 << PCINT2);             // Enable tilt sensor interrupt
}

// ---------- Interrupt Service Routines ----------

// ISR for pin change interrupts (event-based sensors)
ISR(PCINT0_vect) {

  // PIR sensor outputs HIGH when motion is detected
  if (digitalRead(pirPin) == HIGH) {
    pirEvent = true;                   // Set PIR event flag
  }

  // Tilt sensor is active LOW when tilted
  if (digitalRead(tiltPin) == LOW) {
    tiltEvent = true;                  // Set tilt event flag
  }

  // Push button uses INPUT_PULLUP, so LOW means pressed
  if (digitalRead(btnPin) == LOW) {
    buttonPressed = true;              // Set button event flag
  }
}

// ISR for Timer1 compare match interrupt (time-based)
ISR(TIMER1_COMPA_vect) {
  timerTick = true;                    // Signal 1-second timer tick
  timerCount++;                        // Increment second counter

  // Trigger a 3-second event
  if (timerCount >= 3) {
    blinkTimerLED = true;              // Request timer LED toggle
    timerCount = 0;                    // Reset counter
  }
}

// ---------- Ultrasonic Distance Function ----------
// Measures distance using ultrasonic sensor and returns value in cm
long getDistanceCM() {

  digitalWrite(trigPin, LOW);          // Ensure trigger pin is LOW
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);         // Send trigger pulse
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // Measure echo time
  return duration * 0.034 / 2;                   // Convert time to distance
}

// ---------- Setup ----------
// Runs once to initialise hardware, interrupts, and serial communication
void setup() {
  Serial.begin(9600);                  // Start serial monitor

  pinMode(trigPin, OUTPUT);            // Configure ultrasonic trigger pin
  pinMode(echoPin, INPUT);             // Configure ultrasonic echo pin

  pinMode(pirPin, INPUT);              // Configure PIR sensor pin
  pinMode(tiltPin, INPUT_PULLUP);      // Configure tilt sensor with pull-up
  pinMode(btnPin, INPUT_PULLUP);       // Configure button with pull-up

  pinMode(redLED, OUTPUT);              // Configure red LED
  pinMode(yellowLED, OUTPUT);           // Configure yellow LED
  pinMode(timerLED, OUTPUT);            // Configure timer LED
  pinMode(buzzerPin, OUTPUT);           // Configure buzzer

  setupPCI();                           // Enable pin change interrupts
  setupTimer1();                        // Enable timer interrupt

  Serial.println("[SYSTEM] Initialized"); // System startup message
}

// ---------- Main Loop ----------
// Handles all system logic using flags set by interrupts
void loop() {

  // Handle button press to toggle system state
  if (buttonPressed) {
    systemArmed = !systemArmed;         // Toggle system ON/OFF
    Serial.print("[EVENT] Button Pressed -> System Armed = ");
    Serial.println(systemArmed);
    buttonPressed = false;              // Clear button flag
  }

  // Handle PIR motion event
  if (pirEvent && systemArmed) {
    Serial.println("\n[EVENT] PIR Motion Detected");
    handleDistanceAndAction();           // Process distance and actions
    pirEvent = false;                    // Clear PIR event flag
  }

  // Handle tilt sensor event
  if (tiltEvent && systemArmed) {
    Serial.println("\n[EVENT] Tilt Sensor Triggered");
    handleDistanceAndAction();           // Process distance and actions
    tiltEvent = false;                   // Clear tilt event flag
  }

  // Handle 1-second timer heartbeat
  if (timerTick) {
    Serial.println("[TIMER] 1s Tick : System Alive");
    timerTick = false;                   // Clear timer tick flag
  }

  // Handle 3-second timer LED toggle
  if (blinkTimerLED) {
    digitalWrite(timerLED, !digitalRead(timerLED)); // Toggle LED state
    Serial.println("[TIMER] 3s Event : Timer LED Toggled");
    blinkTimerLED = false;               // Clear blink request flag
  }
}

// ---------- Action Handler ----------
// Decides system response based on ultrasonic distance
void handleDistanceAndAction() {

  long distance = getDistanceCM();       // Measure distance

  Serial.print("[EVENT] Ultrasonic Distance Measured : ");
  Serial.print(distance);
  Serial.println(" cm");

  // Danger zone: very close object
  if (distance < 20) {
    digitalWrite(redLED, HIGH);          // Turn ON red LED
    digitalWrite(yellowLED, LOW);
    digitalWrite(buzzerPin, HIGH);       // Activate buzzer

    Serial.println("[ACTION] Red LED ON (Danger)");
    Serial.println("[ACTION] Buzzer ON");
  }
  // Warning zone: moderate distance
  else if (distance < 50) {
    digitalWrite(redLED, LOW);
    digitalWrite(yellowLED, HIGH);       // Turn ON yellow LED
    digitalWrite(buzzerPin, LOW);

    Serial.println("[ACTION] Yellow LED ON (Warning)");
    Serial.println("[ACTION] Buzzer OFF");
  }
  // Safe zone: no immediate threat
  else {
    digitalWrite(redLED, LOW);
    digitalWrite(yellowLED, LOW);
    digitalWrite(buzzerPin, LOW);

    Serial.println("[ACTION] All Outputs OFF (Safe)");
  }
}
