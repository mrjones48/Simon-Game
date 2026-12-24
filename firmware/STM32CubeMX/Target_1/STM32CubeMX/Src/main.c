#include "main.h"
#include <stdlib.h>   // for rand() and srand() for random numbers
#define MAX_LENGTH 20 // the sequence can hold up to 20 steps

// function prototypes
void SystemClock_Config(void);
void LCD_Clear(void);
void Scroll_String_LCD(char *, uint8_t, unsigned int);
void Show_Intro(void);
void Write_SR_LCD(uint8_t);
void LCD_nibble_write(uint8_t, uint8_t);
void Write_Instr_LCD(uint8_t);
void Write_Char_LCD(uint8_t);
void Write_String_LCD(char *);
void LCD_Init(void);
void Keypad_Init(void);
uint8_t Read_Keypad(void);
void Delay_ms(uint32_t);
void Init_LED0(void);
void Init_LED1(void);
void Init_LED2(void);
void Init_LED3(void);
void Init_LEDs(void);
void LED_On(uint8_t);
void LED_Off(uint8_t);
void LEDs_AllOff(void);
void Init_Buzzer(void);
void Buzzer_Tone(uint32_t, uint32_t);
void Buzzer_Off(void);
void playStep(uint8_t, uint32_t);
void playError(void);
int Get_Button(void);
void Show_Step(int);
void Add_To_Sequence(void);
void Play_Sequence(void);
int Get_Player_Input(void);
void Write_Number_LCD(int);
void Select_Difficulty(void);
void Game_Over(void);
void Win_Screen(void);
void Game_Loop(void);
void Delay_us(uint32_t);

int sequence[MAX_LENGTH]; // the list of LEDs. Each spot holds 0, 1, 2, or 3
int sequence_length = 0;  // how many steps are in the list right now

// these three get set when the player picks a level
int led_on_time = 400; // how long each LED stays lit (ms)
int gap_time = 200;    // pause between LEDs (ms)
int rounds_to_win = 8; // how long the list must get for the player to win

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  LCD_Init();
  Keypad_Init();
  Init_LEDs();
  Init_Buzzer();

  Show_Intro();

  while (1)
  {
    Game_Loop();
  }
}

// Other functions

// Waits until the player presses one of the four push buttons (SW5, SW4, SW3, SW2).
// The buttons share the keypad row lines, so Read_Keypad() reports them as
// keys 1, 4, 7, and 14. The keypad keys in those spots send
// the same codes, so they work too. Any other key is ignored
// Returns 0, 1, 2, or 3 so it matches LED 0, 1, 2, or 3
int Get_Button(void)
{
  int key;

  while (1) // keep asking until we get a valid button
  {
    key = Read_Keypad();

    if (key == 1) // SW5, under LED0
    {
      return 0;
    }
    else if (key == 4) // SW4, under LED1
    {
      return 1;
    }
    else if (key == 7) // SW3, under LED2
    {
      return 2;
    }
    else if (key == 14) // SW2, under LED3
    {
      return 3;
    }
    // any other key is ignored, so we loop and wait again
  }
}

// Lights one LED and plays its tone, then waits a short gap
void Show_Step(int led)
{
  playStep(led, led_on_time); // LED on + tone, then both turn off
  Delay_ms(gap_time);         // short pause before the next one
}

// helper function to clear LCD
void LCD_Clear(void)
{
  Write_Instr_LCD(0x01); // clears screen
  Delay_ms(2);           // clear needs 2ms
}

// Adds one new random LED to the end of the list
void Add_To_Sequence(void)
{
  if (sequence_length < MAX_LENGTH) // make sure the list isn't full
  {
    // % 4 keeps only the remainder after dividing by 4,
    // so the answer is always 0, 1, 2, or 3.
    sequence[sequence_length] = rand() % 4;

    sequence_length = sequence_length + 1;
  }
}

// Plays the whole list from the beginning
void Play_Sequence(void)
{
  int i;

  for (i = 0; i < sequence_length; i = i + 1)
  {
    Show_Step(sequence[i]); // light up the LED at spot i
  }
}

// Checks the player's presses against the list.
// Returns 1 if every press was right.
// Returns 0 as soon as one press is wrong.
int Get_Player_Input(void)
{
  int i;
  int button;

  for (i = 0; i < sequence_length; i = i + 1)
  {
    button = Get_Button(); // wait for one press
    Show_Step(button);     // light that LED so the player sees it

    if (button != sequence[i]) // does it match spot i in the list?
    {
      return 0; // wrong, so stop right away
    }
  }

  return 1; // made it through the whole list
}

