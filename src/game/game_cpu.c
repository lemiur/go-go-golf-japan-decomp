// game_cpu.c -- how a computer player shoots: which point it aims at, and how much its shot goes wrong
//
// Not as well as it can, but by a plan. It has a score in mind that keeps it close to the best human player, and counts how many
// strokes that leaves it on this hole. The more it has to spare, the higher its shot level, and the worse its shot: 0 is perfect,
// 3 the worst. rand1shot[] are three random numbers that game_PhasePlInit draws for each shot.

#include "common.h"

/*
================
game_CpuInit

Forgets which points of the hole have been aimed at
================
*/
void game_CpuInit(GameInfo *game)
{
    int loop;

    for (loop = 0; loop < 100; loop++) {
        game->selectedDatSpntIdxList[loop] = 0;
    }
}

/*
================
game_CpuSlctShotPoint

Chooses the shot, and the frames of the swing in which the button will be pressed: frame_trg for the power and frame_trg_impact
for the impact. In the demo all shots are perfect
================
*/
void game_CpuSlctShotPoint(GameInfo *game)
{
    Plyr *plyr;
    int img_stroke_num_remain;
    int shot_level;
    float power;

    plyr = game->cur_plyr;

    img_stroke_num_remain = CalcRemainShotNumImage(game, plyr);

    if (GLB_common->gameMode == GAMEV_PLAYDEMO) {
        shot_level = 0;
    } else {
        shot_level = CalcShotLv(plyr, img_stroke_num_remain);
    }

    plyr->spnt_slct = CpuSpntSlct(game, plyr, shot_level);
    if (plyr->spnt_slct >= plyr->spnt_num) {
        plyr->spnt_slct = plyr->spnt_num - 1;
    }

    plyr->swing = plyr->spnt[plyr->spnt_slct].swing;

    power = CpuSetPower(plyr, shot_level);

    if (power > 1.0f) {
        plyr->swing.frame_trg = game_ShtPowerToSwingFrame(plyr->swing.frame_max, power);
    } else {
        plyr->swing.frame_trg = game_ShtPowerToSwingFrame(plyr->swing.frame_max, power);
    }

    switch (shot_level) {
    case 0:
        plyr->swing.frame_trg_impact = plyr->swing.frame_impact;
        break;
    case 1:
        if (plyr->rand1shot[1] % 2 == 1) {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact + 2.4;
        } else {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact - 0.9;
        }
        break;
    case 2:
        if (plyr->rand1shot[1] % 2 == 1) {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact + 2.4;
        } else {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact - 0.9;
        }
        break;
    case 3:
        if (plyr->rand1shot[1] % 2 == 1) {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact + 3.6;
        } else {
            plyr->swing.frame_trg_impact = plyr->swing.frame_impact - 1.8;
        }
        break;
    default:
        plyr->swing.frame_trg_impact = plyr->swing.frame_impact + (plyr->rand1shot[1] % 3 - 1.2);
        break;
    }
}

/*
================
CalcRemainShotNumImage

How many strokes the player means to need on this hole after the next one. It wants to be cpu_score_tbl strokes behind the best
human player, or the best other computer player if there is none, or else two under its own score.
The higher the Rank, the fewer strokes it wants
================
*/
int CalcRemainShotNumImage(GameInfo *game, Plyr *plyr)
{
    int total_shot_image;
    int max_player_score;
    int max_com_score;
    int target_score;
    int cpu_score_tbl[18] = { -1, 0, 1, 1, 0, 0, -1, -1, 0, 0, 1, 1, 0, 0, -1, 0, 1, 1 };
    int score_offset_with_image;
    int img_score_ofs_by_plyr;
    int loop;

    max_player_score = max_com_score = 999;

    for (loop = 0; loop < game->player_num; loop++) {
        if (loop == plyr->no) {
            continue;
        }
        if (!game->plyr_ary[loop].is_cpu) {
            if (game->plyr_ary[loop].pl_totalScore < max_player_score) {
                max_player_score = game->plyr_ary[loop].pl_totalScore;
            }
        } else {
            if (game->plyr_ary[loop].pl_totalScore < max_com_score) {
                max_com_score = game->plyr_ary[loop].pl_totalScore;
            }
        }
    }
    if (max_player_score != 999) {
        target_score = max_player_score;
    } else {
        target_score = max_com_score;
    }

    if (target_score == 999) {
        target_score = plyr->pl_totalScore - 2;
    }

    switch (plyr->pd->Rank) {
    case PLAYER_RANK_KEN:
        img_score_ofs_by_plyr = 1;
        break;
    case PLAYER_RANK_PRO:
        img_score_ofs_by_plyr = 0;
        break;
    case PLAYER_RANK_TPRO:
        img_score_ofs_by_plyr = -1;
        break;
    case PLAYER_RANK_WPRO:
        img_score_ofs_by_plyr = -2;
        break;
    default:
        img_score_ofs_by_plyr = 0;
        DBG_Err("AskRemainShotNumImage: plyrRankErr!!!!!!!!!!!!!!!!!\n", NULL, NULL, NULL);
        break;
    }

    score_offset_with_image = plyr->pl_totalScore - target_score - (cpu_score_tbl[plyr->hole] + img_score_ofs_by_plyr);

    if (score_offset_with_image >= 2) {
        total_shot_image = plyr->par_count - 1;
    } else if (score_offset_with_image == 1) {
        total_shot_image = plyr->par_count - 1;
    } else if (score_offset_with_image == 0) {
        total_shot_image = plyr->par_count;
    } else if (score_offset_with_image == -1) {
        total_shot_image = plyr->par_count + 1;
    } else {
        total_shot_image = plyr->par_count + 1;
    }
    return total_shot_image - (plyr->pl_count + 1);
}

