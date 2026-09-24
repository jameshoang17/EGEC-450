#include <Arduino.h>

#define WALK_BUTTON   25  // Button Pin-outs for cars and pedestrians
#define NORTH_BUTTON  26
#define EAST_BUTTON   32
#define NORTH_RED     22  // Stop, Slow, Go Lights (North/East/Walk)
#define NORTH_YELLOW  21
#define NORTH_GREEN   20
#define EAST_RED      15
#define EAST_YELLOW   13
#define EAST_GREEN    12
#define WALK_LED       7
#define DONT_WALK_LED  5

// Selected timings (unsigned long)
#define YELLOW_TIME      2000UL
#define GREEN_TIME       5000UL
#define WALK_HOLD_TIME   2000UL   // How long WALK_BUTTON must be held to register
#define ALL_RED_TIME     1000UL
#define WALK_TIME        5000UL
#define FLASH_TIME        500UL   // Warning light frequency
#define DONT_WALK_TIME   1000UL
unsigned long stateStartTime = 0;
unsigned long greenStateTime = 0;

typedef struct State State;
struct State {
  const char *Name;
  uint8_t Out;
  unsigned long Time;
  const State *Next[8];
};

extern const State FSM[21];

#define NORTH_GO        (&FSM[0])   // Regular traffic
#define NORTH_WAIT      (&FSM[1])
#define EAST_GO         (&FSM[2])
#define EAST_WAIT       (&FSM[3])
#define NORTH_GO_REQ    (&FSM[4])   // Walk request
#define NORTH_WAIT_REQ  (&FSM[5])
#define EAST_GO_REQ     (&FSM[6])
#define EAST_WAIT_REQ   (&FSM[7])
#define ALL_RED         (&FSM[8])   // PED XING
#define PED_WALK        (&FSM[9])
#define FLASH_ON1       (&FSM[10])
#define FLASH_OFF1      (&FSM[11])
#define FLASH_ON2       (&FSM[12])
#define FLASH_OFF2      (&FSM[13])
#define FLASH_ON3       (&FSM[14])
#define FLASH_OFF3      (&FSM[15])
#define FLASH_ON4       (&FSM[16])
#define FLASH_OFF4      (&FSM[17])
#define FLASH_ON5       (&FSM[18])
#define FLASH_OFF5      (&FSM[19])
#define PED_DONT_WALK   (&FSM[20])


// Output bits (for LEDS):
// 0 = North Green
// 1 = North Yellow
// 2 = North Red
// 3 = East Green
// 4 = East Yellow
// 5 = East Red
// 6 = PED Walk
// 7 = PED Don't walk

// Input bits (for next state):
// 0 = Request PED Walk
// 1 = Car East
// 2 = Car North
//
// 000 = Nothing
// 001 = Walk
// 010 = East
// 011 = East + Walk
// 100 = North
// 101 = North + Walk
// 110 = North + East
// 111 = North + East + Walk

