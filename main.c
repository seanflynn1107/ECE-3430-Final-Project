#include <ti/devices/msp/msp.h>
#include "../LP_MSPM0G3507/bsp.h"
#include "../LP_MSPM0G3507/timer.h"
#include "../LP_MSPM0G3507/mspm0g350x_int.h"
#include "FSM.h"
#include "song_lib.h"
#include "../LP_MSPM0G3507/MKII.h"
#include "../LP_MSPM0G3507/LCD.h"
#include "../LP_MSPM0G3507/ADC.h"
#include "music.h"


// Need to reduce clock frequency to use 16-bit timers.
#define PROJECT_CLOCK_FREQUENCY 4000000
#define PROJECT_ONE_MICROSECOND_DELAY 4

#define JOYSTICK_ADC_CHANNEL 2
#define JOYSTICK_LEFT_THRESHOLD 1365
#define JOYSTICK_RIGHT_THRESHOLD 2730

#define SONG_CATALOG_COUNT (sizeof(SongCatalog) / sizeof(SongCatalog[0]))

#define BP_S1_POL_RISING      ((uint32_t)GPIO_POL_RISING << (2 * (BP_S1_PIN)))
#define BP_S1_POL_FALLING     ((uint32_t)GPIO_POL_FALLING << (2 * (BP_S1_PIN)))
#define BP_S1_INTERRUPT       GPIOA_INT_IRQn

// Push Button S2 (J4.32 -> PA12) Interrupt Defines
#define BP_S2_POL_RISING      ((uint32_t)GPIO_POL_RISING << (2 * (BP_S2_PIN)))
#define BP_S2_POL_FALLING     ((uint32_t)GPIO_POL_FALLING << (2 * (BP_S2_PIN)))
#define BP_S2_INTERRUPT       GPIOA_INT_IRQn





// Enums and structs
typedef enum {
    JOYSTICK_LEFT,
    JOYSTICK_CENTER,
    JOYSTICK_RIGHT
} JoystickState;

// Defines for PWM
typedef enum {up,down} PWM_direction;

typedef struct {
    uint32_t duty_cycle;        // units = percent
    uint32_t period;            // units = clock cycles
    uint32_t delta;             // units = clock cycles
    
    const Note *Song;                 // pointer to song array
    uint32_t noteIndex;         // which note is currently playing 
    uint32_t ticksRemaining;    // how many ticks for this note is remaining ( how many more interrupt ticks)
    uint32_t songLength;
} PWM_s; // for the pulses for the notes. 

typedef struct {
    const char *name;
    const Note *notes;
    uint32_t noteCount;
} SongEntry;

static const SongEntry SongCatalog[] = {
    {"Happy Birthday", HappyBirthday, sizeof(HappyBirthday) / sizeof(Note)},
    {"Mary Had a Little Lamb", MaryHadALittleLamb, sizeof(MaryHadALittleLamb) / sizeof(Note)},
    {"We Wish You a Merry Christmas", merryChristmas, sizeof(merryChristmas) / sizeof(Note)}
};

// Define PWM structure
typedef struct {
    PWM_s PWM;
    FSMType FSM;
} PWM_FSM_s; // object that contains FSMtype from last assessment and PWM defined above.

ADC_Config JoystickADCConfig = {
    .channel = JOYSTICK_ADC_CHANNEL,
    .reference = ADCVREF_VDDA,
    .ClockFrequency = PROJECT_CLOCK_FREQUENCY
};

// Function prototypes
void UpdatePWMDutyCycle(PWM_s *ptr);
void PlayNote(PWM_s *ptr);
void setLEDState(void *FSM);

void UpdateLCD(PWM_FSM_s *control);
void LCD_PrintLine(uint32_t column, uint32_t row, char *text);
void LCD_PrintSongName(const char *name);

void TimerG8CallbackFunction(void *CallbackObject);
void Group1CallbackFunction(void *CallbackObject);
void InitializeButtonInterrupts(void);


 // Global variables
volatile bool lcdUpdateFlag = true; // a flag to signal lcd to update
volatile bool noteUpdateFlag = false; // a flag to signal the note has changed
volatile JoystickState joystickState = JOYSTICK_CENTER;
volatile bool joystickStateChanged = false; // Clear after the foreground handles the change.
bool lastStatusPlayed = false; // means was on stop. 

// Global variable for Timer G8 interrupt callback function.
Callback_s Group1 = {(void *)0, Group1CallbackFunction};   // for BPS1 and BPS2
Callback_s TimerG8 = {(void *)0, TimerG8CallbackFunction}; // for LED2


