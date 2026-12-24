# Simon Game on an STM32

This last semester I worked with a partner, Adyson Wylie, to create a Simon game on an STM32 microcontroller. The game starts out with the LCD introducing the game and presenting instructions on how to play. The LEDs light up in a sequence, and then the user repeats it using the switch buttons below the LEDs. There are three levels: easy, medium, and hard. The higher the level, the faster the speed and the longer the sequence. To spice things up, we added a buzzer that syncs up with the LEDs, playing a short pitch when each one lights and an error noise when the user gets the sequence wrong.

Built for ECE 3130 (Microcontroller Engineering), Fall 2026.

![The board: LCD, LEDs, push buttons, keypad](docs/images/hardware-setup.png)

## Demo

- [Demo video 1](https://drive.google.com/file/d/1BLrKV6fzExHHAQh8sRUea7V5iZx9pydB)
- [Demo video 2](https://drive.google.com/file/d/1jkgGpc0NRTnKbJTlBsImhAdM_-4YiGZ2)
- [Demo video 3](https://drive.google.com/file/d/16OUv27eJLQ8QdPIQBwd4UVmxLK-FCu-E)

## How to play

1. Power on. The LCD shows a welcome screen. Press `*`.
2. The instructions scroll across the bottom line. Then it says "Press * to start". Press `*` again.
3. Pick a level on the keypad: `1` easy, `2` medium, `3` hard.
4. Watch the LEDs. Each one plays its own pitch.
5. Repeat the sequence with the push buttons under the LEDs (SW5 is under LED0, SW2 is under LED3). Keypad keys `1`, `4`, `7`, and `*` do the same thing.
6. Get it right and the next round adds one more step. Get it wrong and all four LEDs light up, the buzzer plays a low error tone, and the LCD shows your score. Press `*` to play again.

| Level  | LED on time | Gap between LEDs | Rounds to win |
| ------ | ----------- | ---------------- | ------------- |
| Easy   | 1000 ms     | 300 ms           | 5             |
| Medium | 800 ms      | 200 ms           | 8             |
| Hard   | 600 ms      | 100 ms           | 12            |

The sequence can hold up to 20 steps.

## Hardware

An STM32 Nucleo-L476RG (STM32L476RG) on a Trainer4Edu board, with the on-board LEDs, push buttons, keypad, and LCD.

| Part | Pins | Notes |
| ---- | ---- | ----- |
| LED0 to LED3 | PA1, PA0, PC7, PC8 | Show the sequence, light up again on each button press |
| Buzzer | PC9 | Different pitch per LED, lower pitch for the error sound |
| Push buttons SW5 to SW2 | PB8 to PB11 (rows) | Share the keypad row lines |
| 4x4 keypad | Columns PB1 to PB4, rows PB8 to PB11 | `*` to continue, `1` `2` `3` to pick a level |
| LCD (16x2) | PB5 data, PA5 clock, PA10 latch | Goes through a shift register, 4-bit mode |

## How the code works

Everything is in one file, [`main.c`](firmware/STM32CubeMX/Target_1/STM32CubeMX/Src/main.c), split into small functions that each do one job. The GPIO setup is done at the register level.

![Block diagram](docs/images/block-diagram.png)

- **Hardware layer:** `LED_On()`, `LED_Off()`, `Buzzer_Tone()`, `playStep()`, `playError()`, and the LCD and keypad functions. The LCD code is built in layers, from sending single bits up to printing a whole string.
- **Game layer:** `Game_Loop()` calls `Select_Difficulty()`, `Add_To_Sequence()`, `Play_Sequence()`, and `Get_Player_Input()`, then `Game_Over()` or `Win_Screen()`. Difficulty only sets three variables (`led_on_time`, `gap_time`, `rounds_to_win`), so changing it never touches the other functions.
- **Keypad:** `Read_Keypad()` drives one column at a time, reads the rows, and waits 25 ms to debounce. `Get_Button()` ignores every key that isn't one of the four game buttons.
- **Buzzer:** The sound is a square wave on PC9. A millisecond delay is too coarse for that, so `Delay_us()` counts SysTick ticks to get microsecond timing. The LED pitches are roughly 262, 330, 392, and 523 Hz, and the error sound is roughly 131 Hz.
- **Random numbers:** `srand()` is seeded with `HAL_GetTick()` after the player picks a level. Every player takes a different amount of time, so every game is different.
- **Interrupts:** Only SysTick. The game waits for the player at set points, so the keypad and buttons are polled instead of using EXTI. We didn't use PWM or the ADC either.

## Building it

1. Open `firmware/Flashing_LED0.uvprojx` in Keil µVision. (The project is still named `Flashing_LED0` because it started from the lab template.)
2. The STM32 HAL drivers aren't in this repo because they're about 97 MB. Generate them with STM32CubeMX using `firmware/STM32CubeMX/Target_1/STM32CubeMX/STM32CubeMX.ioc`, or copy the `Drivers` folder from your course template into `firmware/STM32CubeMX/Target_1/STM32CubeMX/`.
3. Build and flash to the board.

## Repo layout

```
docs/       Final report and images
firmware/   Keil + STM32CubeMX project (main.c is under STM32CubeMX/Target_1/STM32CubeMX/Src/)
```

The full write-up, with pseudocode, flowcharts, and the testing table, is in [`docs/ECE3130_Simon_Game_Final_Report.docx`](docs/ECE3130_Simon_Game_Final_Report.docx).

## What we'd change

- Drive the buzzer through a transistor instead of straight from PC9.
- Add a mute button and a volume control.
- Use symbols or a language option instead of English-only text on the LCD.
- Put the chip to sleep between button presses and wake it with interrupts.

## Who did what

- **Adyson Wylie:** hardware and I/O (LEDs, buzzer, buttons).
- **[YOUR NAME]:** game logic (random sequence, difficulty levels, checking the player's presses).

We agreed on function names before writing any code so we could work at the same time and put the pieces together at the end.