/*
================
CalcShotLv

Returns the shot level. willShotTillCupin is how many strokes the hole needs after the best point of the list. 0 strokes to spare
make a perfect shot, more of them a worse one, partly by chance
================
*/
int CalcShotLv(Plyr *plyr, int img_stroke_num_remain)
{
    int needed_shot_remain;    // unused in the original as well: the debug info and the stack frame have it
    int willShotTillCupin;
    int shotLv;

    if (plyr->remain <= 1.0f) {
        return 0;
    }

    willShotTillCupin = plyr->spnt[0].restStrk;

    if (willShotTillCupin == 6) {    // a point for want of a better one
        return 0;
    }

    if (img_stroke_num_remain - (willShotTillCupin + 1) < 0) {
        shotLv = 0;
    } else if (img_stroke_num_remain - (willShotTillCupin + 1) < 2) {
        shotLv = 1;
    } else if (img_stroke_num_remain - (willShotTillCupin + 1) == 2) {
        if (plyr->swing.ball.shot_attr == L_GREEN) {
            shotLv = 2;
        } else if (willShotTillCupin < 2) {
            shotLv = 2;
        } else {
            if (plyr->rand1shot[0] & 1) {
                shotLv = 2;
            } else {
                shotLv = 1;
            }
        }
    } else {
        if (plyr->swing.ball.shot_attr == L_GREEN) {
            shotLv = 2;
        } else if (willShotTillCupin < 2) {
            if (plyr->rand1shot[0] & 1) {
                shotLv = 2;
            } else {
                shotLv = 3;
            }
        } else {
            if (plyr->rand1shot[0] % 10 < 3) {
                shotLv = 1;
            } else if (plyr->rand1shot[0] % 10 < 6) {
                shotLv = 2;
            } else {
                shotLv = 3;
            }
        }
    }
    return shotLv;
}

/*
================
CpuSpntSlct

Returns the first point of the list that hasn't been aimed at on this hole, or the one before it if that costs a stroke more than
the first.
BUG: if all have been aimed at, it reads the entry behind the list
================
*/
int CpuSpntSlct(GameInfo *game, Plyr *plyr, int shotLv)
{
    int spnt_slct;

    for (spnt_slct = 0; spnt_slct < plyr->spnt_num; spnt_slct++) {
        if (game->selectedDatSpntIdxList[plyr->spnt[spnt_slct].datSpntIdx] == 0) {
            break;
        }
    }

    while (plyr->spnt[spnt_slct].restStrk - plyr->spnt[0].restStrk >= 1.0) {    // once at most: it ends in a break
        spnt_slct--;
        break;
    }

    if (spnt_slct < 0) {
        spnt_slct = 0;
    }

    return spnt_slct;
}

/*
================
CpuSetPower

Returns the power for the shot: the right one, changed by up to 12 percent. type 1 always hits too weakly, type 0 too hard. The
shot is tried first; if it ends in a hazard, or needs more than full power, and the level doesn't allow that, the power is put
right
================
*/
float CpuSetPower(Plyr *plyr, int shot_level)
{
    float timing_miss_percent;
    float power;
    BOOL possibleOverSwing = 0;
    BOOL possibleHazzard = 0;
    BOOL possibleSeriousHazzard = 0;
    PlyrSwing simulateSwing;

    switch (shot_level) {
    case 0:
        timing_miss_percent = 0.0f;
        break;
    case 1:
        timing_miss_percent = 0.04f;
        break;
    case 2:
        timing_miss_percent = 0.08f;
        switch (plyr->cpu.type) {
        case 1:
            possibleHazzard = 1;
            break;
        case 0:
            if (plyr->swing.club < CLUB_IRON_4) {
                possibleOverSwing = 1;
                break;
            } else {
                possibleHazzard = 1;
                break;
            }
        default:
            DBG_Err("CpuSetPower: plyr.cpu.type Err!!!!!!!!!!!!\n", (void *) (int) plyr->cpu.type, NULL, NULL);
        }
        break;
    case 3:
        timing_miss_percent = 0.12f;

        possibleHazzard = 1;
        possibleOverSwing = 1;
        possibleSeriousHazzard = 1;
        break;
    default:
        timing_miss_percent = 0.0f;
        DBG_Err("CpuSetPower :shot_level error !!!!!!!!!!\n", NULL, NULL, NULL);
        break;
    }

    switch (plyr->cpu.type) {
    case 0:
        break;
    case 1:
        timing_miss_percent *= -1.0f;
        break;
    }

    power = plyr->swing.img_pow * (timing_miss_percent + 1.0);

    simulateSwing = plyr->swing;
    simulateSwing.ball = plyr->ball;
    simulateSwing.power = power;
    if (simulateSwing.power > 1.0f) {
        simulateSwing.power = 1.0f;
    }
    if (simulateSwing.power < 0.001f) {
        simulateSwing.power = 0.001f;
    }

    game_ShtSimulate(plyr, &simulateSwing, 0, -1);

    if (possibleSeriousHazzard == 0) {
        if (game_IsSeriousHazzard(simulateSwing.ball.stop_attr)) {
            power = plyr->swing.power;
        }
    }
    if (possibleHazzard == 0) {
        if (game_IsHazzard(simulateSwing.ball.stop_attr)) {
            power = plyr->swing.power;
        }
    }
    if (possibleOverSwing == 0) {
        if (power > 1.0f) {
            power = 1.0f;
        }
    }

    return power;
}