// Shows a number (0 to 99) on the LCD where the cursor is.
// The LCD wants characters, not numbers, so we add '0' to turn
// a digit like 5 into the character '5'.
void Write_Number_LCD(int number)
{
  int tens = number / 10; // 14 / 10 = 1
  int ones = number % 10; // 14 % 10 = 4

  if (tens > 0) // skip the tens digit for 0-9
  {
    Write_Char_LCD('0' + tens);
  }
  Write_Char_LCD('0' + ones);
}

// Asks the player for a level, then sets the speed and the length to win
void Select_Difficulty(void)
{
  int key = 0;

  LCD_Clear();
  Write_Instr_LCD(0x80); // first line
  Write_String_LCD("1=Easy 2=Medium");
  Write_Instr_LCD(0xC0); // second line
  Write_String_LCD("3=Hard");

  while (key < 1 || key > 3) // only accept 1, 2, or 3
  {
    key = Read_Keypad();
  }

  if (key == 1) // easy: slow and short
  {
    led_on_time = 1000;
    gap_time = 300;
    rounds_to_win = 5;
  }
  else if (key == 2) // medium
  {
    led_on_time = 800;
    gap_time = 200;
    rounds_to_win = 8;
  }
  else // hard: fast and long
  {
    led_on_time = 600;
    gap_time = 100;
    rounds_to_win = 12;
  }
}

// Player made a mistake
void Game_Over(void)
{
  LCD_Clear();
  Write_Instr_LCD(0x80);
  Write_String_LCD("Game Over   [*]");
  Write_Instr_LCD(0xC0);
  Write_String_LCD("Score: ");
  Write_Number_LCD(sequence_length - 1); // rounds they finished

  playError(); // all 4 LEDs + low buzz

  while (Read_Keypad() != 14) // wait until * is pressed
  {
  }
}

// Player got through the whole game
void Win_Screen(void)
{
  LCD_Clear();
  Write_Instr_LCD(0x80);
  Write_String_LCD("You win!    [*]");
  Write_Instr_LCD(0xC0);
  Write_String_LCD("Score: ");
  Write_Number_LCD(sequence_length);

  while (Read_Keypad() != 14) // wait until * is pressed
  {
  }
}

// One full game, from picking a level to winning or losing
void Game_Loop(void)
{
  int playing = 1; // 1 = still playing, 0 = game is over

  Select_Difficulty();

  // Start the random numbers somewhere different each game.
  // HAL_GetTick() is the time since power on, and every player
  // takes a different amount of time to pick a level.
  srand(HAL_GetTick());

  sequence_length = 0; // start with an empty list

  while (playing == 1)
  {
    Add_To_Sequence(); // one new random LED each round

    // show the round number
    LCD_Clear();
    Write_Instr_LCD(0x80);
    Write_String_LCD("Round: ");
    Write_Number_LCD(sequence_length);
    Write_Instr_LCD(0xC0);
    Write_String_LCD("Watch...");
    Delay_ms(500);

    Play_Sequence(); // game shows the list

    // now it's the player's turn
    Write_Instr_LCD(0xC0);
    Write_String_LCD("Your turn!");

    if (Get_Player_Input() == 0) // wrong press
    {
      Game_Over();
      playing = 0;
    }
    else if (sequence_length >= rounds_to_win) // right, and list is long enough
    {
      Win_Screen();
      playing = 0;
    }
    else // right, so keep going
    {
      LCD_Clear();
      Write_Instr_LCD(0x80);
      Write_String_LCD("Correct!");
      Delay_ms(800);
    }
  }
}

// scrolls message that displays the instructions right to left
void Scroll_String_LCD(char *msg, uint8_t line_addr, unsigned int speed)
{
  int len = 0; // length of message
  // i tracks where the message is in its scroll
  // j is the loop counter for the 16 columns
  int i, j;

  while (msg[len] != 0)
    len++; // counts characters until it hits end (0)

  // start with the message just off the right edge, end with it just off the left
  for (i = -16; i <= len; i++)
  {
    Write_Instr_LCD(line_addr); // puts cursor at start of line
    for (j = 0; j < 16; j++)
    {
      int idx = i + j;           // if left edge is at char i , then col j shows char i+j
      if (idx < 0 || idx >= len) // if idx is neg or len or more, it's before the start of message or past the end
        Write_Char_LCD(' ');     // so draw a space
      else
        Write_Char_LCD(msg[idx]);
    }
    Delay_ms(speed); // controls speed of message
  }
}

