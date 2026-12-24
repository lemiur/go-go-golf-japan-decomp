// giopen.c -- the step between the choice of players and course and the game itself. It shows nothing

#include "opening.h"

/*
================
opgGameIntroduction

Goes on to the data screen for a tour, and starts the game for the other modes
================
*/
void opgGameIntroduction(void)
{
    switch (opModeSw2) {
    case 0:
        if (common.gameMode == GAMEV_TOUR) {
            opModeSw2 = 99;
            opNextStep = 0;
        } else {
            opModeSw2 = 99;
            opNextStep = 1;
        }
        break;
    case 99:
        FinishTexture();
        opModeSwInit();
        switch (opNextStep) {
        case 0:
            opModeSw1 = OPMODESW_DS;
            break;
        case 1:
            opSetExecModule(2);
            break;
        default:
            break;
        }
        // fall through
    default:
        break;
    }

    RenderFrame();
}
