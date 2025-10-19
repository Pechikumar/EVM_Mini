#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// I2C LCD (set the address to 0x27; change if needed)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {A0, A1, A2, A3};
byte colPins[COLS] = {4, 5, 6, 3};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// Voting variables
int votes[3] = {0, 0, 0}; // Store votes for 3 candidates
int totalVotes = 0;       // Total votes cast

// Predefined voter IDs (maximum 10 voters)
String validVoterIDs[10] = {"3081", "2519", "7433", "1593", "8107", "2483", "2696", "4919", "9270", "5417"};
bool voterStatus[10] = {false, false, false, false, false, false, false, false, false, false}; // Track if a voter has voted

// Pin configurations
int candidatePins[3] = {7, 8, 9}; // Push button pins for candidates
int ledPin = 2;                   // LED pin
int buzzerPin = 10;               // Buzzer pin
int resultButtonPin = 12;         // Button pin for displaying results

const String secretCode = "B1D2C"; // Secret code to end voting

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.print("    EVM Mini    ");
  delay(2000);
  lcd.clear();

  Serial.begin(9600);

  // Configure pins
  for (int i = 0; i < 3; i++) {
    pinMode(candidatePins[i], INPUT_PULLUP); // Set push buttons as inputs
  }
  pinMode(ledPin, OUTPUT);    // Set LED pin as output
  pinMode(buzzerPin, OUTPUT); // Set buzzer pin as output
  pinMode(resultButtonPin, INPUT_PULLUP);  // Set result button pin
}

void loop() {
  if (totalVotes >= 10) {
    displayResults();
    return; // Exit the loop after 10 votes
  }

  lcd.clear();
  lcd.print("Enter Name:");
  String name = getInput(); // Get voter name
  lcd.clear();
  lcd.print("Enter ID:");
  String id = getInput(); // Get voter ID

  // Check for special keypad code to end voting
  if (name == secretCode || id == secretCode) {
    displayResults();
    return;
   // Exit the loop
  }
// Verify voter ID and check for duplicate voting
  int voterIndex = verifyVoterID(id);
  if (voterIndex == -1) {
    lcd.clear();
    lcd.print("Invalid ID!");
    ringBuzzer();
    delay(3000);
    return;
  } else if (voterStatus[voterIndex]) {
    lcd.clear();
    lcd.print("Duplicate Vote!");
    ringBuzzer();
    delay(3000);
    return;
  }

  lcd.clear();
  lcd.print("Select Cand.");
  lcd.setCursor(0, 1);
  lcd.print("1, 2, or 3");

  // Wait for the voter to select a candidate
  int selectedCandidate = getCandidateSelection();
  if (selectedCandidate != -1) {
    votes[selectedCandidate]++;
    totalVotes++;
    voterStatus[voterIndex] = true; // Mark voter as having voted
    blinkLED(); // Indicate a successful vote
    lcd.clear();
    lcd.print("Vote Cast!");
    delay(2000);
  } else {
    lcd.clear();
    lcd.print("No Selection!");
    delay(2000);
  }

  lcd.clear();
  lcd.print("Thank You!");
  delay(3000);

  // Check if the results button is pressed
  if (digitalRead(resultButtonPin) == LOW) {
    delay(200);  // Debounce delay
    displayResults();
  }
}
// Get input from the keypad
String getInput() {
  String input = "";
  char key;

  while (true) {
    key = keypad.getKey();
    if (key) {
      if (key == '#') { // Confirm input
        break;
      } else if (key == '*') { // Backspace
        if (input.length() > 0) {
          input.remove(input.length() - 1);
          lcd.setCursor(input.length(), 1);
          lcd.print(" ");
        }
      } else {
        input += key;
        lcd.setCursor(input.length() - 1, 1);
        lcd.print(key);
      }
    }
  }
  return input;
}

// Verify voter ID
int verifyVoterID(String voterID) {
  for (int i = 0; i < 10; i++) {
    if (validVoterIDs[i] == voterID) {
      return i; // Return the index of the valid voter ID
    }
  }
  return -1; // Invalid voter ID
}

// Get candidate selection via push buttons
int getCandidateSelection() {
  while (true) {
    for (int i = 0; i < 3; i++) {
      if (digitalRead(candidatePins[i]) == LOW) {
        delay(200); // Debounce delay
        return i; // Return the candidate index
      }
    }
  }
  return -1; // No selection
}
// Blink the LED
void blinkLED() {
  digitalWrite(ledPin, HIGH);
  delay(500);
  digitalWrite(ledPin, LOW);
  delay(500);
}

// Ring the buzzer
void ringBuzzer() {
  tone(buzzerPin, 200, 1000); // 1 kHz for 1 second
}

// Display results only when the result button is pressed
void displayResults() {
    lcd.clear();
    lcd.print("Calculating...");
    delay(2000); // Simulate a short delay for calculation

    int maxVotes = 0;
    int tieCount = 0;
    String tieCandidates = "";

    // Find the maximum votes and candidates tied
    for (int i = 0; i < 3; i++) {
        if (votes[i] > maxVotes) {
            maxVotes = votes[i];
            tieCount = 1;
            tieCandidates = "C" + String(i + 1);
        } else if (votes[i] == maxVotes) {
            tieCount++;
            tieCandidates += " C" + String(i + 1);
        }
    }

    lcd.clear();

    if (tieCount > 1) { // If there is a tie
        lcd.print("Tie! Max Votes:");
        lcd.setCursor(0, 1);
        lcd.print(tieCandidates);
    } else { // If there is a clear winner
        lcd.print("Winner: Cand ");
        lcd.print(tieCandidates);
        lcd.setCursor(0, 1);
        lcd.print("Votes: ");
        lcd.print(maxVotes);
    }

    delay(5000); // Display results for 5 seconds
    lcd.clear();
    lcd.print("Total Votes:");
    lcd.setCursor(0, 1);
    lcd.print(totalVotes);
    delay(3000); // Display total votes for 5 seconds
    lcd.clear();
    lcd.print("    Results     ");
    lcd.setCursor(0,1);
    lcd.print("   declared..!  ");
    delay(300000);
    
}