void Show_Intro(void)
{
  // Screen 1: welcome
  LCD_Clear();
  Write_Instr_LCD(0x80); // message displays on first line
  Write_String_LCD("Welcome to the");
  Write_Instr_LCD(0xC0); // message displays on second line
  Write_String_LCD("Simon Game [*]");
  while (Read_Keypad() != 14)
  {
  } // 14 = *

  // Screen 2: scrolling instructions
  LCD_Clear();
  Write_Instr_LCD(0x80); // first line
  Write_String_LCD("Instructions:");
  Scroll_String_LCD("Press the switch buttons in the same order as the flashing LEDs", 0xC0, 500);

  // Screen 3: start prompt
  LCD_Clear();
  Write_Instr_LCD(0x80);
  Write_String_LCD("Press * to start");
  while (Read_Keypad() != 14)
  {
  }
}

// LED initialization and control lives here
void Init_LED0(void)
{
  uint32_t temp;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN; // enable the GPIOA clock

  temp = GPIOA->MODER;
  temp &= ~(0x03 << (2 * 1));
  temp |= (0x01 << (2 * 1)); // PA1 as output
  GPIOA->MODER = temp;

  temp = GPIOA->OTYPER;
  temp &= ~(0x01 << 1); // enable push-pull
  GPIOA->OTYPER = temp;

  temp = GPIOA->PUPDR;
  temp &= ~(0x03 << (2 * 1)); // no pull-up/down
  GPIOA->PUPDR = temp;
}

void Init_LED1(void)
{
  uint32_t temp;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN; // enable the GPIOA clock

  temp = GPIOA->MODER;
  temp &= ~(0x03 << (2 * 0));
  temp |= (0x01 << (2 * 0)); // PA0 as output
  GPIOA->MODER = temp;

  temp = GPIOA->OTYPER;
  temp &= ~(0x01 << 0); // enable push-pull
  GPIOA->OTYPER = temp;

  temp = GPIOA->PUPDR;
  temp &= ~(0x03 << (2 * 0)); // no pull-up/down
  GPIOA->PUPDR = temp;
}

void Init_LED2(void)
{
  uint32_t temp;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN; // enable the GPIOC clock

  temp = GPIOC->MODER;
  temp &= ~(0x03 << (2 * 7));
  temp |= (0x01 << (2 * 7)); // PC7 as output
  GPIOC->MODER = temp;

  temp = GPIOC->OTYPER;
  temp &= ~(0x01 << 7); // enable push-pull
  GPIOC->OTYPER = temp;

  temp = GPIOC->PUPDR;
  temp &= ~(0x03 << (2 * 7)); // no pull-up/down
  GPIOC->PUPDR = temp;
}

void Init_LED3(void)
{
  uint32_t temp;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN; // enable GPIOC clock

  temp = GPIOC->MODER;
  temp &= ~(0x03 << (2 * 8));
  temp |= (0x01 << (2 * 8)); // PC8 as output
  GPIOC->MODER = temp;

  temp = GPIOC->OTYPER;
  temp &= ~(0x01 << 8); // disable push-pull
  GPIOC->OTYPER = temp;

  temp = GPIOC->PUPDR;
  temp &= ~(0x03 << (2 * 8)); // no pull-up/down
  GPIOC->PUPDR = temp;
}

// this initializes all 4 LEDs and makes sure they are in their off state
void Init_LEDs(void)
{
  Init_LED0();
  Init_LED1();
  Init_LED2();
  Init_LED3();
  LEDs_AllOff();
}

// turn on the specific LED by setting the ODR output high
void LED_On(uint8_t n)
{
  switch (n)
  {
  case 0:
    GPIOA->ODR |= (1 << 1);
    break;
  case 1:
    GPIOA->ODR |= (1 << 0);
    break;
  case 2:
    GPIOC->ODR |= (1 << 7);
    break;
  case 3:
    GPIOC->ODR |= (1 << 8);
    break;
  default:
    break;
  }
}

// this function turns off specific LED by clearing the ODR output bits low
void LED_Off(uint8_t n)
{
  switch (n)
  {
  case 0:
    GPIOA->ODR &= ~(1 << 1);
    break;
  case 1:
    GPIOA->ODR &= ~(1 << 0);
    break;
  case 2:
    GPIOC->ODR &= ~(1 << 7);
    break;
  case 3:
    GPIOC->ODR &= ~(1 << 8);
    break;
  default:
    break;
  }
}

