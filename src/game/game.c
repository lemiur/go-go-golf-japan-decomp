// game.c -- the game as a machine with 25 phases: GAME_Exec calls the function of the current one in every frame
//
// A phase asks for the next one in next_phase, by its number (GAME_PHASE_... has the same names):
//   at the start of the game:  0 Init
//   for each hole:             1 CourseDataInit, 2 DrwLoading, 3 DrwInit, 4 HolePreview, 5 HoleStart
//   for each shot:             6 PlMount, 7 PlInit, 8 BallImage, 9 BackSwingStart, 10 BackSwing, 11 DownSwing, 12 BallOut
//   how the shot ended:        13 PlFairway, 14 PlOb, 15 PlHoleIn, 16 PlHoleInDemo, 17 PlGiveUp
//   after a hole:              18 MatchPlayHoleEnd, 19 ScoreBoard, 20 LeaderBoard, 21 HoleEnd
//   at the end:                22 Celebration, 23 Term, 24 Exit
// game->stat is 0 in the first frame of a phase and its own after that; game->timer counts its frames, 30 a second.
//
// GLB_common->gameMode is GAMEV_... A Tsk that has finished has a stat of 0xFFFF, see game_tsk.c. In btn_e
// of a pad 0x20 is the circle and 0x40 the cross.

#include "common.h"

static Tsk *game_tsk = NULL;    // never used
static GameInfo game_info;

/*
================
game_PhaseInit
================
*/
void game_PhaseInit(GameInfo *game)
{
    MagVec tee_pos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static MagVec initpos = { 0.0f, 10000.0f, 0.0f };    // never used
    int i;    // unused as well
    int j;    // unused as well

    game->cur_plyr = game->plyr_ary;
    CLS_InitMdul();
    CORS_Init();
    BALL_Init();
    TRC_InitMdul(game->stx_file_buf);

    game_NpcPlayerCourseStart(game);
    game->cors_mrg_load = 0;
    game->next_phase = GAME_PHASE_DRW_LOADING;
}

/*
================
game_PhaseCourseDataInit

Starts on the next hole
================
*/
void game_PhaseCourseDataInit(GameInfo *game)
{
    LGT_DestroyAll();
    game->drw_init_stat = GAME_DRW_INIT_STAT_CORS;
    game->next_phase = GAME_PHASE_DRW_LOADING;
}

/*
================
game_PhaseDrwLoading

Waits for the last voice to end and for the course's file, and starts to load the drawing's data. A tour announces its first
hole meanwhile
================
*/
void game_PhaseDrwLoading(GameInfo *game)
{
    if (MEM_GetMaxFree() < 1024 * 1024) {
        printf("free=%d, max free=%d\n", MEM_GetFree(), MEM_GetMaxFree());
        game->next_phase = GAME_PHASE_DRW_INIT;
    }
    if (VAG_CheckPlaying()) {
        return;
    }

    if (GLB_common->gameMode == GAMEV_TOUR && game->hole == 0) {
        if (game->stat == 0) {
            game->spr_tsk = TSK_Set(TSK_TYPE_NORMAL, game_TskSprTourInfo);
            game->spr_tsk->ptr = game;

            game->stat = 1;
        }
        if (game->spr_tsk->stat == 0xFFFF) {
            TSK_FuncDel(game_TskSprTourInfo);
            game->next_phase = GAME_PHASE_DRW_INIT;
        }
    } else {
        if (game->stat == 0) {
            if (game->cors_mrg_load == 1) {
                if (MAGSYS_IsLoadFileEnd()) {
                    game->cors_mrg_load = 2;
                } else {
                    return;
                }
            }

            game_DrwHoleLoading(game);
            game->stat = 1;
        } else if (game->stat == 1) {
            game->disp = 0;
            game->next_phase = GAME_PHASE_DRW_INIT;
        }
    }
}

/*
================
game_PhaseDrwInit

drw_init_stat is GAME_DRW_INIT_STAT_END when all is loaded
================
*/
void game_PhaseDrwInit(GameInfo *game)
{
    game_DrwInit(game);

    if (game->drw_init_stat == GAME_DRW_INIT_STAT_END) {
        game->next_phase = GAME_PHASE_HOLE_PREVIEW;
    }
}

/*
================
game_PhaseHolePreview

There is no preview
================
*/
void game_PhaseHolePreview(GameInfo *game)
{
    game->next_phase = GAME_PHASE_HOLE_START;
}

