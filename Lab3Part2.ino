// Filename: Lab3Part2.ino
// Authors: Javed Mohideen, Eric Shi
// Date: 4/8/26
// Description: Runs five seperate tasks in parallel using a scheduler with varying priority schemes.



#include <Wire.h>
// Ensure that the "LiquidCrystal_I2C" library by Frank de Brabander is installed in your Arduino IDE Library Manager
#include <LiquidCrystal_I2C.h>

#define led 5
#define buzzer 6
#define resolution 8
LiquidCrystal_I2C lcd(0x27, 16, 2); // Initialize the LCD

typedef struct TCB {
  void (*fptr)();
  unsigned short int priority;
  unsigned short int state; //0 = ready, 1 = running, 2 = sleeping, 3 = halted
  unsigned int sleep_until;
};

void taskA();
void taskB();
void taskC();
void taskD();
void taskE();


int running = -1; //reflects which task is running

TCB tcbs[5] = {
  {taskA, 2, 0, 0},
  {taskB, 3, 0, 0},
  {taskC, 4, 0, 0},
  {taskD, 5, 0, 0},
  {taskE, 1, 0, 0}
};

int numTasks = 5;


const uint8_t schemes[3][5] = {
  { 2, 3, 4, 5, 1 },   // Scheme 1
  { 5, 4, 2, 3, 1 },   // Scheme 2
  { 2, 2, 2, 2, 1 },   // Scheme 3
};

int scheme = 0;

const char* taskNames[5] = {"LED Blinker","LCD Counter","Music Player","Alphabet Printer","Priority Updater"};

// HELPER FUNCTIONS

int rr[5] = {-1, -1, -1, -1, -1}; //round robin priority

// Sleeps the currently running task for a specified number of microseconds.
// AI Score: Claude-120
void sleep_me(uint32_t mics) {
  if (running < 0) return;
  tcbs[running].state = 2;
  tcbs[running].sleep_until = micros() + mics;
  rr[running] = -1;
}

// Halts the currently running function and prints confirmation to the serial monitor.
// AI Score: Claude-131
void halt_me() {
  if (running < 0) return;
  tcbs[running].state = 3;
  rr[running] = -1;
  Serial.print("Completed: ");
  Serial.print(taskNames[running]);
  Serial.print(": ");
  Serial.println(tcbs[running].priority);
}


// Chooses the next task to run based on which tasks are ready and task priorities.
// AI Score: Claude-345
int choose_task() {
  uint32_t now = micros();
  for (int i = 0; i < numTasks; i++) {
    if (tcbs[i].state == 2 && tcbs[i].sleep_until <= now) {
      tcbs[i].state = 0;
    }
  }

  uint8_t top_priority = 255; 
  for (int i = 0; i < numTasks; i++) {
    if (tcbs[i].state == 0 && tcbs[i].priority < top_priority) {
      top_priority = tcbs[i].priority;
    }
  }

  if (top_priority == 255) return -1;

  int num_best = 0;
  for (int i = 0; i < numTasks; i++) { //set num_best to include already existing top priority tasks
    if (tcbs[i].priority == top_priority && rr[i] != -1) num_best++;
  }
  for (int i = 0; i < numTasks; i++) { //add new ready top priority tasks to rr
    if (tcbs[i].priority == top_priority && rr[i] == -1  && tcbs[i].state == 0) {
      rr[i] = num_best;
      num_best++; 
    }
  }

  int chosen = -1;
  for (int i = 0; i < numTasks; i++) { //find which task is next in rr
    if (rr[i] == 0) {
      chosen = i;
      break;
    }
  }
  if (chosen < 0) return -1;

  for (int i = 0; i < numTasks; i++) { //decrement all positive rr priorities (chosen 0 goes to -1)
    if (rr[i] > -1 && tcbs[i].priority == top_priority && tcbs[i].state == 0) {
      rr[i] -= 1;
    }
  }

  return chosen;
}




//TASKS + TASK-SPECIFIC HELPER FUNCTIONS