// turns off all the LEDs simultaneously
void LEDs_AllOff(void)
{
  LED_Off(0);
  LED_Off(1);
  LED_Off(2);
  LED_Off(3);
}

// the buzzer lives here

void Init_Buzzer(void)
{
  uint32_t temp;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN; // enable GPIOC clock

  temp = GPIOC->MODER;
  temp &= ~(0x03 << (2 * 9));
  temp |= (0x01 << (2 * 9)); // PC9 as output
  GPIOC->MODER = temp;

  temp = GPIOC->OTYPER;
  temp &= ~(0x01 << 9); // push-pull
  GPIOC->OTYPER = temp;

  temp = GPIOC->PUPDR;
  temp &= ~(0x03 << (2 * 9)); // no pull-up/down
  GPIOC->PUPDR = temp;

  Buzzer_Off(); // the buzzer starts off silent
}

// this blocks microsecond delay using the ARM Cortex-M SysTick hardware counter
// this I found out was required to generate Hz square waves we can hear for a buzzer
void Delay_us(uint32_t us)
{
  uint32_t start = SysTick->VAL;
  uint32_t ticks = us * (HAL_RCC_GetHCLKFreq() / 1000000U);
  uint32_t load = SysTick->LOAD + 1U;
  uint32_t elapsed = 0;

  while (elapsed < ticks)
  {
    uint32_t now = SysTick->VAL;
    if (now <= start)
      elapsed += (start - now);
    else
      elapsed += (start + load - now); // handle SysTick counter wrap-around
    start = now;
  }
}

// generates a square wave for PC9 for duration_ms
void Buzzer_Tone(uint32_t note_index, uint32_t duration_ms)
{
  const uint32_t half_periods_us[] = {1911, 1517, 1276, 956, 3822}; // half-periods in microseconds
  uint32_t hp = (note_index < 5U) ? half_periods_us[note_index] : 1517U;

  uint32_t total_us = duration_ms * 1000U;
  uint32_t cycles = total_us / (2U * hp);

  for (uint32_t i = 0; i < cycles; i++)
  {
    GPIOC->ODR |= (1U << 9); // PC9 high half-period
    Delay_us(hp);
    GPIOC->ODR &= ~(1U << 9); // PC9 low half-period
    Delay_us(hp);
  }
}

// makes the buzzer connection low so no current flows to make sounds
void Buzzer_Off(void)
{
  GPIOC->ODR &= ~(1 << 9);
}

// lights up LED that was specified and play its matching music tone for duration_ms
void playStep(uint8_t n, uint32_t duration_ms)
{
  if (n > 3)
    return;

  LED_On(n);
  Buzzer_Tone(n + 1, duration_ms);
  LED_Off(n);
  Buzzer_Off();
}

// this flashes all LEDs and plays 500 ms low pitch buzz when player makes error
void playError(void)
{
  for (uint8_t i = 0; i < 4; i++)
    LED_On(i);
  Buzzer_Tone(4, 500);
  LEDs_AllOff();
  Buzzer_Off();
}

void Write_SR_LCD(uint8_t temp)
{
  int i;
  uint8_t mask = 0b10000000;

  for (i = 0; i < 8; i++)
  {
    if ((temp & mask) == 0)
      GPIOB->ODR &= ~(1 << 5);
    else
      GPIOB->ODR |= (1 << 5);

    // Sclck
    GPIOA->ODR &= ~(1 << 5);
    GPIOA->ODR |= (1 << 5);

    mask = mask >> 1;
  }

  // Latch
  GPIOA->ODR |= (1 << 10);
  GPIOA->ODR &= ~(1 << 10);
}

void LCD_nibble_write(uint8_t temp, uint8_t s)
{
  if (s == 0)
  { // s=0 -> writing a command
    temp = temp & 0xF0;
    temp = temp | 0x02; // RS=0, EN=high
    Write_SR_LCD(temp);
    temp = temp & 0xFD; // EN=low -> Latches data
    Write_SR_LCD(temp);
  }
  else if (s == 1)
  { // s=1 -> writing data (a character)
    temp = temp & 0xF0;
    temp = temp | 0x03; // RS=1, EN=high
    Write_SR_LCD(temp);

    temp = temp & 0xFD; // EN=low
    Write_SR_LCD(temp);
  }
}