const State FSM[21] = {
    {                 // State 1
        "NORTH_GO",
        0b10100001,   // North green, East red, don't walk
        GREEN_TIME,
        {
            NORTH_GO,        // 000
            NORTH_GO_REQ,    // 001
            NORTH_WAIT,      // 010
            NORTH_GO_REQ,    // 011
            NORTH_GO,        // 100
            NORTH_GO_REQ,    // 101
            NORTH_WAIT,      // 110
            NORTH_GO_REQ     // 111
        }
    },
    {                 // State 2
        "NORTH_WAIT",
        0b10100010,   // North yellow, East red, don't walk
        YELLOW_TIME,
        {
            EAST_GO,         // 000
            ALL_RED,         // 001
            EAST_GO,         // 010
            ALL_RED,         // 011
            EAST_GO,         // 100
            ALL_RED,         // 101
            EAST_GO,         // 110
            ALL_RED          // 111
        }
    },
    {                 // State 3
        "EAST_GO",
        0b10001100,   // North red, East green, don't walk
        GREEN_TIME,
        {
            EAST_GO,         // 000
            EAST_GO_REQ,     // 001
            EAST_GO,         // 010
            EAST_GO_REQ,     // 011
            EAST_WAIT,       // 100
            EAST_GO_REQ,     // 101
            EAST_WAIT,       // 110
            EAST_GO_REQ      // 111
        }
    },
    {                 // State 4
        "EAST_WAIT",
        0b10010100,   // North red, East yellow, don't walk
        YELLOW_TIME,
        {
            NORTH_GO,        // 000
            ALL_RED,         // 001
            NORTH_GO,        // 010
            ALL_RED,         // 011
            NORTH_GO,        // 100
            ALL_RED,         // 101
            NORTH_GO,        // 110
            ALL_RED          // 111
        }
    },
    {                 // State 5
        "NORTH_GO_REQ",
        0b10100001,   // North green, East red, don't walk
        0,
        {
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ,
            NORTH_WAIT_REQ
        }
    },
    {                 // State 6
        "NORTH_WAIT_REQ",
        0b10100010,   // North yellow, East red, don't walk
        YELLOW_TIME,
        {
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED
        }
    },
    {                 // State 7
        "EAST_GO_REQ",
        0b10001100,   // North red, East green, don't walk
        0,
        {
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ,
            EAST_WAIT_REQ
        }
    },
    {                 // State 8
        "EAST_WAIT_REQ",
        0b10010100,   // North red, East yellow, don't walk
        YELLOW_TIME,
        {
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED,
            ALL_RED
        }
    },
    {                 // State 9
        "ALL_RED",
        0b10100100,   // North red, East red, don't walk
        ALL_RED_TIME,
        {
            PED_WALK,
            PED_WALK,
            PED_WALK,
            PED_WALK,
            PED_WALK,
            PED_WALK,
            PED_WALK,
            PED_WALK
        }
    },
    {                 // State 10
        "PED_WALK",
        0b01100100,   // North red, East red, Walk
        WALK_TIME,
        {
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1,
            FLASH_ON1
        }
    },
    {                 // State 11
        "FLASH_ON1",
        0b10100100,   // North red, East red, Don't walk
        FLASH_TIME,
        {
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1,
            FLASH_OFF1
        }
    },
    {                 // State 12
        "FLASH_OFF1",
        0b00100100,   // North red, East red, None
        FLASH_TIME,
        {
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2,
            FLASH_ON2
        }
    },
    {                 // State 13
        "FLASH_ON2",
        0b10100100,   // North red, East red, Don't walk
        FLASH_TIME,
        {
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2,
            FLASH_OFF2
        }
    },
    {                 // State 14
        "FLASH_OFF2",
        0b00100100,   // North red, East red, None
        FLASH_TIME,
        {
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3,
            FLASH_ON3
        }
    },
    {                 // State 15
        "FLASH_ON3",
        0b10100100,   // North red, East red, Don't walk
        FLASH_TIME,
        {
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3,
            FLASH_OFF3
        }
    },
    {                 // State 16
        "FLASH_OFF3",
        0b00100100,   // North red, East red, None
        FLASH_TIME,
        {
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4,
            FLASH_ON4
        }
    },
    {                 // State 17
        "FLASH_ON4",
        0b10100100,   // North red, East red, Don't walk
        FLASH_TIME,
        {
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4,
            FLASH_OFF4
        }
    },
    {                 // State 18
        "FLASH_OFF4",
        0b00100100,   // North red, East red, None
        FLASH_TIME,
        {
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5,
            FLASH_ON5
        }
    },
    {                 // State 19
        "FLASH_ON5",
        0b10100100,   // North red, East red, Don't walk
        FLASH_TIME,
        {
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5,
            FLASH_OFF5
        }
    },
    {                 // State 20
        "FLASH_OFF5",
        0b00100100,   // North red, East red, None
        FLASH_TIME,
        {
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK,
            PED_DONT_WALK
        }
    },
    {                 // State 21
        "PED_DONT_WALK",
        0b10100100,   // North red, East red, Don't walk
        DONT_WALK_TIME,
        {
            NORTH_GO,        // 000
            NORTH_GO_REQ,    // 001
            EAST_GO,         // 010
            EAST_GO_REQ,     // 011
            NORTH_GO,        // 100
            NORTH_GO_REQ,    // 101
            NORTH_GO,        // 110
            NORTH_GO_REQ     // 111
        }
    }
};

int walkRequest = 0;         // To measure WALK_BUTTON press duration
int walkArmed = 0;
int walkTiming = 0;
int northRequest = 0;        // To sample North/East buttons
int eastRequest = 0;
unsigned long walkPressStart = 0;

void setLights(uint8_t output);
void updateWalkButton(void);
void waitForState(unsigned long stateTime);
uint8_t readInputs(void);