/*
================
game_PhaseHoleStart

Puts all balls on the tee, and makes the order of play, the wind and the pictures for the hole
================
*/
void game_PhaseHoleStart(GameInfo *game)
{
    Plyr *plyr;
    int i;
    DatSpnt *tbl;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec p;    // unused as well
    int attr;    // unused as well

    if (game->drw_init_stat < GAME_DRW_INIT_STAT_END) {
        return;
    }

    game_CpuInit(game);

    game->par_cnt = DAT_GetPar(game->course, game->hole);

    CORS_GetCupPosition(&game->cup_p);
    CORS_GetTeeXZ(game->tee_p, game->course);

    if (game->course == 1
            && (game->hole == 0 || game->hole == 1 || game->hole == 15 || game->hole == 16 || game->hole == 17)) {
        i = 0;
    } else {
        i = 1;
    }
    CORS_SetFogSw(i);
    CORS_SetThunderSw(game->course == 2 && game->hole == 15);

    CLS_ClrCnt();
    DBG_TimeStart(12);
    game->tee_p.y = CLS_GetPlayerHeight(NULL, &game->tee_p, 0.0f);
    DBG_TimeEnd(12);
    printf("/ / / / / / / / / / / / / / / / / CLS_GetPlayerHeight = %f(msec) cnt=%d\n", DBG_TimeGet(1) / 256.0f,
            CLS_GetCnt());
    for (i = 0; i < game->player_num; i++) {
        plyr = &game->plyr_ary[i];

        game_InitBall(game, &plyr->ball, &game->tee_p);
        plyr->ball.buried = 0;

        plyr->hole = game->hole;
        plyr->ball.target = game->cup_p;
        plyr->remain = UTL_GetDistanceXZ(&plyr->ball.p, &game->cup_p);
        plyr->par_count = game->par_cnt;
        plyr->pl_count = 0;
        plyr->driver_first = 1;
        plyr->pd->Score[plyr->hole] = 0;
        plyr->pd->Status = PLYR_HOLE_IN;
        plyr->p = plyr->ball.p;
        plyr->ballInPlay = 0;
    }

    game->turn = game->drw_turn = 0;
    game_SetOrder(game);
    game->cur_plyr = &game->plyr_ary[game->order[game->turn]];
    game_WindMake(game);
    game->next_phase = GAME_PHASE_PL_MOUNT;
    game->kusa_drw = 0;
    game->next_course = game->next_hole = -1;
    SPR_ClrRasterData();
    game_ReadTexture(game, GAME_STX_GAME, -1);

    GSND_PlayBgm(game->course);
    GSND_JikkyoHoleStart(game->course, game->hole, game->par_cnt, game->wind_dir,
            UTL_GetSizeVector(&plyr->ball.wind_vec));
    GSND_PlayHolePre(game->course, game->hole);

    UTL_DispMemInfo();
}

/*
================
game_PhasePlMount

Whose turn it is. Match play goes on to the hole's end when the hole is decided
================
*/
void game_PhasePlMount(GameInfo *game)
{
    if (GLB_common->gameMode == GAMEV_MATCH) {
        if (game_CheckMatchPlayHoleEnd(game)) {
            TSK_FuncExit(game_TskSprBallStop);
            game->next_phase = GAME_PHASE_MATCH_PLAY_HOLE_END;
            return;
        }
    }

    game->turn = game_SetCurrentPlayer(game);
    game->cur_plyr = &game->plyr_ary[game->turn];
    game->calg.tgt_p = &game->cur_plyr->ball.p;
    game->calg.tgt_v = &game->cur_plyr->ball.velocity;
    game->calg.tgt_r = &game->cur_plyr->ball.r;
    game->calg.wk_v0 = game->cup_p;
    game_SetNowPad(game->cur_plyr);
    game_ChkAroundAttr(game);
    game->cur_plyr->drwBall.pin_exist = game->cur_plyr->ball.stop_attr != L_GREEN;    // the pin is taken out for a putt
    game->next_phase = GAME_PHASE_PL_INIT;
}

/*
================
game_PhasePlInit

Gets the player and his ball ready, and works out the points to aim at. That takes several frames: the Make..PntList functions
return 0 until they are done
================
*/
void game_PhasePlInit(GameInfo *game)
{
    Plyr *plyr;
    MagVec *v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec temp;    // unused as well
    float r;
    int i;
    static PlyrSpnt *spnt;

    if (game->drw_init_stat < GAME_DRW_INIT_STAT_END) {
        return;
    }
    plyr = game->cur_plyr;

    switch (game->stat) {
    case 0:
        if (plyr->pl_count == 0) {
            plyr->ballInPlay = 1;
        }

        game_InitBall(game, &plyr->ball, &plyr->ball.p);

        plyr->rand1shot[0] = RND_Generate(0) % 1000;
        plyr->rand1shot[1] = RND_Generate(0) % 1000;
        plyr->rand1shot[2] = RND_Generate(0) % 1000;
        game->adrsViewSlct = GAME_ADRSVIEW_NORMAL;

        plyr->ball.shot_p = plyr->ball.p;
        plyr->ball.gy = plyr->ball.p.y;
        plyr->p = plyr->ball.p;

        game->remain = plyr->remain;

        plyr->swing.club = CLUB_WOOD_1;
        plyr->swing.hitpos.x = 0.0f;
        plyr->swing.hitpos.y = 0.0f;
        plyr->swing.impactPos.x = 0.0f;
        plyr->swing.impactPos.y = 0.0f;
        plyr->swing.impactPos.z = 0.0f;
        plyr->swing.overswing = 0;
        plyr->swing.theta = 0.0f;
        PLYR_SetPos(plyr);
        PLYR_NowFrameSet(plyr, 0.0f);
        GSND_ResetSoundFlag();
        ANM_TmDataClear(&plyr->ball);
        JikkyoPlayInit();
        game->flag_cupin[plyr->no] = 0;
        game->pin_se_cnt[plyr->no] = 0;
        PLYR_TodPlay(plyr->pd->no, 7);

        game->tee_peg_drw_p = game->tee_p;
        game->tee_peg_drw_p.y += 0.02f;
        SET_VECTOR(&game->tee_peg_drw_r, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&game->tee_peg_drw_v, (RND_Generate(0) % 100 - 50) / 1000.0f,
                (RND_Generate(0) % 20 + 100) / 1000.0f, (RND_Generate(0) % 10 + 50) / -1000.0f);
        game_NoPenaUnPlayableMove(game);
        if (plyr->ball.shot_attr == L_GREEN || plyr->ball.shot_attr == L_GREENEDGE) {
            game_PatMakePntList(game, 1);
        } else {
            game_ShtMakePntList(game, 1);
        }

        game_EfcInitEffect(game);

        printf("\n\n\n\n\n\n\n----- Make Pnt List Start-----\n\n\n\n\n\n\n");
        game->stat = 1;
        break;
    case 1:
        if (plyr->ball.shot_attr == L_GREEN || plyr->ball.shot_attr == L_GREENEDGE) {
            if (!game_PatMakePntList(game, 0)) {
                break;
            }
        } else {
            if (!game_ShtMakePntList(game, 0)) {
                break;
            }
        }

        printf("\n\n\n\n\n\n\n----- Make Pnt List End-----\n\n\n\n\n\n\n\n");
        game->stat = 2;
        break;
    case 2:
        plyr->spnt_slct = 0;
        plyr->swing = plyr->spnt[plyr->spnt_slct].swing;
        plyr->game_lv = game_GetPlyrGameLv(game);
        // the wind's direction as seen along each shot
        r = RAD2DEG(atan2f(-game->wind_vec.x, game->wind_vec.z));
        for (i = 0; i < plyr->spnt_num; i++) {
            plyr->spnt[i].swing.wind_dir = r - plyr->spnt[i].swing.theta;
        }
        PLYR_SetPos(plyr);

        if (plyr->swing.club == CLUB_PUTTER && plyr->ball.shot_attr == L_GREEN) {
            GSND_JikkyoPatting(plyr);
        }
        game_DrwBoneUpdate(game, plyr, 1);
        game_ReadyMotion(game, game->cur_plyr);
        game->trc_src = plyr->swing.ball;
        TSK_FuncExit(game_TskSprBallStop);
        GSND_PlaySe(SS_CAMERA);
        game->next_phase = GAME_PHASE_BALL_IMAGE;
        game_DrwInitShot(game);
        plyr->drwBall = plyr->ball;

        plyr->ballInPlay = 1;
        game->drw_turn = game->turn;
        game->kusa_drw = 0;
        game->analog_putting = 0;
    }
}