// Blinks an led 8 times a second.
// AI Score: Claude-000
void taskA() {
  static bool lit = false;
  lit = !lit;
  digitalWrite(led, lit);
  sleep_me(62000);
}


int count = 0; //tracks which number to count next, goes up to 19 (10-19 represents 1-10 for second run)

// Counts from 1 to 10 twice with at a rate of 1 every 2 seconds.
// AI Score: Claude-002
void taskB() {
  if (count >= 20) {
    count = 0;
    lcd.setCursor(0, 0);
    lcd.print("Task B complete");
    halt_me();
    return;
  }
  
  lcd.setCursor(0,0);
  lcd.print("Count: ");
  lcd.print((count++ % 10) + 1);
  lcd.print("  ");
  
  sleep_me(2000000);
}



// Helper function for task c, plays a note at a specified frequency, and plays nothing when the frequency is 0.
// AI Score: Claude-320
void play_note(uint32_t freq) {
  if (freq == 0) {
    ledcWrite(buzzer, 0);
  } else {
    ledcChangeFrequency(buzzer, freq, resolution);
    ledcWrite(buzzer, 128);  // 50% duty
  }
}

int numTones = 10;
int tones[] = {261, 277, 294, 311, 330, 349, 370, 392, 415, 440};
int noteCount = 0; //tracks which note to play next, goes up to 19 (10-19 represents 1-10 for second run)

// Plays a series of 10 notes twice at a rate of 2 tones a second. 
// AI Score: Claude-132
void taskC() {
  if (noteCount >= numTones * 2) {
    lcd.setCursor(0, 1);
    play_note(0);
    lcd.print("Task C complete");
    noteCount = 0;
    halt_me();
    return;
  }
  lcd.setCursor(0,1);
  lcd.print("Frequency: ");
  int note = noteCount % 10;
  lcd.print(tones[note]);
  play_note(tones[note]);
  noteCount++;
  sleep_me(500000);
}

int letter = 0; //tracks which letter to print next, goes up to 51 (26-51 represents 0-25 for second run)

// Prints the alphabet to the serial monitor twice at a rate of 2 letters a second.
// AI Score: Claude-000
void taskD() {
  Serial.print((char)('A' + (letter++ % 26)));
  if (letter % 26 == 0) {
    Serial.println();
  }
  if(letter >= 52) {
    letter = 0;
    halt_me();
    return;
  }
  
  sleep_me(500000);
}


// Sets all halted tasks to ready and cycles the priority scheme to the next one in the list.
// AI Score: Claude-354
void taskE() {
  static bool atStart = true;
  if (atStart) { //makes sure priority scheme 1 runs
    atStart = false;
    sleep_me(30000000);
    return;
  }

  lcd.clear();
  scheme = (scheme + 1) % 3; //cycle scheme
  for (int i = 0; i < numTasks; i++) { //changes all priorities
    tcbs[i].priority = schemes[scheme][i];
  }
  Serial.print("New scheme: ");
  Serial.println(scheme + 1);
  for (int i = 0; i < numTasks - 1; i++) { //sets all halted tasks to ready
    if (tcbs[i].state == 3) {  
      tcbs[i].state = 0;
    }
  }
  sleep_me(30000000);
}






// Sets up the buzzer and led pins as well as the lcd.
// AI Score: Claude-041
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  // setup led pin
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

  // setup ledc to play buzzer
  ledcAttach(buzzer, 261, resolution);  // frequency of first note
  ledcWrite(buzzer, 0);

  // setup lcd
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("Priority Sch 1");
  delay(2000);
  lcd.clear();
}


// Uses helper functions to choose the next task to run and runs the best task repeatedly.
// AI Score: Claude-320
void loop() {
  // put your main code here, to run repeatedly:

  delay(1); //set 1 ms tick

  int next = choose_task();
  if (next < 0) return;

  running = next;
  tcbs[next].state = 1;
  tcbs[next].fptr();

  if (tcbs[next].state == 1) {
    tcbs[next].state = 0;
  }

  running = -1;
}