int requestConsumed(
    const State *newState
);

void setup() {
    Serial.begin(115200);

    pinMode(NORTH_BUTTON, INPUT_PULLDOWN);    // Button inputs
    pinMode(EAST_BUTTON, INPUT_PULLDOWN);
    pinMode(WALK_BUTTON, INPUT_PULLDOWN);
    pinMode(NORTH_RED, OUTPUT);               // Traffic lights
    pinMode(NORTH_YELLOW, OUTPUT);
    pinMode(NORTH_GREEN, OUTPUT);
    pinMode(EAST_RED, OUTPUT);
    pinMode(EAST_YELLOW, OUTPUT);
    pinMode(EAST_GREEN, OUTPUT);
    pinMode(WALK_LED, OUTPUT);                // Crosswalk
    pinMode(DONT_WALK_LED, OUTPUT);
}

void loop() {
    const State *Pt = NORTH_GO;
    const State *nextState;
    uint8_t Input;
    while (1) {
        setLights(Pt->Out);               // Output for current state
        Serial.print("State: ");
        Serial.println(Pt->Name);
        waitForState(Pt->Time);

        Input = readInputs();             // New inputs
        Serial.print("Input: ");
        Serial.print(Input, BIN);
        Serial.print(" | North: ");
        Serial.print(
            (Input >> 2) & 1
        );
        Serial.print(" | East: ");
        Serial.print(
            (Input >> 1) & 1
        );
        Serial.print(" | Walk: ");
        Serial.println(
            Input & 1
        );

        nextState =
            Pt->Next[Input];
        if (requestConsumed(nextState))   // Clears request once in next state
        {
            walkRequest = 0;
        }
        Pt = nextState;
    }
}

void setLights(uint8_t output) {
    digitalWrite(         // Crosswalk
        DONT_WALK_LED,
        (output >> 7) & 1
    );
    digitalWrite(
        WALK_LED,
        (output >> 6) & 1
    );
    digitalWrite(         // East
        EAST_RED,
        (output >> 5) & 1
    );
    digitalWrite(
        EAST_YELLOW,
        (output >> 4) & 1
    );
    digitalWrite(
        EAST_GREEN,
        (output >> 3) & 1
    );
    digitalWrite(         // North
        NORTH_RED,
        (output >> 2) & 1
    );
    digitalWrite(
        NORTH_YELLOW,
        (output >> 1) & 1
    );
    digitalWrite(
        NORTH_GREEN,
        output & 1
    );
}

void updateWalkButton(void) {
    int walkButton;
    walkButton =
        digitalRead(WALK_BUTTON);

    if (walkButton == LOW) { // Button release
        walkArmed = 1;
        walkTiming = 0;
        return;
    }
    if (!walkArmed) {        // Button press
        return;
    }
    if (!walkTiming) {       // Button timer (min 2 seconds)
        walkTiming = 1;
        walkPressStart = millis();
        Serial.println("Walk button pressed");
    }
    if (millis() - walkPressStart >= WALK_HOLD_TIME) {    // Button press > 2 seconds
        walkRequest = 1;
        walkArmed = 0;
        walkTiming = 0;
        Serial.println(
            "*** WALK REQUEST ACCEPTED ***"
        );
    }
}

void waitForState(unsigned long stateTime) {
    unsigned long startTime;

    startTime =
        millis();
    if (stateTime == 0) {
        updateWalkButton();
        return;
    }
    while (millis() - startTime < stateTime) {   // Checking WALK_BUTTON
        if (digitalRead(NORTH_BUTTON) == HIGH) {northRequest = 1;}
        if (digitalRead(EAST_BUTTON) == HIGH) {eastRequest = 1;}
        updateWalkButton();
        delay(10);
    }
}

uint8_t readInputs(void) {
    uint8_t Input;
    updateWalkButton();

    Input =
        (northRequest << 2) |
        (eastRequest  << 1) |
        walkRequest;
    northRequest = 0;
    eastRequest  = 0;
    return Input;
}

int requestConsumed(const State *newState) {
    if (newState == NORTH_GO_REQ   ||
        newState == NORTH_WAIT_REQ ||
        newState == EAST_GO_REQ    ||
        newState == EAST_WAIT_REQ  ||
        newState == ALL_RED) {
        return 1;
    }

    return 0;
}
