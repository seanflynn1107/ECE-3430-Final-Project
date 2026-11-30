    #ifndef FSM_H_
    #define FSM_H_

    #include <ti/devices/msp/msp.h>
    #include "../LP_MSPM0G3507/bsp.h"
    #include <stdbool.h>
    #include <stdint.h>

    #define FIXED_DELAY (500 * ONE_MILLISECOND_DELAY)

    typedef enum {
        STOP, 
        START
    } FSMState;
    
    typedef struct {
        volatile FSMState CurrentFSMState; // stop or start
        bool BPS1; // inputts
        bool BPS2;
        void (*OutputFuncPtr)(void *FSM); // function to be run pointer
    } FSMType;

    FSMState NextFSMState(void *FSM); // next tstate stop or start

    void OutputFunction(void *FSM); //function to be run

    int RunFSMSelfTest(FSMType *FSM); // self test -- derived from test_fsm.c provided. 

    #endif