/*
  ESP32 Traffic Light + Crosswalk FSM

  Walk button must be held for 2 seconds.
  Once accepted, the walk request is remembered.
*/


// ========================================================
// PIN DEFINITIONS
// ========================================================

// Car sensors
const int NORTH_SENSOR = 26;
const int EAST_SENSOR  = 32;

// North traffic light
const int NORTH_RED    = 22;
const int NORTH_YELLOW = 21;
const int NORTH_GREEN  = 20;

// East traffic light
const int EAST_RED     = 15;
const int EAST_YELLOW  = 13;
const int EAST_GREEN   = 12;

// Crosswalk
const int WALK_LED      = 7;   // Green
const int DONT_WALK_LED = 5;   // Red
const int WALK_BUTTON   = 25;


// ========================================================
// STATES
// ========================================================

enum State {
  NORTH_GO,
  NORTH_WAIT,
  EAST_GO,
  EAST_WAIT,
  PED_WALK,
  PED_FLASH
};

State currentState = NORTH_GO;


// ========================================================
// TIMING
// ========================================================

const unsigned long YELLOW_TIME = 2000;
const unsigned long GREEN_TIME = 5000;

// Walk button must be held this long
const unsigned long WALK_HOLD_TIME = 2000;

// How long WALK light stays green
const unsigned long WALK_TIME = 5000;

// How long DON'T WALK flashes
const unsigned long FLASH_TIME = 5000;

// Flash rate
const unsigned long FLASH_INTERVAL = 500;

unsigned long stateStartTime = 0;


// ========================================================
// WALK BUTTON VARIABLES
// ========================================================

bool walkRequest = false;

// Button must first be seen RELEASED before it can be used
bool walkArmed = false;

// Tracks a current 2-second hold
bool walkTiming = false;

unsigned long walkPressStart = 0;


// ========================================================
// TRAFFIC MEMORY
// ========================================================

// Used after a pedestrian cycle to decide which
// traffic direction should receive green.
bool lastGreenWasNorth = true;


// ========================================================
// SETUP
// ========================================================

void setup() {

  Serial.begin(115200);

  // ---------------- CAR SENSORS ----------------

  pinMode(NORTH_SENSOR, INPUT_PULLDOWN);
  pinMode(EAST_SENSOR, INPUT_PULLDOWN);

  // ---------------- WALK BUTTON ----------------

  pinMode(WALK_BUTTON, INPUT_PULLDOWN);

  // ---------------- TRAFFIC LIGHTS ----------------

  pinMode(NORTH_RED, OUTPUT);
  pinMode(NORTH_YELLOW, OUTPUT);
  pinMode(NORTH_GREEN, OUTPUT);

  pinMode(EAST_RED, OUTPUT);
  pinMode(EAST_YELLOW, OUTPUT);
  pinMode(EAST_GREEN, OUTPUT);

  // ---------------- CROSSWALK LIGHTS ----------------

  pinMode(WALK_LED, OUTPUT);
  pinMode(DONT_WALK_LED, OUTPUT);

  stateStartTime = millis();
}


// ========================================================
// MAIN LOOP
// ========================================================