/*
================
game_PhaseBallImage

The player looks at the shot and chooses point, club and ball. The computer takes half a second for it, and shoots after a
whole one
================
*/
void game_PhaseBallImage(GameInfo *game)
{
    int se;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int top;    // unused as well
    int end;    // unused as well
    int vib;

    if (game->stat == 0) {
        game->disp = 1;
        game_CamInit(game);

        game_TskSetSpr(game, game_TskSprPreShot);

        if (GLB_common->Option_Inf.Dualshock_flag && GLB_common->gameMode != GAMEV_PLAYDEMO && !game->cur_plyr->is_cpu) {
            vib = -1;    // the heartbeat: before the first shot, a putt that wins, or a putt for less than par
            if (game->hole == 0 && game->cur_plyr->pl_count == 0) {
                vib = GAME_VIB_FIRSTHEART;
            } else if (game_IsBeforeWinning(game)) {
                vib = GAME_VIB_HEART;
            } else if (game->cur_plyr->swing.club == CLUB_PUTTER && game->cur_plyr->pl_count < game->par_cnt - 1) {
                vib = GAME_VIB_BIRDIEHEART;
            }
            if (vib >= 0) {
                game_VibSetTsk(game->cur_plyr->pd->Ope_Method == PRIM_ITEM_CON2, vib);
            }
        }
        game->stat = 1;
    }

    if (game->cur_plyr->is_cpu) {
        if (game->timer == 15) {
            game_CpuSlctShotPoint(game);
            PLYR_SetPos(game->cur_plyr);
            PLYR_VirtualPlayMotion(game->cur_plyr->pd->no, 0.0f, game->cur_plyr->swing.motion_type);
            game_DrwBoneUpdate(game, game->cur_plyr, 1);
            game->trc_src = game->cur_plyr->swing.ball;
        } else if (game->timer == 30) {
            TSK_FuncExit(game_TskSprPreShot);
            game->next_phase = GAME_PHASE_BACK_SWING_START;
        }
    } else {
        if (game_BtnProc(game)) {
            GSND_PlayPlyrVoice(game->cur_plyr, GSND_VOICE_TIMING_BACKSWING);
            TSK_FuncExit(game_TskSprPreShot);
            game->next_phase = GAME_PHASE_BACK_SWING_START;
        } else {
            if (game_Select(game)) {
                PLYR_SetPos(game->cur_plyr);
                PLYR_VirtualPlayMotion(game->cur_plyr->pd->no, 0.0f, game->cur_plyr->swing.motion_type);
                game_DrwBoneUpdate(game, game->cur_plyr, 1);
                game->trc_src = game->cur_plyr->swing.ball;
            }
            game_AdrsViewSelect(game);
        }
    }

    game_ReadyMotion(game, game->cur_plyr);
}

/*
================
game_PhaseBackSwingStart

Waits for half a second
================
*/
void game_PhaseBackSwingStart(GameInfo *game)
{
    static int count;

    if (game->stat == 0) {
        GSND_PlaySe(SS_POPUP);

        game->adrsViewSlct = GAME_ADRSVIEW_NORMAL;
        if (!TSK_GetNumByFunc(game_TskSprBall)) {
            game_TskSetSpr(game, game_TskSprBall);
        }

        count = 0;
        game->stat = 1;
    }
    if (count++ == 15.0) {    // compared as doubles in the original
        game->next_phase = GAME_PHASE_BACK_SWING;
    }
}

