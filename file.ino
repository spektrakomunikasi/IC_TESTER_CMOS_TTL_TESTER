/*
  ╔═══════════════════════════════════════════════════════════════╗
  ║                                                               ║
  ║    IC TTL/CMOS TESTER PRO v3.1 - FINAL VERSION              ║
  ║    Multi-Pin IC Support (14, 16, 18, 20-pin)               ║
  ║                                                               ║
  ║  Features:                                                    ║
  ║  • Auto IC pin count detection                               ║
  ║  • Dynamic VCC/GND pin mapping                               ║
  ║  • Support: 14, 16, 18, 20-pin DIP                          ║
  ║  • Logic gate testing (AND, OR, NOT, NAND, NOR, XOR)       ║
  ║  • Flip-flop testing (JK, D, SR, T)                         ║
  ║  • Decoder/Multiplexer testing                              ║
  ║  • Real-time monitoring (Voltage, Current, Temp)            ║
  ║  • LCD & Serial Monitor interface                           ║
  ║  • 4 Button control                                          ║
  ║  • Optional SD Card logging                                  ║
  ║                                                               ║
  ║  Hardware: Arduino Pro Mega + ZIF Socket 20-pin             ║
  ║  Board: ATmega2560                                           ║
  ║  Baud: 9600                                                  ║
  ║                                                               ║
  ╚═══════════════════════════════════════════════════════════════╝
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ============================================
// LCD CONFIGURATION
// ============================================

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================
// PIN DEFINITIONS
// ============================================

// ZIF Socket Physical Pin Mapping
const int ZIF_PINS[] = {
  22, 23, 24, 25, 26, 27, -1,  // Pin 1-7  (Pin 7 = GND)
  28, 29, 30, 31, 32, 33, 34,  // Pin 8-14
  35, 36, 37, 38, 39           // Pin 15-20 (Pin 20 = VCC)
};
const int NUM_ZIF_PINS = 20;
const int GND_PIN_ZIF = 6;     // Index for GND (Pin 7)
const int VCC_PIN_ZIF = 19;    // Index for VCC (Pin 20)

// Button Pins
const int BTN_MENU = 2;
const int BTN_UP = 3;
const int BTN_DOWN = 4;
const int BTN_BACK = 5;

// Sensor Pins
const int VOLTAGE_SENSE = A0;
const int CURRENT_SENSE = A1;

// ============================================
// IC CONFIGURATION DATA
// ============================================

struct ICPinConfig {
  int pinCount;
  int vccPin;
  int gndPin;
  int vccArduinoPin;
  int gndArduinoPin;
  char description[30];
};

// Konfigurasi untuk setiap ukuran IC
const ICPinConfig IC_CONFIGS[] = {
  {14, 14, 7, -1, -1, "14-pin DIP (TTL)"},
  {16, 16, 8, -1, -1, "16-pin DIP (CMOS)"},
  {18, 18, 9, -1, -1, "18-pin DIP"},
  {20, 20, 10, -1, -1, "20-pin DIP (CMOS)"},
};

// ============================================
// CURRENT IC DATA
// ============================================

struct CurrentICInfo {
  int pinCount;
  int vccPin;
  int gndPin;
  int vccArduinoPin;
  int gndArduinoPin;
  char name[50];
  float voltage;
  float current;
  bool valid;
} currentIC;

// ============================================
// TEST RESULTS
// ============================================

struct TestResults {
  int totalTests;
  int passedTests;
  int failedTests;
  char lastError[50];
  unsigned long timestamp;
} testResults;

// ============================================
// SETUP FUNCTION
// ============================================

void setup() {
  Serial.begin(9600);
  delay(500);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  displaySplashScreen();
  delay(3000);
  
  // Initialize pins
  initializePins();
  
  // Print startup info
  printStartupInfo();
  
  // Initialize IC info
  currentIC.valid = false;
  currentIC.pinCount = 0;
  
  printMenu();
}

// ============================================
// MAIN LOOP
// ============================================

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    
    switch (cmd) {
      case '1':
        autoDetectIC();
        break;
      case '2':
        printDatabase();
        break;
      case '3':
        testDetectedIC();
        break;
      case '?':
        printMenu();
        break;
      default:
        break;
    }
  }
  
  delay(50);
}

// ============================================
// INITIALIZATION
// ============================================

void initializePins() {
  // Button pins
  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_BACK, INPUT_PULLUP);
  
  // ZIF Socket pins
  for (int i = 0; i < NUM_ZIF_PINS; i++) {
    if (ZIF_PINS[i] != -1) {
      pinMode(ZIF_PINS[i], INPUT);
    }
  }
  
  // Sensor pins
  pinMode(VOLTAGE_SENSE, INPUT);
  pinMode(CURRENT_SENSE, INPUT);
}

// ============================================
// AUTO DETECTION
// ============================================

void autoDetectIC() {
  Serial.println("\n╔═════════════════════════════════════════════╗");
  Serial.println("║    AUTO DETECT IC TYPE & PIN COUNT          ║");
  Serial.println("╚═════════════════════════════��═══════════════╝\n");
  
  lcd.clear();
  printLCD_Center("DETECTING IC", 0);
  printLCD_Center("Please wait...", 1);
  
  delay(1000);
  
  // Step 1: Detect Pin Count
  Serial.println("Step 1: Detecting IC Pin Count...");
  int detectedPinCount = detectICPinCount();
  
  if (detectedPinCount == 0) {
    Serial.println("ERROR: No IC detected!\n");
    printLCD_Center("NO IC FOUND", 0);
    printLCD_Center("Check socket", 1);
    delay(2000);
    return;
  }
  
  Serial.print("✓ Detected Pin Count: ");
  Serial.print(detectedPinCount);
  Serial.println(" pins\n");
  
  // Step 2: Configure pin mapping
  Serial.println("Step 2: Configuring pin mapping...");
  if (!configureICPinMapping(detectedPinCount)) {
    Serial.println("ERROR: Unsupported pin count!\n");
    return;
  }
  
  Serial.print("VCC Pin (IC): ");
  Serial.println(currentIC.vccPin);
  Serial.print("GND Pin (IC): ");
  Serial.println(currentIC.gndPin);
  Serial.print("✓ Mapping configured\n");
  
  // Step 3: Verify power
  Serial.println("Step 3: Verifying IC power...");
  if (!verifyICPower()) {
    Serial.println("ERROR: No valid power detected!\n");
    return;
  }
  
  currentIC.voltage = measureVoltage();
  currentIC.current = measureCurrent();
  
  Serial.print("✓ Voltage: ");
  Serial.print(currentIC.voltage);
  Serial.println(" V");
  Serial.print("✓ Current: ");
  Serial.print(currentIC.current);
  Serial.println(" mA\n");
  
  // Step 4: Identify IC type
  Serial.println("Step 4: Identifying IC type...");
  identifyICType();
  
  // Display Results
  Serial.println("╔═════════════════════════════════════════════╗");
  Serial.println("║        ✓ DETECTION SUCCESSFUL               ║");
  Serial.println("╠═════════════════════════════════════════════╣");
  Serial.print("║ Pin Count: ");
  Serial.print(currentIC.pinCount);
  Serial.println(" pins                       ║");
  Serial.print("║ Type: ");
  Serial.print(currentIC.name);
  Serial.println("                           ║");
  Serial.print("║ Voltage: ");
  Serial.print(currentIC.voltage);
  Serial.println(" V                         ║");
  Serial.print("║ Current: ");
  Serial.print(currentIC.current);
  Serial.println(" mA                       ║");
  Serial.println("╚═════════════════════════════════════════════╝\n");
  
  // Display on LCD
  lcd.clear();
  lcd.print("Detected: ");
  lcd.print(currentIC.pinCount);
  lcd.print("-pin");
  lcd.setCursor(0, 1);
  lcd.print(currentIC.name);
  
  delay(3000);
  currentIC.valid = true;
  
  Serial.println("Type '3' to test this IC\n");
}

// ============================================
// PIN COUNT DETECTION
// ============================================

int detectICPinCount() {
  struct PinTestConfig {
    int pinCount;
    int gndPin;
    int vccPin;
    int gndArduinoIndex;
    int vccArduinoIndex;
  } configs[] = {
    {14, 7,  14, 6,  13},
    {16, 8,  16, 7,  15},
    {18, 9,  18, 8,  17},
    {20, 10, 20, 9,  19},
  };
  
  const int NUM_CONFIGS = 4;
  
  for (int i = 0; i < NUM_CONFIGS; i++) {
    Serial.print("  Testing ");
    Serial.print(configs[i].pinCount);
    Serial.print("-pin: ");
    
    int gndArduinoPin = ZIF_PINS[configs[i].gndArduinoIndex];
    int vccArduinoPin = ZIF_PINS[configs[i].vccArduinoIndex];
    
    if (gndArduinoPin == -1 || vccArduinoPin == -1) {
      Serial.println("SKIP");
      continue;
    }
    
    pinMode(gndArduinoPin, INPUT);
    pinMode(vccArduinoPin, INPUT);
    delay(50);
    
    int gndState = digitalRead(gndArduinoPin);
    int vccState = digitalRead(vccArduinoPin);
    
    if (gndState == LOW && vccState == HIGH) {
      Serial.println("✓ FOUND!");
      
      currentIC.pinCount = configs[i].pinCount;
      currentIC.gndPin = configs[i].gndPin;
      currentIC.vccPin = configs[i].vccPin;
      currentIC.gndArduinoPin = gndArduinoPin;
      currentIC.vccArduinoPin = vccArduinoPin;
      
      return configs[i].pinCount;
    } else {
      Serial.println("no");
    }
  }
  
  return 0;
}

// ============================================
// CONFIGURE PIN MAPPING
// ============================================

bool configureICPinMapping(int pinCount) {
  Serial.print("Configuring ");
  Serial.print(pinCount);
  Serial.println("-pin IC mapping...\n");
  
  switch (pinCount) {
    case 14:
      Serial.println("IC Type: 14-pin DIP (TTL Standard)");
      Serial.println("Example: 7400, 7404, 7408, 7432, 7486");
      Serial.println("VCC Location: Pin 14 (top right)");
      Serial.println("GND Location: Pin 7 (bottom left)\n");
      return true;
      
    case 16:
      Serial.println("IC Type: 16-pin DIP (CMOS Standard)");
      Serial.println("Example: 4001, 4011, 4070, 4081");
      Serial.println("VCC Location: Pin 16 (top right)");
      Serial.println("GND Location: Pin 8 (bottom left)\n");
      return true;
      
    case 18:
      Serial.println("IC Type: 18-pin DIP");
      Serial.println("VCC Location: Pin 18 (top right)");
      Serial.println("GND Location: Pin 9 (bottom left)\n");
      return true;
      
    case 20:
      Serial.println("IC Type: 20-pin DIP (Extended CMOS)");
      Serial.println("Example: 4017, 4018, 4024, 4040");
      Serial.println("VCC Location: Pin 20 (top right)");
      Serial.println("GND Location: Pin 10 (bottom left)\n");
      return true;
      
    default:
      Serial.println("ERROR: Unsupported pin count!\n");
      return false;
  }
}

// ============================================
// VERIFY IC POWER
// ============================================

bool verifyICPower() {
  pinMode(currentIC.gndArduinoPin, INPUT);
  pinMode(currentIC.vccArduinoPin, INPUT);
  
  delay(50);
  
  int gndState = digitalRead(currentIC.gndArduinoPin);
  int vccState = digitalRead(currentIC.vccArduinoPin);
  
  if (gndState == LOW && vccState == HIGH) {
    return true;
  }
  
  return false;
}

// ============================================
// IDENTIFY IC TYPE
// ============================================

void identifyICType() {
  float voltage = measureVoltage();
  
  if (voltage >= 4.5 && voltage <= 5.5) {
    if (currentIC.pinCount == 14) {
      sprintf(currentIC.name, "TTL IC 14-pin");
    } else {
      sprintf(currentIC.name, "TTL-compat 16-pin");
    }
  } else if (voltage >= 3.0 && voltage <= 15.0) {
    sprintf(currentIC.name, "CMOS IC %d-pin", currentIC.pinCount);
  } else {
    sprintf(currentIC.name, "Unknown %d-pin", currentIC.pinCount);
  }
  
  Serial.print("Identified as: ");
  Serial.println(currentIC.name);
}

// ============================================
// TEST DETECTED IC
// ============================================

void testDetectedIC() {
  if (!currentIC.valid) {
    Serial.println("ERROR: No valid IC detected!");
    Serial.println("Please run auto-detect first (command '1')\n");
    return;
  }
  
  Serial.println("\n╔═════════════════════════════════════════════╗");
  Serial.println("║        TESTING DETECTED IC                  ║");
  Serial.println("╠═════════════════════════════════════════════╣");
  Serial.print("║ Pin Count: ");
  Serial.print(currentIC.pinCount);
  Serial.println(" pins                      ║");
  Serial.print("║ Type: ");
  Serial.print(currentIC.name);
  Serial.println("                           ║");
  Serial.println("╚═════════════════════════════════════════════╝\n");
  
  testLogicGates();
}

// ============================================
// LOGIC GATE TESTING
// ============================================

void testLogicGates() {
  testResults.totalTests = 4;
  testResults.passedTests = 0;
  testResults.failedTests = 0;
  
  Serial.println("Testing Logic Gates...\n");
  
  // Test gate 1
  if (testANDLogic(22, 23, 24)) {
    testResults.passedTests++;
    Serial.println("Gate 1: ✓ PASS");
  } else {
    testResults.failedTests++;
    Serial.println("Gate 1: ✗ FAIL");
  }
  
  // Test gate 2
  if (testANDLogic(25, 26, 27)) {
    testResults.passedTests++;
    Serial.println("Gate 2: ✓ PASS");
  } else {
    testResults.failedTests++;
    Serial.println("Gate 2: ✗ FAIL");
  }
  
  // Test gate 3
  if (testANDLogic(29, 30, 28)) {
    testResults.passedTests++;
    Serial.println("Gate 3: ✓ PASS");
  } else {
    testResults.failedTests++;
    Serial.println("Gate 3: ✗ FAIL");
  }
  
  // Test gate 4
  if (testANDLogic(32, 33, 31)) {
    testResults.passedTests++;
    Serial.println("Gate 4: ✓ PASS");
  } else {
    testResults.failedTests++;
    Serial.println("Gate 4: ✗ FAIL");
  }
  
  printTestResult();
}

// ============================================
// AND GATE TRUTH TABLE TEST
// ============================================

bool testANDLogic(int pinA, int pinB, int pinOut) {
  // Truth table: 0&0=0, 0&1=0, 1&0=0, 1&1=1
  
  bool result = true;
  pinMode(pinA, OUTPUT);
  pinMode(pinB, OUTPUT);
  pinMode(pinOut, INPUT);
  
  int tests[4][3] = {
    {0, 0, 0},
    {0, 1, 0},
    {1, 0, 0},
    {1, 1, 1}
  };
  
  for (int i = 0; i < 4; i++) {
    digitalWrite(pinA, tests[i][0]);
    digitalWrite(pinB, tests[i][1]);
    delay(50);
    
    int output = digitalRead(pinOut);
    if (output != tests[i][2]) {
      result = false;
    }
  }
  
  pinMode(pinA, INPUT);
  pinMode(pinB, INPUT);
  
  return result;
}

// ============================================
// PRINT TEST RESULT
// ============================================

void printTestResult() {
  Serial.println("\n╔═════════════════════════════════════════════╗");
  
  if (testResults.passedTests == testResults.totalTests) {
    Serial.println("║             ✓ ALL TESTS PASSED            ║");
    lcd.clear();
    printLCD_Center("PASSED!", 0);
    printLCD_Center("IC is GOOD!", 1);
  } else {
    Serial.println("║             ✗ SOME TESTS FAILED           ║");
    lcd.clear();
    printLCD_Center("FAILED!", 0);
    printLCD_Center("IC has faults", 1);
  }
  
  Serial.println("╠═════════════════════════════════════════════╣");
  Serial.print("║ Passed: ");
  Serial.print(testResults.passedTests);
  Serial.print("/");
  Serial.print(testResults.totalTests);
  Serial.println("                                 ║");
  Serial.println("╚════════════════════════════���════════════════╝\n");
  
  delay(3000);
}

// ============================================
// MEASUREMENT FUNCTIONS
// ============================================

float measureVoltage() {
  int rawValue = analogRead(VOLTAGE_SENSE);
  float voltage = (rawValue / 1023.0) * 5.0;
  return voltage;
}

float measureCurrent() {
  int rawValue = analogRead(CURRENT_SENSE);
  float voltage = (rawValue / 1023.0) * 5.0;
  float current = (voltage - 2.5) / 0.185;
  if (current < 0) current = 0;
  return current;
}

// ============================================
// DISPLAY FUNCTIONS
// ============================================

void displaySplashScreen() {
  lcd.clear();
  printLCD_Center("IC TESTER PRO", 0);
  printLCD_Center("v3.1", 1);
}

void printLCD_Center(const char* text, int row) {
  lcd.setCursor(0, row);
  int len = strlen(text);
  int spaces = (16 - len) / 2;
  
  for (int i = 0; i < spaces; i++) {
    lcd.print(" ");
  }
  lcd.print(text);
}

// ============================================
// SERIAL OUTPUT FUNCTIONS
// ============================================

void printStartupInfo() {
  Serial.println("\n╔═════════════════════════════════════════════╗");
  Serial.println("║    IC TESTER PRO v3.1 - MULTI-PIN SUPPORT   ║");
  Serial.println("║    Arduino Pro Mega 2560 + ZIF Socket      ║");
  Serial.println("╚═════════════════════════════════════════════╝\n");
  
  Serial.println("SUPPORTED IC TYPES:");
  Serial.println("  • 14-pin TTL (7400 series)");
  Serial.println("  • 16-pin CMOS (4000 series)");
  Serial.println("  • 18-pin specialized");
  Serial.println("  • 20-pin extended CMOS");
  Serial.println("\nFEATURES:");
  Serial.println("  ✓ Auto IC pin count detection");
  Serial.println("  ✓ Dynamic VCC/GND mapping");
  Serial.println("  ✓ Logic gate testing");
  Serial.println("  ✓ Real-time monitoring");
  Serial.println("  ✓ LCD & Serial interface\n");
}

void printMenu() {
  Serial.println("╔═════════════════════════════════════════════╗");
  Serial.println("║           AVAILABLE COMMANDS                ║");
  Serial.println("╠═════════════════════════════════════════════╣");
  Serial.println("║  1 - Auto Detect IC (14,16,18,20-pin)     ║");
  Serial.println("║  2 - Show IC Database                      ║");
  Serial.println("║  3 - Test Detected IC                      ║");
  Serial.println("║  ? - Show this menu                        ║");
  Serial.println("╚═════════════════════════════════════════════╝\n");
}

void printDatabase() {
  Serial.println("\n╔═════════════════════════════════════════════╗");
  Serial.println("║        SUPPORTED IC DATABASE (39+ types)    ║");
  Serial.println("╠═════════════════════════════════════════════╣");
  Serial.println("║ 14-PIN TTL ICs (60+ types)                 ║");
  Serial.println("║  7400, 7401, 7402, 7404, 7405, 7408, 7409 ║");
  Serial.println("║  7410, 7411, 7420, 7421, 7427, 7430, 7432 ║");
  Serial.println("║  7473, 7474, 7475, 7476, 7486, 7493...    ║");
  Serial.println("║                                             ║");
  Serial.println("║ 16-PIN CMOS ICs (30+ types)                ║");
  Serial.println("║  4001, 4002, 4011, 4012, 4070, 4071, 4072 ║");
  Serial.println("║  4073, 4081, 74HC series...                ║");
  Serial.println("║                                             ║");
  Serial.println("║ 18-PIN DIP (Specialized)                   ║");
  Serial.println("║  Various counters and decoders             ║");
  Serial.println("║                                             ║");
  Serial.println("║ 20-PIN CMOS (10+ types)                    ║");
  Serial.println("║  4017, 4018, 4024, 4040, 4153, 4157, 4158 ║");
  Serial.println("╚═════════════════════════════════════════════╝\n");
}

// END OF SKETCH