void loop() {

  // ------------------------------------------------------
  // READ CAR SENSORS
  // ------------------------------------------------------
  //
  // INPUT_PULLUP:
  // LOW  = button pressed = car waiting
  // HIGH = released       = no car waiting

  bool northCar = (digitalRead(NORTH_SENSOR) == HIGH);
  bool eastCar  = (digitalRead(EAST_SENSOR) == HIGH);


  // ------------------------------------------------------
  // CHECK WALK BUTTON
  // ------------------------------------------------------

  checkWalkButton();


  unsigned long elapsed = millis() - stateStartTime;


  // ======================================================
  // STATE MACHINE
  // ======================================================

  switch (currentState) {


    // ====================================================
    // NORTH GREEN
    // EAST RED
    // DON'T WALK
    // ====================================================

    case NORTH_GO:

      lastGreenWasNorth = true;

      setLights(
        LOW, LOW, HIGH,      // North GREEN
        HIGH, LOW, LOW       // East RED
      );

      setCrosswalk(
        LOW,                 // WALK OFF
        HIGH                 // DON'T WALK ON
      );


      /*
        Leave NORTH_GO if:

        1. East has a car waiting
                    OR
        2. A pedestrian requested a walk
      */

      if (eastCar || walkRequest) {
        if (elapsed >= GREEN_TIME) {
          changeState(NORTH_WAIT);
        }
      }

      break;



    // ====================================================
    // NORTH YELLOW
    // EAST RED
    // DON'T WALK
    // ====================================================

    case NORTH_WAIT:

      setLights(
        LOW, HIGH, LOW,      // North YELLOW
        HIGH, LOW, LOW       // East RED
      );

      setCrosswalk(
        LOW,
        HIGH
      );


      if (elapsed >= YELLOW_TIME && GREEN_TIME) {

        // Pedestrian request gets serviced first
        if (walkRequest) {

          // Request is now being serviced
          walkRequest = false;

          changeState(PED_WALK);
        }

        else {

          changeState(EAST_GO);
        }
      }

      break;



    // ====================================================
    // EAST GREEN
    // NORTH RED
    // DON'T WALK
    // ====================================================

    case EAST_GO:

      lastGreenWasNorth = false;

      setLights(
        HIGH, LOW, LOW,      // North RED
        LOW, LOW, HIGH       // East GREEN
      );

      setCrosswalk(
        LOW,
        HIGH
      );


      /*
        Leave EAST_GO if:

        1. North has a car waiting
                    OR
        2. A pedestrian requested a walk
      */

      if (northCar || walkRequest) {
        if (elapsed >= GREEN_TIME) {
          changeState(EAST_WAIT);
        }
      }

      break;



    // ====================================================
    // EAST YELLOW
    // NORTH RED
    // DON'T WALK
    // ====================================================

    case EAST_WAIT:

      setLights(
        HIGH, LOW, LOW,      // North RED
        LOW, HIGH, LOW       // East YELLOW
      );

      setCrosswalk(
        LOW,
        HIGH
      );


      if (elapsed >= YELLOW_TIME) {

        // Pedestrian gets priority
        if (walkRequest) {

          walkRequest = false;

          changeState(PED_WALK);
        }

        else {

          changeState(NORTH_GO);
        }
      }

      break;



    // ====================================================
    // PEDESTRIAN WALK
    //
    // BOTH TRAFFIC LIGHTS RED
    // WALK GREEN ON
    // DON'T WALK OFF
    // ====================================================

    case PED_WALK:

      setLights(
        HIGH, LOW, LOW,      // North RED
        HIGH, LOW, LOW       // East RED
      );

      setCrosswalk(
        HIGH,                // WALK ON
        LOW                  // DON'T WALK OFF
      );


      if (elapsed >= WALK_TIME) {

        changeState(PED_FLASH);
      }

      break;



    // ====================================================
    // PEDESTRIAN FINISH
    //
    // BOTH TRAFFIC LIGHTS RED
    // WALK OFF
    // DON'T WALK FLASHING
    // ====================================================

    case PED_FLASH:

      setLights(
        HIGH, LOW, LOW,      // North RED
        HIGH, LOW, LOW       // East RED
      );

      digitalWrite(WALK_LED, LOW);


      // Flash DON'T WALK every 500 ms
      if ((elapsed / FLASH_INTERVAL) % 2 == 0) {

        digitalWrite(DONT_WALK_LED, HIGH);
      }

      else {

        digitalWrite(DONT_WALK_LED, LOW);
      }


      // Pedestrian cycle finished
      if (elapsed >= FLASH_TIME) {

        digitalWrite(DONT_WALK_LED, HIGH);


        /*
          Decide who gets green next.

          Only North car waiting:
            -> North green

          Only East car waiting:
            -> East green

          Both waiting:
            -> Give the opposite side a turn

          Nobody waiting:
            -> Return to whichever direction
               was green before the walk request.
        */


        if (northCar && !eastCar) {

          changeState(NORTH_GO);
        }

        else if (eastCar && !northCar) {

          changeState(EAST_GO);
        }

        else if (northCar && eastCar) {

          if (lastGreenWasNorth) {

            changeState(EAST_GO);
          }

          else {

            changeState(NORTH_GO);
          }
        }

        else {

          // No cars waiting

          if (lastGreenWasNorth) {

            changeState(NORTH_GO);
          }

          else {

            changeState(EAST_GO);
          }
        }
      }

      break;
  }


  // ======================================================
  // DEBUG
  // ======================================================

  Serial.print("North Car: ");
  Serial.print(northCar);

  Serial.print(" | East Car: ");
  Serial.print(eastCar);

  Serial.print(" | Walk Request: ");
  Serial.print(walkRequest);

  Serial.print(" | Walk Button: ");
  Serial.print(digitalRead(WALK_BUTTON) == HIGH);

  Serial.print(" | State: ");

  switch (currentState) {

    case NORTH_GO:
      Serial.println("NORTH_GO");
      break;

    case NORTH_WAIT:
      Serial.println("NORTH_WAIT");
      break;

    case EAST_GO:
      Serial.println("EAST_GO");
      break;

    case EAST_WAIT:
      Serial.println("EAST_WAIT");
      break;

    case PED_WALK:
      Serial.println("PED_WALK");
      break;

    case PED_FLASH:
      Serial.println("PED_FLASH");
      break;
  }


  delay(20);
}


// ========================================================
// WALK BUTTON
// ========================================================

void checkWalkButton() {

  // INPUT_PULLDOWN:
  // LOW  = released
  // HIGH = pressed

  bool walkButton = digitalRead(WALK_BUTTON);

  // Button RELEASED
  if (walkButton == LOW) {

    walkArmed = true;
    walkTiming = false;

    return;
  }

  // Button PRESSED
  if (!walkArmed) {
    return;
  }

  if (!walkTiming) {

    walkTiming = true;
    walkPressStart = millis();

    Serial.println("Walk button pressed - timing started");
  }

  if (millis() - walkPressStart >= WALK_HOLD_TIME) {

    walkRequest = true;

    walkArmed = false;
    walkTiming = false;

    Serial.println("*** WALK REQUEST ACCEPTED ***");
  }
}


// ========================================================
// CHANGE STATE
// ========================================================

void changeState(State newState) {

  currentState = newState;
  stateStartTime = millis();
}


// ========================================================
// SET TRAFFIC LIGHTS
// ========================================================

void setLights(
  bool northRed,
  bool northYellow,
  bool northGreen,
  bool eastRed,
  bool eastYellow,
  bool eastGreen
) {

  digitalWrite(NORTH_RED, northRed);
  digitalWrite(NORTH_YELLOW, northYellow);
  digitalWrite(NORTH_GREEN, northGreen);

  digitalWrite(EAST_RED, eastRed);
  digitalWrite(EAST_YELLOW, eastYellow);
  digitalWrite(EAST_GREEN, eastGreen);
}


// ========================================================
// SET CROSSWALK LIGHTS
// ========================================================

void setCrosswalk(
  bool walk,
  bool dontWalk
) {

  digitalWrite(WALK_LED, walk);
  digitalWrite(DONT_WALK_LED, dontWalk);
}