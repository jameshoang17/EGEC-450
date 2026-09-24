/*
  ESP32 Traffic Light + Crosswalk FSM
  C-style Arduino version

  Walk button must be held for 2 seconds.
  Once accepted, the walk request is remembered.
*/

// ========================================================
// PIN DEFINITIONS
// ========================================================

// Car sensors
#define NORTH_SENSOR 26
#define EAST_SENSOR  32

// North traffic light
#define NORTH_RED     22
#define NORTH_YELLOW  21
#define NORTH_GREEN   20

// East traffic light
#define EAST_RED      15
#define EAST_YELLOW   13
#define EAST_GREEN    12

// Crosswalk
#define WALK_LED       7
#define DONT_WALK_LED  5
#define WALK_BUTTON   25


// ========================================================
// STATES
// ========================================================

typedef enum
{
    NORTH_GO,
    NORTH_WAIT,
    EAST_GO,
    EAST_WAIT,
    PED_WALK,
    PED_FLASH

} State;

State currentState = NORTH_GO;


// ========================================================
// TIMING CONSTANTS
// ========================================================

#define YELLOW_TIME      2000UL
#define GREEN_TIME       5000UL
#define WALK_HOLD_TIME   2000UL
#define FLASH_TIME       5000UL
#define FLASH_INTERVAL    500UL

unsigned long stateStartTime = 0;


// ========================================================
// WALK BUTTON VARIABLES
// ========================================================

int walkRequest = 0;

int walkArmed = 0;

int walkTiming = 0;

unsigned long walkPressStart = 0;


// ========================================================
// TRAFFIC MEMORY
// ========================================================

int lastGreenWasNorth = 1;


// ========================================================
// FUNCTION PROTOTYPES
// ========================================================

void checkWalkButton(void);

void changeState(State newState);

void setLights(
    int northRed,
    int northYellow,
    int northGreen,
    int eastRed,
    int eastYellow,
    int eastGreen
);

void setCrosswalk(
    int walk,
    int dontWalk
);


// ========================================================
// SETUP
// ========================================================