/*
================
game_PhaseBackSwing

The club goes back until the button is pressed, or in putting with the right stick until the stick is let go. That frame gives
the shot's power and how good the timing was. The cross takes the swing back
================
*/
void game_PhaseBackSwing(GameInfo *game)
{
    Plyr *plyr;
    int shot;
    Tsk *tsk;
    float timing;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float inputTimingOfs;

    plyr = game->cur_plyr;
    if (game->stat == 0) {
        game->ret_swing = 0;
        PLYR_NowFrameSet(game->cur_plyr, 0.0f);
        ANM_TmctSetNowTime(0);
        ANM_TmctSetAttr(game->cur_plyr->ball.hit.attr);

        GSND_PlaySe(SS_BACKSWING_M);
        game->stat = 1;
        plyr->swing.swing_phase = SWING_PHASE_BACKSWING;
        plyr->swing.swing_phase_stat = 0;
    }

    if (plyr->swing.swing_image_alpha >= 150.0f && !TSK_GetNumByFunc(game_TskSprShotButton)) {
        game_TskSetSpr(game, game_TskSprShotButton);
    }

    if ((IPT_menu_pad->btn_e & 0x40) && !game->cur_plyr->is_cpu) {
        game->ret_swing = 1;
        PLYR_NowFrameSet(game->cur_plyr, 1.0f);
    }
    if (game->ret_swing) {
        TSK_FuncExit(game_TskSprShotButton);

        TSK_FuncExit(game_TskSprBall);

        PLYR_VirtualPlayMotion(plyr->pd->no, game->cur_plyr->swing.frame, game->cur_plyr->swing.motion_type);
        PLYR_NowFrameMove(game->cur_plyr, -1.0f);

        if (game->cur_plyr->swing.frame <= 0.0f) {
            game->ret_swing = 0;
            GSND_PlaySe(SS_POPUP_IN);
            game->next_phase = GAME_PHASE_BALL_IMAGE;
        }
    } else {
        shot = 0;
        if (game->cur_plyr->is_cpu) {
            if (PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_trg)) {
                shot = 1;
                printf("frameTrg:%f,frame=%f\n", plyr->swing.frame, plyr->swing.frame_trg);
            }
        } else {
            if (plyr->swing.frame > 1.0f) {
                if (game->analog_putting && plyr->spnt[plyr->spnt_slct].swing.club == CLUB_PUTTER) {
                    if (abs(IPT_menu_pad->ax2) + abs(IPT_menu_pad->ay2) < 60) {
                        shot = 1;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x20) {
                    shot = 1;
                }
                if (shot) {
                    plyr->swing.frame_trg = plyr->swing.frame;

                    inputTimingOfs = game_GetInputOfs60Fr(game, 0);
                    plyr->swing.power = game_SwingFrameToShtPower(plyr->swing.frame_max,
                            plyr->swing.frame + inputTimingOfs * plyr->swing.swing_frame_step);

                    // the lower game_lv is, the more it counts what the player really did
                    plyr->swing.power = plyr->swing.power * (1.0 - plyr->game_lv) + plyr->swing.img_pow * plyr->game_lv;
                }
            }
        }

        if (shot) {
            TSK_FuncExit(game_TskSprShotButton);

            game->selectedDatSpntIdxList[plyr->spnt[plyr->spnt_slct].datSpntIdx] = 1;

            // either of two frames counts as the best shot
            plyr->swing.best_shot = PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_best)
                    || PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_best - plyr->swing.swing_frame_step);

            tsk = game_TskSetSpr(game, game_TskSprShotTiming);
            if (plyr->swing.frame_trg >= plyr->swing.frame_best) {
                printf("aaa\n");
                tsk->work[0] = game_GetInputTiming(game, plyr->swing.frame_best, plyr->swing.frame_trg,
                        plyr->swing.swing_frame_step, plyr->swing.best_shot);
            } else {
                printf("bbb\n");

                tsk->work[0] = game_GetInputTiming(game, plyr->swing.frame_best,
                        plyr->swing.frame_trg - plyr->swing.swing_frame_step, plyr->swing.swing_frame_step,
                        plyr->swing.best_shot);
            }

            if (plyr->swing.best_shot && !plyr->is_cpu) {
                plyr->swing.power = plyr->swing.img_pow;
            }

            PLYR_SetOverSwingPenalty(&plyr->swing);
            game_TskSetSpr(game, game_TskSprOverSwing);
            game_DownSwingMotionSet(plyr, plyr->swing.frame_trg);
            if (tsk->work[0] == 2.0f) {
                GSND_PlaySeParam(SS_BAT1, 127, 60);
                GSND_PlaySeParam(SS_INPUTJUST1, 127, 60);
            } else if (tsk->work[0] == 1.0f || tsk->work[0] == 3.0f) {
                GSND_PlaySeParam(SS_BAT1, 111, 60);
            } else {
                GSND_PlaySeParam(SS_INPUT, 96, 60);
            }
            GSND_PlayPlyrVoice(plyr, GSND_VOICE_TIMING_SWING);
            game->next_phase = GAME_PHASE_DOWN_SWING;
        }

        game->ret_swing = PLYR_SwingMotion(game->cur_plyr);
    }
}