// Timer 8 used for time delay.
Timer_ClockConfig TimerG8ClockConfig = { // configure each of the clocks. G8 for gernal clock counting towards zero event and A1 for note PWM generation
 .clockSel = GPTIMER_CLKSEL_BUSCLK_SEL_ENABLE,
 .divideRatio = GPTIMER_CLKDIV_RATIO_DIV_BY_1,
 .prescale = 7
}; // 4 MHz timer clock / 4000 counts = 1 kHz (1 ms per tick)

Timer_TimerConfig TimerG8TimerConfig = {
 .period = (PROJECT_CLOCK_FREQUENCY / 1000U) - 1U,
 .timerMode = (GPTIMER_CTRCTL_CM_DOWN | GPTIMER_CTRCTL_REPEAT_REPEAT_1)
};

Timer_InterruptConfig TimerG8InterruptConfig = {
    .imask = GPTIMER_CPU_INT_IMASK_Z_SET,   // interrupt on the Zero event
    .priority = 2,
    .IRQnum = TIMG8_INT_IRQn // interrupt line is from the TIMG8
};

//timer clock frequency / note frequency = period for notes.
// must use TIMA1 because that is what is connected to PB4
Timer_ClockConfig TimerA1ClockConfig = {
    .clockSel = GPTIMER_CLKSEL_BUSCLK_SEL_ENABLE,
    .divideRatio = GPTIMER_CLKDIV_RATIO_DIV_BY_1,
    .prescale = 7
};

Timer_TimerConfig TimerA1TimerConfig = {
    .period = 1000,
    .timerMode = (GPTIMER_CTRCTL_CM_DOWN | GPTIMER_CTRCTL_REPEAT_REPEAT_1)
};

Timer_PWMConfig TimerA1PWMConfig = {
    .index = PB4INDEX,
    .iomuxMode = (IOMUX_PINCM_PC_CONNECTED | IOMUX_MODE4), // PB4 mod 4 = TIMA1_C0
    .ccr = 0,
    .ccpd = GPTIMER_CCPD_C0CCP0_OUTPUT,
    .ccctl = GPTIMER_CCCTL_01_COC_COMPARE,
    .octl = GPTIMER_OCTL_01_CCPO_FUNCVAL,
    .ccact = (GPTIMER_CCACT_01_CDACT_CCP_LOW | GPTIMER_CCACT_01_LACT_CCP_HIGH),
    .duty = 0
};


int main(void) {
    uint32_t selectedSongIndex = 0;
    
    PWM_FSM_s control = {
    .PWM = {0, 1000, 0, SongCatalog[0].notes, 0, 0, SongCatalog[0].noteCount},
    .FSM = {
        .CurrentFSMState = STOP,
        .BPS1 = false,
        .BPS2 = false,
        .OutputFuncPtr = setLEDState
    } // define and init a PWM and FSM containing object called control -- controls everything
};

    InitializeLaunchpad(CLOCK_FREQUENCY);
    InitializeBoosterpack(CLOCK_FREQUENCY);

    // PA25 is connected to ADC0 channel 2 (MKII joystick X).
    IOMUX->SECCFG.PINCM[PA25INDEX] = IOMUX_PINCM_PC_CONNECTED;
    InitializeADC(ADC0, &JoystickADCConfig);

    LCD_Init();
    LCD_SetTextColor(LCD_WHITE);
    RunFSMSelfTest(&control.FSM);

    control.FSM.OutputFuncPtr(&control.FSM);

    Group1.CallbackObject = (void*) &control; // object for buttons
    TimerG8.CallbackObject = (void*) &control; // object for timer for zero event
    InitializeButtonInterrupts(); // enable s1 and s2 as interrupts

    // Configure timer A1 to generate the buzzer note output.
    InitializeTimerClock(TIMA1, &TimerA1ClockConfig);
    InitializeTimerCompare(TIMA1, &TimerA1TimerConfig);
    InitializeTimerPWM(TIMA1, &TimerA1PWMConfig);
    TIMA1->COUNTERREGS.CC_01[0] = 0; // to start the buzzer sound off
    EnableTimer(TIMA1);

    __disable_irq();

    // Configure timer G8 to use for the time delay.
    InitializeTimerClock(TIMG8, &TimerG8ClockConfig);
    InitializeTimerCompare(TIMG8, &TimerG8TimerConfig);
    InitializeTimerInterrupt(TIMG8, &TimerG8InterruptConfig);
    EnableTimer(TIMG8);

    __enable_irq();
    
    LCD_PrintLine(5, 0, "MUSIC PLAYER");
    LCD_PrintSongName(SongCatalog[selectedSongIndex].name);
    LCD_PrintLine(0, 4, "Current Note: ");
    LCD_PrintLine(0, 6, "Status: STOPPED");
    LCD_PrintLine(0, 8, "S1: START  S2: STOP");
    LCD_PrintLine(0, 9, "Joystick L/R: Songs");
    LCD_PrintLine(0, 10, "Joystick: CENTER");
    
    while (1) {
        if (joystickStateChanged) {
            JoystickState currentJoystickState;
            const char *joystickText;

            __disable_irq();
            currentJoystickState = joystickState;
            joystickStateChanged = false;
            __enable_irq();

            switch (currentJoystickState) {
                case JOYSTICK_LEFT:
                    joystickText = "Joystick: LEFT";
                    break;
                case JOYSTICK_RIGHT:
                    joystickText = "Joystick: RIGHT";
                    break;
                default:
                    joystickText = "Joystick: CENTER";
                    break;
            }
            LCD_PrintLine(0, 10, (char *)joystickText);

            if (currentJoystickState != JOYSTICK_CENTER) {
                __disable_irq();
                if (currentJoystickState == JOYSTICK_LEFT) {
                    selectedSongIndex = (selectedSongIndex == 0)
                        ? SONG_CATALOG_COUNT - 1
                        : selectedSongIndex - 1;
                }
                else {
                    selectedSongIndex++;
                    if (selectedSongIndex >= SONG_CATALOG_COUNT) {
                        selectedSongIndex = 0;
                    }
                }

                control.PWM.Song = SongCatalog[selectedSongIndex].notes;
                control.PWM.songLength = SongCatalog[selectedSongIndex].noteCount;
                control.PWM.noteIndex = 0;
                control.PWM.ticksRemaining = 0;
                if (control.FSM.CurrentFSMState == START) {
                    PlayNote(&control.PWM);
                }
                lcdUpdateFlag = true;
                noteUpdateFlag = true;
                __enable_irq();

                LCD_PrintSongName(SongCatalog[selectedSongIndex].name);
            }
        }

        if (lcdUpdateFlag || noteUpdateFlag) {
            UpdateLCD(&control);
        }

        __WFI(); 
    }

    return 0;
}

