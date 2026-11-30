#include "FSM.h"
FSMState NextFSMState(void *FSM) { // taken from previous assignemnts
    FSMType *FSM_l = (FSMType *)FSM;

    FSMState NextState = FSM_l->CurrentFSMState;

    if (FSM_l->BPS2) {
        NextState = STOP;
    }
    else if (FSM_l->BPS1) {
        NextState = START;
    }

    return NextState;
}

void OutputFunction(void *FSM) { // taken from previous assignments
    FSMType *FSM_l = (FSMType *)FSM;
    FSM_l->OutputFuncPtr(FSM);
}


static const FSMState ExpectedTransitions[2][4] = {
    { STOP, START, STOP, STOP }, // starting with stop (0,0), (1,0), (0,1), (1,1)
    { START, START, STOP, STOP } // starting with start
};

int RunFSMSelfTest(FSMType *fsm) { // altered the presented test: 

    FSMType test_fsm = *fsm;
    int pass_count = 0;

    // 1. Verify all 8 state transitions (2 states x 4 inputs)
    for (int state = 0; state < 2; state++) {
        for (int input = 0; input < 4; input++) {

            test_fsm.CurrentFSMState = (FSMState)state; // type case to FSMState type.

            test_fsm.BPS1 = (input & 1) != 0; // should be true if pressed
            test_fsm.BPS2 = (input & 2) != 0; // should be true if pressed

            FSMState actual = NextFSMState(&test_fsm); // what the state actually comes out to be

            if (actual == ExpectedTransitions[state][input]) { // if expected is same as actual, pass.
                pass_count++;
            }
        }
    }
    // 2. Visual indication on the LaunchPad
    if (pass_count == 8) {
        // All transitions correct: blink 3 times
        TurnOffLED1();
        TurnOffLED2Green();
        for (int i = 0; i < 3; i++) {
            BP_TurnOnRedLED();
            ClockDelay(FIXED_DELAY / 2);
            BP_TurnOffRedLED();
            ClockDelay(FIXED_DELAY / 2);
        }
    } 
    else {
        // Errors found: turn on Red LED solid
        BP_TurnOnRedLED();
        ClockDelay(FIXED_DELAY);
        BP_TurnOffRedLED();

    }
    return pass_count;
}