/*
================
game_PhaseDownSwing

The club comes down and hits the ball. Ends half a second after the impact, or when the ball lies still or is in the cup
================
*/
void game_PhaseDownSwing(GameInfo *game)
{
    Plyr *plyr;
    int flag;
    int vib;
    static int swingSeTriggered;

    plyr = game->cur_plyr;

    if (game->stat == 0) {
        game->stat++;
        plyr->swing.swing_phase = SWING_PHASE_BACKSWING_TOP;
        plyr->swing.swing_phase_stat = 0;
        GSND_PlaySe(SS_POPUP);
        swingSeTriggered = 0;

        game->impactButtonTriggerd = 0;
        game_DrwBoneUpdate(game, game->cur_plyr, 2);
        game->impactTriggered = 0;
    }

    game_ImpactGameRoutine(game);

    if (!PLYR_VirtualPlayMotion(plyr->pd->no, plyr->swing.frame, plyr->swing.motion_type)) {
        PLYR_SwingMotion(game->cur_plyr);

        if (PLYR_ChkSwingFrameBySwingSpeed(&plyr->swing, plyr->swing.frame_impact)) {
            PLYR_VirtualPlayMotion(plyr->pd->no, plyr->swing.frame_impact, plyr->swing.motion_type);
        }
    }

    if (PLYR_ChkSwingFrame(&plyr->swing, plyr->swing.frame_impact - 4.0f)) {
        if (plyr->swing.club != CLUB_PUTTER) {
            GSND_PlaySwing(plyr->swing.frame, plyr->swing.power);
        }
    }

    if (PLYR_ChkSwingFrame(&plyr->swing, plyr->swing.frame_impact) && game->impactTriggered == 0) {
        game->impactTriggered = 1;
    }

    if (game->impactTriggered == 1) {
        game->impactTriggered = 2;

        game_ImpactDataInit(game);

        game_EfcStartEffect();

        if (GLB_common->Option_Inf.Dualshock_flag && GLB_common->gameMode != GAMEV_PLAYDEMO && !plyr->is_cpu) {
            if (plyr->swing.club == CLUB_PUTTER) {
                if (plyr->swing.best_shot) {
                    vib = GAME_VIB_BESTPUT;
                } else {
                    vib = GAME_VIB_PUT;
                }
            } else {
                if (plyr->swing.best_shot) {
                    vib = GAME_VIB_BESTSHOT;
                } else {
                    vib = GAME_VIB_SHOT;
                }
            }
            game_VibSetTsk(game->cur_plyr->pd->Ope_Method == PRIM_ITEM_CON2, vib);
        }

        if (plyr->swing.club == CLUB_PUTTER) {
            GSND_PlaySe(SS_KOROKORO);
        }
        GSND_JikkyoImpact(plyr, game->remain, game->wind_dir, UTL_GetSizeVector(&plyr->ball.wind_vec));

        ANM_TmctSetImpTime(0);
    }

    flag = 1;

    if (flag) {
        plyr->ball.gy = -10000.0f;
        BALL_Move(&plyr->ball, 0);
        if (plyr->ball.gy = -10000.0f) {    // BUG: = for ==, so this is always done
            plyr->ball.gy = CLS_GetPlayerHeight(NULL, &plyr->ball.p, 1.0f);
        }
        if (plyr->ball.stat && plyr->ball.stat != BALL_STAT_STOP) {
            game_TeePegMove(game);
        }
    }
    BALL_Rotate(&plyr->ball, 1.0f);
    plyr->drwBall = plyr->ball;

    if (plyr->ball.stat == BALL_STAT_STROKE || plyr->ball.stat == BALL_STAT_DROPPED) {
        game_PlayBound(game);
        game_CupSnd(game);
        game_AttrSound(game);
    }

    if (PLYR_ChkSwingFrame(&plyr->swing, plyr->swing.frame_trg_impact + 1.0f)) {
        GSND_PlayShotAfter(plyr);
    }

    if (plyr->ball.time >= 15.0f || (plyr->ball.time > 0 && plyr->ball.stat == BALL_STAT_STOP) || plyr->ball.stat == BALL_STAT_CUPIN) {
        TSK_FuncExit(game_TskSprShotTiming);

        TSK_FuncExit(game_TskSprShotButton);

        game->next_phase = GAME_PHASE_BALL_OUT;
    }
}

/*
================
game_PhaseBallOut

Follows the ball until it lies still or is in the cup
================
*/
void game_PhaseBallOut(GameInfo *game)
{
    MagVec wh;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Plyr *plyr;
    int res;
    int flag;
    int nowBallTime;    // unused as well

    plyr = game->cur_plyr;

    if (game->stat == 0) {
        game->stat++;
    }

    flag = 1;

    if (flag) {
        plyr->ball.gy = -10000.0f;
        BALL_Move(&plyr->ball, 0);
        if (plyr->ball.gy = -10000.0f) {    // BUG: = for ==, so this is always done
            plyr->ball.gy = CLS_GetPlayerHeight(NULL, &plyr->ball.p, 1.0f);
        }
        if (plyr->ball.stat && plyr->ball.stat != BALL_STAT_STOP) {
            game_TeePegMove(game);
        }
    }
    BALL_Rotate(&plyr->ball, 1.0f);
    plyr->drwBall = plyr->ball;

    game_PlayBound(game);
    game_CupSnd(game);
    game_AttrSound(game);

    // a ball that stopped below the rim is in the cup
    if (plyr->ball.stat == BALL_STAT_STOP && plyr->ball.p.y < game->cup_p.y - 0.021f
            && UTL_GetDistanceXZ(&plyr->ball.stop_p, &game->cup_p) < 0.08f) {
        plyr->ball.stat = BALL_STAT_CUPIN;
    }
    if (plyr->ball.stat == BALL_STAT_CUPIN) {
        PLYR_DataCheck(game->cur_plyr);

        plyr->pd->Status = PLYR_HOLE_IN;
        game->next_phase = GAME_PHASE_PL_HOLE_IN;
        return;
    }

    PLYR_SwingMotion(game->cur_plyr);

    if (plyr->ball.stat == BALL_STAT_STOP) {
        GSND_BallStop();
        res = 0;
        if (plyr->ball.stop_attr == L_OB || plyr->ball.stop_attr == L_ETCOB || plyr->ball.stop_attr == L_SEA
                || plyr->ball.stop_attr == L_WATER) {
            game_PlayBound(game);
            game->cur_plyr->ballInPlay = 0;
            res = PLYR_DataCheck(plyr);
            game->next_phase = GAME_PHASE_PL_OB;
            if (plyr->ball.stop_attr == L_SEA || plyr->ball.stop_attr == L_WATER) {
                game->cur_plyr->ballInPlay = 0;
            }
        } else if (game_IsUnplayable(game)) {
            res = PLYR_DataCheck(plyr);
            game->next_phase = GAME_PHASE_PL_OB;
        } else {
            res = PLYR_DataCheck(plyr);
            GSND_PlaySe(SS_POPUP);
            game->next_phase = GAME_PHASE_PL_FAIRWAY;
        }

        game_TskSetSpr(game, game_TskSprBallStop)->work[0] = res;
    }
}