void InitializeButtonInterrupts(void) {
    BP_S1_PORT->POLARITY15_0 = (BP_S1_PORT->POLARITY15_0 & ~(0x3U << (2 * (BP_S1_PIN)))) | BP_S1_POL_FALLING;
    BP_S2_PORT->POLARITY15_0 = (BP_S2_PORT->POLARITY15_0 & ~(0x3U << (2 * (BP_S2_PIN)))) | BP_S2_POL_FALLING;

    BP_S2_PORT->CPU_INT.ICLR = BP_S2_MASK;
    BP_S1_PORT->CPU_INT.ICLR = BP_S1_MASK;

    BP_S1_PORT->CPU_INT.IMASK |= BP_S1_MASK; 
    BP_S2_PORT->CPU_INT.IMASK |= BP_S2_MASK;

    NVIC_EnableIRQ(GPIOA_INT_IRQn); // enable the interrupt via the GPIOA interrupt value  --  the buttons will interrupt the microcontroller.
}

void TimerG8CallbackFunction(void *CallbackObject) {
    if (TIMG8->CPU_INT.IIDX == GPTIMER_CPU_INT_IIDX_STAT_Z) { // if truly at zero event, call pwm func. pwm func changes which note / how much longer to play note 
        PWM_FSM_s *control = (PWM_FSM_s *)CallbackObject; // type case the callback object as control.

        uint32_t joystickSample = ReadADC(ADC0);
        JoystickState newJoystickState;
        if (joystickSample < JOYSTICK_LEFT_THRESHOLD) {
            newJoystickState = JOYSTICK_LEFT;
        }
        else if (joystickSample > JOYSTICK_RIGHT_THRESHOLD) {
            newJoystickState = JOYSTICK_RIGHT;
        }
        else {
            newJoystickState = JOYSTICK_CENTER;
        }

        if (newJoystickState != joystickState) {
            joystickState = newJoystickState;
            joystickStateChanged = true;
        }

        if(control->FSM.CurrentFSMState == START) { // if on state start, proceed

        uint32_t previousNote = control->PWM.noteIndex;
        UpdatePWMDutyCycle(&control->PWM);

        if(previousNote != control->PWM.noteIndex) {
            noteUpdateFlag = true;
        }
        }
    }
}