void Write_Instr_LCD(uint8_t code) // executes a command
{
  LCD_nibble_write(code & 0xF0, 0); // high nibble, s=0 (data)
  code = code << 4;
  LCD_nibble_write(code, 0); // low nibble
}

void Write_Char_LCD(uint8_t code) // displays a character
{
  LCD_nibble_write(code & 0xF0, 1); // high nibble, s=1 (command)
  code = code << 4;
  LCD_nibble_write(code, 1); // low nibble
}

void Write_String_LCD(char *temp) // displays a whole string
{
  int i = 0;
  while (temp[i] != 0)
  {
    Write_Char_LCD(temp[i]);
    i = i + 1;
  }
}

void LCD_Init()
{

  uint32_t temp;

  // PB5 = MOSI (data), PA5 = shift clock, PA10 = latch/CS

  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN; // enable GPIOA
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN; // enable GPIOB

  // PB5, PA5, PA10 output, push-pull, no pull-up/down
  temp = GPIOA->MODER;
  temp &= ~(0x03 << (2 * 5));
  temp |= (0x01 << (2 * 5));
  temp &= ~(0x03 << (2 * 10));
  temp |= (0x01 << (2 * 10));
  GPIOA->MODER = temp;

  temp = GPIOA->OTYPER;
  temp &= ~(0x01 << 5);
  temp &= ~(0x01 << 10);
  GPIOA->OTYPER = temp;

  temp = GPIOA->PUPDR;
  temp &= ~(0x03 << (2 * 5));
  temp &= ~(0x03 << (2 * 10));
  GPIOA->PUPDR = temp;

  temp = GPIOB->MODER;
  temp &= ~(0x03 << (2 * 5));
  temp |= (0x01 << (2 * 5));
  GPIOB->MODER = temp;

  temp = GPIOB->OTYPER;
  temp &= ~(0x01 << 5);
  GPIOB->OTYPER = temp;

  temp = GPIOB->PUPDR;
  temp &= ~(0x03 << (2 * 5));
  GPIOB->PUPDR = temp;

  Delay_ms(20);
  LCD_nibble_write(0x30, 0);
  Delay_ms(5);
  LCD_nibble_write(0x30, 0);
  Delay_ms(1);
  LCD_nibble_write(0x30, 0);
  Delay_ms(1);
  LCD_nibble_write(0x20, 0);
  Delay_ms(1); // now switched into 4-bit mode

  Write_Instr_LCD(0x28);
  Delay_ms(5);
  Write_Instr_LCD(0x0C); // display on and cursor invisible
  Delay_ms(5);
  Write_Instr_LCD(0x06);
  Delay_ms(5);
  Write_Instr_LCD(0x01);
  Delay_ms(5);
}

void Keypad_Init(void)
{
  uint32_t temp;

  // enable GPIOB clock
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;

  // configure input
  // row0 to 3 are PB11, PB10, PB9, PB8
  temp = GPIOB->MODER;
  temp &= ~(0x03 << (2 * 11));
  temp &= ~(0x03 << (2 * 10));
  temp &= ~(0x03 << (2 * 9));
  temp &= ~(0x03 << (2 * 8));
  GPIOB->MODER = temp;

  temp = GPIOB->OTYPER;
  temp &= ~(0x01 << 11);
  temp &= ~(0x01 << 10);
  temp &= ~(0x01 << 9);
  temp &= ~(0x01 << 8);
  GPIOB->OTYPER = temp;

  temp = GPIOB->PUPDR;
  temp &= ~(0x03 << (2 * 11));
  temp &= ~(0x03 << (2 * 10));
  temp &= ~(0x03 << (2 * 9));
  temp &= ~(0x03 << (2 * 8));
  GPIOB->PUPDR = temp;

  // Col 0 to 3 are PB1, PB2, PB3, PB4
  // configure output
  temp = GPIOB->MODER;
  temp &= ~(0x03 << (2 * 1));
  temp |= (0x01 << (2 * 1));
  temp &= ~(0x03 << (2 * 2));
  temp |= (0x01 << (2 * 2));
  temp &= ~(0x03 << (2 * 3));
  temp |= (0x01 << (2 * 3));
  temp &= ~(0x03 << (2 * 4));
  temp |= (0x01 << (2 * 4));
  GPIOB->MODER = temp;

  temp = GPIOB->OTYPER;
  temp &= ~(0x01 << 1);
  temp &= ~(0x01 << 2);
  temp &= ~(0x01 << 3);
  temp &= ~(0x01 << 4);
  GPIOB->OTYPER = temp;

  temp = GPIOB->PUPDR;
  temp &= ~(0x03 << (2 * 1));
  temp &= ~(0x03 << (2 * 2));
  temp &= ~(0x03 << (2 * 3));
  temp &= ~(0x03 << (2 * 4));
  GPIOB->PUPDR = temp;
}