/*
================
game_PhasePlFairway

The ball can be played from where it lies
================
*/
void game_PhasePlFairway(GameInfo *game)
{
    if (game->timer < 30) {
        return;
    } else {
        game->cur_plyr->remain = UTL_GetDistanceXZ(&game->cup_p, &game->cur_plyr->ball.stop_p);
        game->cur_plyr->pl_count++;
        game_NpcRandomHoleOut(game);
        if (game_GiveUpCheck(game)) {
            game->next_phase = GAME_PHASE_PL_GIVE_UP;
        } else {
            game->next_phase = GAME_PHASE_PL_MOUNT;
        }
    }
}

/*
================
game_PhasePlOb

The ball is lost and costs a penalty stroke. Out of bounds, the next shot is played from the same place again; elsewhere
game_GetRestartPos finds a place
================
*/
void game_PhasePlOb(GameInfo *game)
{
    if (game->timer > 30 || (IPT_menu_pad->btn_e & 0x20)) {
        if (game->cur_plyr->ball.stop_attr == L_OB || game->cur_plyr->ball.stop_attr == L_ETCOB) {
            game->cur_plyr->pl_count += 2;
            game->cur_plyr->ball.p = game->cur_plyr->ball.shot_p;
        } else if (game_IsUnplayable(game)) {
            game->cur_plyr->pl_count += 2;
            game_GetRestartPos(game);
        }
        game->cur_plyr->remain = UTL_GetDistanceXZ(&game->cup_p, &game->cur_plyr->ball.p);

        game_NpcRandomHoleOut(game);
        if (game_GiveUpCheck(game)) {
            game->next_phase = GAME_PHASE_PL_GIVE_UP;
        } else {
            game->next_phase = GAME_PHASE_PL_MOUNT;
        }
    }
}

/*
================
game_PhasePlHoleIn
================
*/
void game_PhasePlHoleIn(GameInfo *game)
{
    printf("phase:holeIn\n");

    if (game->cur_plyr->ball.stat == BALL_STAT_CUPIN && game->cur_plyr->pd->Status == PLYR_HOLE_IN) {
        game->cur_plyr->pl_count++;
        game->cur_plyr->ball.hit.attr = L_CUP;

        PLYR_HoleOut(game->cur_plyr);

        game_JikkyoCupin(game);
        game_NpcRandomHoleOut(game);
        game->next_phase = GAME_PHASE_PL_HOLE_IN_DEMO;
    }
}

/*
================
game_PhasePlHoleInDemo

Shows the word for the score. The two arms of game_IsAllPlayerCpu are the same
================
*/
void game_PhasePlHoleInDemo(GameInfo *game)
{
    if (game->stat == 0) {
        printf("phase:holeInDemo\n");

        if (!game->disp) {
            game->disp = 1;
        }
        game->spr_tsk = game_TskSetSpr(game, game_TskSprCupIn);

        game->spr_tsk->timer = 0;
        game->stat = 1;
    }

    if (game->spr_tsk->stat == 0xFFFF) {
        if (game_IsAllPlayerCpu(game)) {
            if (GLB_common->gameMode == GAMEV_MATCH) {
                if (game_CheckMatchPlayHoleEnd(game)) {
                    game->next_phase = GAME_PHASE_MATCH_PLAY_HOLE_END;
                } else {
                    game->cur_plyr->ballInPlay = 0;
                    game->next_phase = GAME_PHASE_PL_MOUNT;
                }
            } else {
                if (game_EverybodyHoleOut(game)) {
                    GSND_StopBgm(game->course);
                    game->next_phase = GAME_PHASE_SCORE_BOARD;
                } else {
                    game->cur_plyr->ballInPlay = 0;
                    game->next_phase = GAME_PHASE_PL_MOUNT;
                }
            }
        } else {
            if (GLB_common->gameMode == GAMEV_MATCH) {
                if (game_CheckMatchPlayHoleEnd(game)) {
                    game->next_phase = GAME_PHASE_MATCH_PLAY_HOLE_END;
                } else {
                    game->cur_plyr->ballInPlay = 0;
                    game->next_phase = GAME_PHASE_PL_MOUNT;
                }
            } else {
                if (game_EverybodyHoleOut(game)) {
                    GSND_StopBgm(game->course);
                    game->next_phase = GAME_PHASE_SCORE_BOARD;
                } else {
                    game->cur_plyr->ballInPlay = 0;
                    game->next_phase = GAME_PHASE_PL_MOUNT;
                }
            }
        }
    }
}

/*
================
game_PhasePlGiveUp

Counts one stroke more and ends the hole for this player
================
*/
void game_PhasePlGiveUp(GameInfo *game)
{
    if (game->stat == 0) {
        printf("phase:GiveUp\n");

        if (game->timer < 30) {
            return;
        }
        TSK_FuncExit(game_TskSprBallStop);
        game->cur_plyr->pl_count++;
        PLYR_HoleOut(game->cur_plyr);

        game->spr_tsk = game_TskSetSpr(game, game_TskSprGiveUp);
        game->spr_tsk->timer = 0;
        game->stat = 1;
    }

    if (game->spr_tsk->stat == 0xFFFF) {
        TSK_FuncExit(game_TskSprGiveUp);
        game->next_phase = GAME_PHASE_PL_HOLE_IN_DEMO;
    }
}