void setup(void)
{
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

void loop(void)
{
    // ------------------------------------------------------
    // READ CAR SENSORS
    // ------------------------------------------------------

    int northCar =
        (digitalRead(NORTH_SENSOR) == HIGH);

    int eastCar =
        (digitalRead(EAST_SENSOR) == HIGH);


    // ------------------------------------------------------
    // CHECK WALK BUTTON
    // ------------------------------------------------------

    checkWalkButton();


    unsigned long elapsed =
        millis() - stateStartTime;


    // ======================================================
    // STATE MACHINE
    // ======================================================

    switch (currentState)
    {

        // ==================================================
        // NORTH GREEN
        // EAST RED
        // DON'T WALK
        // ==================================================

        case NORTH_GO:

            lastGreenWasNorth = 1;

            setLights(
                LOW, LOW, HIGH,
                HIGH, LOW, LOW
            );

            setCrosswalk(
                LOW,
                HIGH
            );


            if (eastCar || walkRequest)
            {
                if (elapsed >= GREEN_TIME)
                {
                    changeState(NORTH_WAIT);
                }
            }

            break;


        // ==================================================
        // NORTH YELLOW
        // EAST RED
        // DON'T WALK
        // ==================================================

        case NORTH_WAIT:

            setLights(
                LOW, HIGH, LOW,
                HIGH, LOW, LOW
            );

            setCrosswalk(
                LOW,
                HIGH
            );


            if (elapsed >= YELLOW_TIME)
            {
                if (walkRequest)
                {
                    walkRequest = 0;

                    changeState(PED_WALK);
                }

                else
                {
                    changeState(EAST_GO);
                }
            }

            break;


        // ==================================================
        // EAST GREEN
        // NORTH RED
        // DON'T WALK
        // ==================================================

        case EAST_GO:

            lastGreenWasNorth = 0;

            setLights(
                HIGH, LOW, LOW,
                LOW, LOW, HIGH
            );

            setCrosswalk(
                LOW,
                HIGH
            );


            if (northCar || walkRequest)
            {
                if (elapsed >= GREEN_TIME)
                {
                    changeState(EAST_WAIT);
                }
            }

            break;


        // ==================================================
        // EAST YELLOW
        // NORTH RED
        // DON'T WALK
        // ==================================================

        case EAST_WAIT:

            setLights(
                HIGH, LOW, LOW,
                LOW, HIGH, LOW
            );

            setCrosswalk(
                LOW,
                HIGH
            );


            if (elapsed >= YELLOW_TIME)
            {
                if (walkRequest)
                {
                    walkRequest = 0;

                    changeState(PED_WALK);
                }

                else
                {
                    changeState(NORTH_GO);
                }
            }

            break;


        // ==================================================
        // PEDESTRIAN WALK
        // BOTH TRAFFIC LIGHTS RED
        // ==================================================

        case PED_WALK:

            setLights(
                HIGH, LOW, LOW,
                HIGH, LOW, LOW
            );

            setCrosswalk(
                HIGH,
                LOW
            );


            if (elapsed >= GREEN_TIME)
            {
                changeState(PED_FLASH);
            }

            break;


        // ==================================================
        // PEDESTRIAN FLASH
        // BOTH TRAFFIC LIGHTS RED
        // DON'T WALK FLASHING
        // ==================================================

        case PED_FLASH:

            setLights(
                HIGH, LOW, LOW,
                HIGH, LOW, LOW
            );

            digitalWrite(WALK_LED, LOW);


            // Flash DON'T WALK every 500 ms

            if ((elapsed / FLASH_INTERVAL) % 2 == 0)
            {
                digitalWrite(
                    DONT_WALK_LED,
                    HIGH
                );
            }

            else
            {
                digitalWrite(
                    DONT_WALK_LED,
                    LOW
                );
            }


            // Pedestrian cycle finished

            if (elapsed >= FLASH_TIME)
            {
                digitalWrite(
                    DONT_WALK_LED,
                    HIGH
                );


                // Only North waiting

                if (northCar && !eastCar)
                {
                    changeState(NORTH_GO);
                }


                // Only East waiting

                else if (eastCar && !northCar)
                {
                    changeState(EAST_GO);
                }


                // Both waiting

                else if (northCar && eastCar)
                {
                    if (lastGreenWasNorth)
                    {
                        changeState(EAST_GO);
                    }

                    else
                    {
                        changeState(NORTH_GO);
                    }
                }


                // Nobody waiting

                else
                {
                    if (lastGreenWasNorth)
                    {
                        changeState(NORTH_GO);
                    }

                    else
                    {
                        changeState(EAST_GO);
                    }
                }
            }

            break;
    }


    // ======================================================
    // DEBUG OUTPUT
    // ======================================================

    Serial.print("North Car: ");
    Serial.print(northCar);

    Serial.print(" | East Car: ");
    Serial.print(eastCar);

    Serial.print(" | Walk Request: ");
    Serial.print(walkRequest);

    Serial.print(" | Walk Button: ");
    Serial.print(
        digitalRead(WALK_BUTTON) == HIGH
    );

    Serial.print(" | State: ");


    switch (currentState)
    {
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

void checkWalkButton(void)
{
    int walkButton =
        digitalRead(WALK_BUTTON);


    // Button RELEASED

    if (walkButton == LOW)
    {
        walkArmed = 1;

        walkTiming = 0;

        return;
    }


    // Button PRESSED but not armed

    if (!walkArmed)
    {
        return;
    }


    // Start timing button hold

    if (!walkTiming)
    {
        walkTiming = 1;

        walkPressStart = millis();

        Serial.println(
            "Walk button pressed - timing started"
        );
    }


    // Button held for 2 seconds

    if (
        millis() - walkPressStart
        >= WALK_HOLD_TIME
    )
    {
        walkRequest = 1;

        walkArmed = 0;

        walkTiming = 0;

        Serial.println(
            "*** WALK REQUEST ACCEPTED ***"
        );
    }
}


// ========================================================
// CHANGE STATE
// ========================================================

void changeState(State newState)
{
    currentState = newState;

    stateStartTime = millis();
}


// ========================================================
// SET TRAFFIC LIGHTS
// ========================================================

void setLights(
    int northRed,
    int northYellow,
    int northGreen,
    int eastRed,
    int eastYellow,
    int eastGreen
)
{
    digitalWrite(
        NORTH_RED,
        northRed
    );

    digitalWrite(
        NORTH_YELLOW,
        northYellow
    );

    digitalWrite(
        NORTH_GREEN,
        northGreen
    );


    digitalWrite(
        EAST_RED,
        eastRed
    );

    digitalWrite(
        EAST_YELLOW,
        eastYellow
    );

    digitalWrite(
        EAST_GREEN,
        eastGreen
    );
}


// ========================================================
// SET CROSSWALK LIGHTS
// ========================================================

void setCrosswalk(
    int walk,
    int dontWalk
)
{
    digitalWrite(
        WALK_LED,
        walk
    );

    digitalWrite(
        DONT_WALK_LED,
        dontWalk
    );
}