uint8_t Read_Keypad(void)
{
  uint8_t a;

  // Set all columns high and wait for a keypress
  GPIOB->ODR |= (1 << 1);
  GPIOB->ODR |= (1 << 2);
  GPIOB->ODR |= (1 << 3);
  GPIOB->ODR |= (1 << 4);

  while ((GPIOB->IDR & (0x1 << 8)) == 0 &&
         (GPIOB->IDR & (0x1 << 9)) == 0 &&
         (GPIOB->IDR & (0x1 << 10)) == 0 &&
         (GPIOB->IDR & (0x1 << 11)) == 0)
  {
  }

  Delay_ms(25); // Debounce

  // Scanning
  while (1)
  {
    GPIOB->ODR &= ~(1 << 1);
    GPIOB->ODR &= ~(1 << 2);
    GPIOB->ODR &= ~(1 << 3);
    GPIOB->ODR &= ~(1 << 4);

    // Scan Col 0 - PB1
    GPIOB->ODR |= (1 << 1);
    Delay_ms(2);
    if ((GPIOB->IDR & (0x1 << 8)) != 0)
    {
      a = 1;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 9)) != 0)
    {
      a = 4;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 10)) != 0)
    {
      a = 7;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 11)) != 0)
    {
      a = 14;
      break;
    }

    // Scan Col 1 - PB2
    GPIOB->ODR &= ~(1 << 1);
    Delay_ms(2);
    GPIOB->ODR |= (1 << 2);
    Delay_ms(2);
    if ((GPIOB->IDR & (0x1 << 8)) != 0)
    {
      a = 2;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 9)) != 0)
    {
      a = 5;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 10)) != 0)
    {
      a = 8;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 11)) != 0)
    {
      a = 0;
      break;
    }

    // Scan Col 2 - PB3
    GPIOB->ODR &= ~(1 << 2);
    Delay_ms(2);
    GPIOB->ODR |= (1 << 3);
    Delay_ms(2);
    if ((GPIOB->IDR & (0x1 << 8)) != 0)
    {
      a = 3;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 9)) != 0)
    {
      a = 6;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 10)) != 0)
    {
      a = 9;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 11)) != 0)
    {
      a = 15;
      break;
    }

    // Scan Col 3 - PB4
    GPIOB->ODR &= ~(1 << 3);
    Delay_ms(2);
    GPIOB->ODR |= (1 << 4);
    Delay_ms(2);
    if ((GPIOB->IDR & (0x1 << 8)) != 0)
    {
      a = 10;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 9)) != 0)
    {
      a = 11;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 10)) != 0)
    {
      a = 12;
      break;
    }
    if ((GPIOB->IDR & (0x1 << 11)) != 0)
    {
      a = 13;
      break;
    }
  }

  // Debouncing the keypad
  // Wait for button release
  GPIOB->ODR |= (1 << 1);
  GPIOB->ODR |= (1 << 2);
  GPIOB->ODR |= (1 << 3);
  GPIOB->ODR |= (1 << 4);

  while (!((GPIOB->IDR & (0x1 << 8)) == 0 &&
           (GPIOB->IDR & (0x1 << 9)) == 0 &&
           (GPIOB->IDR & (0x1 << 10)) == 0 &&
           (GPIOB->IDR & (0x1 << 11)) == 0))
  {
  }

  Delay_ms(25);
  return (a);
}

// Waits the given number of milliseconds.
void Delay_ms(uint32_t ms)
{
  HAL_Delay(ms);
}

// Set up the system clock
// ! IMPORTANT ! This function is generated by STM32CubeMX and should not be modified
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  // Configure the main internal regulator output voltage
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  // Initializes the RCC Oscillators according to the specified parameters
  //  in the RCC_OscInitTypeDef structure.
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  // Initializes the CPU, AHB and APB buses clocks
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

// This function is called whenever there is an error, such as illegal memory access
void Error_Handler(void)
{
  // We don't really need to do anything for errors, so just stay here forever
  __disable_irq();
  while (1)
  {
  }
}

// ! IMPORTANT ! All code below this line is generated by STM32CubeMX and should not be modified
#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