/*
================
game_PhaseMatchPlayHoleEnd
================
*/
void game_PhaseMatchPlayHoleEnd(GameInfo *game)
{
    GSND_StopBgm(game->course);
    game->next_phase = GAME_PHASE_SCORE_BOARD;
}

/*
================
game_PhaseScoreBoard

Match play puts down who won the hole in UpDown: 1 won, 0 halved, -1 lost. While the score board is up, match play and stroke
play read the file of the next hole; in a tour the leader board does that. Goes on with the circle, or after ten seconds if
only computers play
================
*/
void game_PhaseScoreBoard(GameInfo *game)
{
    if (game->stat == 0) {
        RwResourcesEmptyArena();
        TSK_FuncExit(game_TskSprCupIn);
        printf("phase:ScoreBoard\n");

        if (!game->disp) {
            game->disp = 1;
        }
        game->spr_tsk = game_TskSetSpr(game, game_TskSprScoreBoard);
        game->spr_tsk->timer = 0;

        game_SetScoreBoardCam(game);
        if (GLB_common->gameMode == GAMEV_MATCH) {
            if (game->plyr_ary[0].pd->Score[game->hole] > game->plyr_ary[1].pd->Score[game->hole]) {
                game->plyr_ary[0].pd->UpDown[game->hole] = -1;
                game->plyr_ary[1].pd->UpDown[game->hole] = 1;
            } else if (game->plyr_ary[0].pd->Score[game->hole] == game->plyr_ary[1].pd->Score[game->hole]) {
                game->plyr_ary[0].pd->UpDown[game->hole] = 0;
                game->plyr_ary[1].pd->UpDown[game->hole] = 0;
            } else {
                game->plyr_ary[0].pd->UpDown[game->hole] = 1;
                game->plyr_ary[1].pd->UpDown[game->hole] = -1;
            }
        }
        game->cors_mrg_load = 0;
        game->stat = 1;
    } else if (game->stat == 1) {
        if (game->timer > 5) {
            RwResourcesEmptyArena();

            game->stat = 2;
        }
    }

    if (game->spr_tsk->stat) {
        if (GLB_common->gameMode == GAMEV_MATCH || GLB_common->gameMode == GAMEV_STO) {
            if (game->hole < 17 && game->cors_mrg_load == 0 && game->next_course < 0) {
                game_ReadCorsMrg(game, game->hole + 1);
                game->cors_mrg_load = 1;
            }
        }
    }

    if (game->spr_tsk->stat == 0xFFFF) {
        if (game_IsAllPlayerCpu(game)) {
            if (game->spr_tsk->timer >= 300) {
                if (GLB_common->gameMode == GAMEV_MATCH || GLB_common->gameMode == GAMEV_STO) {
                    game->next_phase = GAME_PHASE_HOLE_END;
                } else {
                    game->next_phase = GAME_PHASE_LEADER_BOARD;
                }
            }
        } else {
            if (IPT_GetAllPadBtn(1) & 0x20) {
                if (GLB_common->gameMode == GAMEV_MATCH || GLB_common->gameMode == GAMEV_STO) {
                    game->next_phase = GAME_PHASE_HOLE_END;
                } else {
                    game->next_phase = GAME_PHASE_LEADER_BOARD;
                }
            }
        }
    }
}

/*
================
game_PhaseLeaderBoard

Match play and stroke play skip this phase
================
*/
void game_PhaseLeaderBoard(GameInfo *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well

    if (game->stat == 0) {
        TSK_FuncExit(game_TskSprScoreBoard);
        printf("phase:leaderboard\n");

        game_HoleOutAll(game);

        if (!game->disp) {
            game->disp = 1;
        }
        game->spr_tsk = game_TskSetSpr(game, game_TskSprLeaderBoard);
        game->spr_tsk->timer = 0;
        game->stat = 1;
        GSND_PlayHolePost(game->course, game->hole);
        return;
    }

    if (game->spr_tsk->stat) {
        if (game->hole < 17 && game->cors_mrg_load == 0) {
            game_ReadCorsMrg(game, game->hole + 1);
            game->cors_mrg_load = 1;
        }
    }

    if (game->spr_tsk->stat == 0xFFFF) {
        if (game_IsAllPlayerCpu(game)) {
            if (game->spr_tsk->timer >= 300) {
                game->next_phase = GAME_PHASE_HOLE_END;
            }
        } else {
            if (IPT_GetAllPadBtn(1) & 0x20) {
                game->next_phase = GAME_PHASE_HOLE_END;
            }
        }
    }
}

/*
================
game_PhaseHoleEnd

Waits until there is a megabyte of free memory in one piece, ten frames at most, and goes on to the next hole or to the end
of the game.
BUG: upDownTotal has no first value, so match play compares a number from the stack plus the lead
================
*/
void game_PhaseHoleEnd(GameInfo *game)
{
    int upDownTotal;
    int loop;

    for (loop = 0; loop <= game->hole; loop++) {
        upDownTotal += game->plyr_ary[0].pd->UpDown[loop];
    }
    if (game->stat == 0) {
        printf("phase:holeEnd\n");
        game->disp = 0;
        TSK_FuncDel(game_TskSprLeaderBoard);
        TSK_FuncDel(game_TskSprScoreBoard);
        SPR_ClrRasterData();
        game->stat = 1;
        return;
    } else if (game->stat == 1) {
        if (game->timer > 5) {
            RwResourcesEmptyArena();
            game->stat = 2;
        }
        return;
    }

    if (game->timer < 10 && MEM_GetMaxFree() < 1024 * 1024) {
        return;
    }

    game->hole++;

    if (game->hole >= 18) {
        if (!game_IsNeededPlayOff(game)) {
            game->next_phase = GAME_PHASE_CELEBRATION;
            game->disp = 1;
        } else {
            game_SetPlayOff(game);
        }
    } else {
        if (GLB_common->gameMode == GAMEV_PLAYDEMO) {
            game->next_phase = GAME_PHASE_TERM;
        } else if (GLB_common->gameMode == GAMEV_MATCH && abs(upDownTotal) > 18 - game->hole) {
            // the lead is greater than the number of holes left
            game->next_phase = GAME_PHASE_CELEBRATION;
            game->disp = 1;
        } else {
            game->next_phase = GAME_PHASE_COURSE_DATA_INIT;
        }
    }
}