// Replace this empty function with your updated implementation.
void UpdatePWMDutyCycle(PWM_s *ptr) {//#4

    if(ptr->ticksRemaining > 0) {
        ptr->ticksRemaining--;
        if(ptr->ticksRemaining == 20) {
            TIMA1->COUNTERREGS.CC_01[0] = 0;
        }
    }

    if(ptr->ticksRemaining == 0) {
        ptr->noteIndex++;
        if(ptr->noteIndex >= ptr->songLength){
            ptr->noteIndex = 0;
        }
        PlayNote(ptr);
    }
}

void Group1CallbackFunction(void *CallbackObject) {
    PWM_FSM_s *control = (PWM_FSM_s *)CallbackObject;

    if((BP_S2_PORT->DIN31_0 & BP_S2_MASK) == 0) { // if s2 is pressed, stop.
        BP_S2_PORT->CPU_INT.ICLR = BP_S2_MASK; // set the clear to the mask of s2 button
        control->FSM.CurrentFSMState = STOP; // turn fsm to stop
        TIMA1->COUNTERREGS.CC_01[0] = 0; // silence buzzer on stop.
        lcdUpdateFlag = true; // need to update lcd

        OutputFunction(&control->FSM);        

        return;
    }

    if((BP_S1_PORT->DIN31_0 & BP_S1_MASK) == 0) { //same as above
        BP_S1_PORT->CPU_INT.ICLR = BP_S1_MASK;  // same
        if( control->FSM.CurrentFSMState != START){ // if not yet on start, turn to start
            control->FSM.CurrentFSMState = START;
            PlayNote(&control->PWM);

            lcdUpdateFlag = true; // lcd must be updated
            noteUpdateFlag = true; // note has been updated
        }
    }
}

void setLEDState(void *FSM){
    FSMType *FSM_l = (FSMType *)FSM;
    if(FSM_l->CurrentFSMState == STOP){
        BP_TurnOnGreenLED();
    }
}

void PlayNote(PWM_s *ptr) {
    Note current = ptr->Song[ptr->noteIndex];
    ptr->ticksRemaining = current.duration;
    BP_ToggleGreenLED();

    if(current.frequency == 0) {
        TIMA1->COUNTERREGS.CC_01[0] = 0;
    }
    else {
        uint32_t notePeriod = PROJECT_CLOCK_FREQUENCY / current.frequency;
        TIMA1->COUNTERREGS.LOAD = notePeriod - 1;
        TIMA1->COUNTERREGS.CC_01[0] = notePeriod / 2; // for 50% duty cycle to be max volume
    }
}

void LCD_PrintLine(uint32_t column, uint32_t row, char *text) {
    LCD_SetCursor(column, row);
    LCD_OutString("                     "); // to rewrite old text to make it not overlap

    LCD_SetCursor(column, row);
    LCD_OutString(text);
}

void LCD_PrintSongName(const char *name) {
    char firstLine[22];
    char secondLine[22];
    uint32_t firstLineLength = 0;
    uint32_t secondLineLength = 0;
    uint32_t nameIndex;

    while (name[firstLineLength] != '\0' && firstLineLength < 21) {
        firstLineLength++;
    }
    if (name[firstLineLength] != '\0') {
        while (firstLineLength > 0 && name[firstLineLength] != ' ') {
            firstLineLength--;
        }
        if (firstLineLength == 0) {
            firstLineLength = 21;
        }
    }

    for (nameIndex = 0; nameIndex < firstLineLength; nameIndex++) {
        firstLine[nameIndex] = name[nameIndex];
    }
    firstLine[firstLineLength] = '\0';

    nameIndex = firstLineLength;
    while (name[nameIndex] == ' ') {
        nameIndex++;
    }
    while (name[nameIndex] != '\0' && secondLineLength < 21) {
        secondLine[secondLineLength++] = name[nameIndex++];
    }
    secondLine[secondLineLength] = '\0';

    LCD_PrintLine(0, 2, firstLine);
    LCD_PrintLine(0, 3, secondLine);
}

void UpdateLCD(PWM_FSM_s *control) {
    const char *noteName;
    bool playing;
    bool update;

    __disable_irq();

    update = lcdUpdateFlag || noteUpdateFlag; // if either flag is true, must update screen.
    
    lcdUpdateFlag = false; // reset flags
    noteUpdateFlag = false;

    noteName = control->PWM.Song[control->PWM.noteIndex].noteName; // get current note
    playing = (control->FSM.CurrentFSMState == START); // if is start

    __enable_irq();

    if(!update) {
        return;
    }
    
    LCD_PrintLine(14, 4, (char *)noteName); // column 14

    if(playing != lastStatusPlayed){
        if(playing) {
            LCD_PrintLine(0, 6, "Status: PLAYING");
            }
        
        else {
            LCD_PrintLine(0, 6, "Status: STOPPED");
            }
    } 
    lastStatusPlayed = playing;
    


}