/*
================
game_PhaseCelebration

The ranking at the end. Stroke play for one player doesn't have it, nor a tour whose last human player on the list isn't among
the first six
================
*/
void game_PhaseCelebration(GameInfo *game)
{
    int i, rank = 0;

    if (GLB_common->gameMode == GAMEV_STO && game->player_num == 1) {
        game->next_phase = GAME_PHASE_TERM;
        return;
    } else if (GLB_common->gameMode == GAMEV_TOUR) {
        for (i = 0; i < game->player_num; i++) {
            if (!game->plyr_ary[i].pd) {
                continue;
            }
            if (game->plyr_ary[i].pd->PlayerST == 0) {
                rank = game_NpcGetRank(game->plyr_ary[i].no) - 1;
            }
        }
        if (rank > 5) {
            game->next_phase = GAME_PHASE_TERM;
            return;
        }
    }

    if (game->stat == 0) {
        printf("phase:Celebration\n");
        if (!game->disp) {
            game->disp = 1;
        }
        game->spr_tsk = game_TskSetSpr(game, game_TskSprTopRanking);
        game->spr_tsk->timer = 0;
        game->stat = 1;
    }

    if (game->spr_tsk->stat == 0xFFFF) {
        if (game_IsAllPlayerCpu(game)) {
            if (game->spr_tsk->timer >= 300) {
                game->disp = 0;
                TSK_FuncExit(game_TskSprTopRanking);
                game->next_phase = GAME_PHASE_TERM;
            }
        } else {
            if (IPT_GetAllPadBtn(1) & 0x20) {
                game->disp = 0;
                TSK_FuncExit(game_TskSprTopRanking);
                game->next_phase = GAME_PHASE_TERM;
            }
        }
    }
}

/*
================
game_PhaseTerm

Waits a few frames with an empty screen, and frees what the game has
================
*/
void game_PhaseTerm(GameInfo *game)
{
    if (game->stat == 0) {
        GSND_Term(game->course, game->hole);
        GSND_StopBgm(game->course);
        game->disp = 0;
        game->stat++;
    } else {
        if (game->timer < 5) {
            CAM_Clear();
            CAM_Begin();
            CAM_End();
            CAM_ShowRaster();
        } else if (game->timer >= 8) {
            game_BallDestroy(game);
            game_HumanClumpDestroy(game);
            LGT_DestroyAll();
            CORS_Term();

            SPR_ClrRasterData();

            MEM_Free(game->mrg_file_buf);
            MEM_Free(game->stx_file_buf);
            TRC_TermMdul();
            game->next_phase = GAME_PHASE_EXIT;
        }
    }
}

/*
================
game_PhaseExit

A phase of -1 makes GAME_Exec return 1
================
*/
void game_PhaseExit(GameInfo *game)
{
    game->phase = -1;
}

/*
================
GAME_Exec

One frame of the game. init_flag points at a flag that is 0 in the first one. Returns 0, or another number when the game is
over
================
*/
int GAME_Exec(int *init_flag)
{
    GameInfo *game;
    static GameModeFunc *game_func_tbl[25] = {
        game_PhaseInit, game_PhaseCourseDataInit, game_PhaseDrwLoading, game_PhaseDrwInit, game_PhaseHolePreview,
        game_PhaseHoleStart, game_PhasePlMount, game_PhasePlInit, game_PhaseBallImage, game_PhaseBackSwingStart,
        game_PhaseBackSwing, game_PhaseDownSwing, game_PhaseBallOut, game_PhasePlFairway, game_PhasePlOb,
        game_PhasePlHoleIn, game_PhasePlHoleInDemo, game_PhasePlGiveUp, game_PhaseMatchPlayHoleEnd,
        game_PhaseScoreBoard, game_PhaseLeaderBoard, game_PhaseHoleEnd, game_PhaseCelebration, game_PhaseTerm,
        game_PhaseExit
    };

    game = &game_info;
    if (!*init_flag) {
        printf("size = %d\n\n\n\n\n\n\n\n\n\n", sizeof(GameInfo));
        printf("size = %d\n\n\n\n\n\n\n\n\n\n", sizeof(Plyr));
        printf("size = %d\n\n\n\n\n\n\n\n\n\n", sizeof(PlyrSpnt));
        game_InitWork(game);
        *init_flag = 1;
    }

    if (game->pause != 1) {
        DBG_TimeStart(2);
        game_func_tbl[game->phase](game);
        DBG_TimeEnd(2);
    }

    TSK_Exec(GAME_TSK_VIB);
    if (game->drw_init_stat > GAME_DRW_INIT_STAT_START) {
        game_CamSwitch(game);
        CALG_Exec(&game->calg, game_CamGetFuncTbl());
    }
    game_ExecSe(game);
    if (game->disp) {
        DBG_TimeStart(3);
        game_DrwExec(game);
        DBG_TimeEnd(3);
    }

    game->timer++;

    game_PlayDemoEndCheck(game);

    if (game->next_phase >= 0) {
        game->phase = game->next_phase;
        game->next_phase = -1;
        game->stat = 0;
        game->timer = 0;
    }
    if (game->phase < 0) {
        return -game->phase;
    } else {
        return 0;
    }
}
