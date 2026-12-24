// game_npc.c -- the computer players that take part in a tour without being seen: their scores, groups and ranks
//
// Up to ten of them play in groups of two. At the start each group is one hole ahead of the next one, and the last group is one
// hole ahead of the players. After every shot of the players one group finishes its hole, in an order that is shuffled for every
// hole; when the hole is over, the remaining groups do.

#include "common.h"

static void game_NpcEventCheck(GameInfo *game, int hole, int player);
static char game_NpcGetScore(GameInfo *game, int playerNo, int holeNo);
static void game_NpcPlayerInit(GameInfo *game);
static void game_NpcGetPlayerGroupScore(GameInfo *game, int holeNo);
static void game_NpcScoreRankingSort(GameInfo *game);
static void game_NpcMakeHoleOutOrder(GameInfo *game);
static void game_NpcSetGroupMember(GameInfo *game);

// How good everybody is who can take part in a tour: level, the three courses (1: plays well there), biggame and tokui_club, the
// last two not used here. A player's number is 0 to 6 for GLB_common->Player and 7 to 66 for GLB_common->NpcPlayer. The second
// part is the same as in dat/dat_npc.c, but for tokui_club, which is 0 everywhere
static NPCPOINT game_npc_point[67] = {
    { 15, { 1, 0, 0 }, 1, 0 }, { 15, { 1, 1, 0 }, 0, 0 }, { 16, { 1, 0, 0 }, 1, 0 }, { 16, { 1, 1, 0 }, 0, 0 },
    { 17, { 1, 0, 1 }, 1, 0 }, { 17, { 0, 1, 1 }, 0, 0 }, { 18, { 1, 1, 1 }, 1, 0 },

    { 22, { 0, 1, 1 }, 1, 0 }, { 20, { 1, 0, 0 }, 1, 0 }, { 20, { 1, 0, 1 }, 1, 0 }, { 20, { 1, 1, 0 }, 0, 0 },
    { 19, { 0, 1, 0 }, 0, 0 }, { 19, { 1, 1, 1 }, 1, 0 }, { 19, { 1, 0, 1 }, 1, 0 }, { 18, { 1, 1, 0 }, 0, 0 },
    { 18, { 0, 1, 1 }, 1, 0 }, { 18, { 1, 1, 0 }, 1, 0 }, { 17, { 1, 1, 1 }, 0, 0 }, { 17, { 1, 1, 1 }, 0, 0 },
    { 17, { 0, 0, 0 }, 1, 0 }, { 16, { 1, 1, 1 }, 1, 0 }, { 16, { 1, 0, 1 }, 0, 0 }, { 16, { 0, 1, 1 }, 0, 0 },
    { 15, { 0, 1, 0 }, 1, 0 }, { 15, { 1, 0, 0 }, 0, 0 }, { 15, { 0, 0, 1 }, 0, 0 }, { 14, { 1, 1, 1 }, 0, 0 },
    { 20, { 1, 0, 0 }, 1, 0 }, { 20, { 1, 1, 0 }, 1, 0 }, { 19, { 1, 1, 1 }, 1, 0 }, { 19, { 1, 1, 0 }, 0, 0 },
    { 18, { 1, 0, 1 }, 1, 0 }, { 18, { 0, 1, 1 }, 0, 0 }, { 17, { 1, 1, 1 }, 0, 0 }, { 17, { 0, 1, 0 }, 0, 0 },
    { 16, { 0, 0, 0 }, 1, 0 }, { 16, { 0, 0, 1 }, 0, 0 }, { 15, { 1, 0, 1 }, 0, 0 }, { 15, { 1, 0, 1 }, 1, 0 },
    { 14, { 0, 1, 0 }, 0, 0 }, { 14, { 0, 0, 0 }, 0, 0 }, { 13, { 1, 1, 0 }, 1, 0 }, { 13, { 0, 1, 0 }, 0, 0 },
    { 12, { 0, 1, 0 }, 0, 0 }, { 12, { 1, 0, 0 }, 0, 0 }, { 11, { 0, 0, 1 }, 0, 0 }, { 11, { 1, 0, 0 }, 0, 0 },
    { 15, { 1, 1, 1 }, 0, 0 }, { 15, { 0, 0, 1 }, 0, 0 }, { 14, { 1, 1, 0 }, 0, 0 }, { 14, { 0, 0, 0 }, 0, 0 },
    { 14, { 0, 0, 0 }, 0, 0 }, { 13, { 1, 0, 0 }, 0, 0 }, { 13, { 0, 0, 0 }, 0, 0 }, { 13, { 0, 0, 1 }, 0, 0 },
    { 12, { 1, 0, 0 }, 0, 0 }, { 12, { 1, 0, 0 }, 0, 0 }, { 12, { 0, 0, 0 }, 0, 0 }, { 12, { 1, 0, 0 }, 0, 0 },
    { 12, { 0, 0, 0 }, 0, 0 }, { 11, { 0, 0, 0 }, 0, 0 }, { 11, { 1, 0, 0 }, 0, 0 }, { 11, { 0, 0, 0 }, 0, 0 },
    { 11, { 1, 0, 1 }, 0, 0 }, { 10, { 0, 1, 0 }, 0, 0 }, { 10, { 0, 0, 0 }, 0, 0 }, { 10, { 1, 0, 0 }, 0, 0 }
};

// How far under par they can be at most, for each hole of the three courses. -2 stands only at holes of more than 510 yards by
// dat/dat_cors.c.
// BUG: on the third course these lengths don't belong to the holes, so -2 stands at a par 3 (hole 2) and two par 4s (8 and 17),
// and at none of the par 5s
static char game_npc_hole_max[3][18] = {
    { -1, -1, -1, -1, -1, -1, -1, -2, -1, -1, 0, -1, -1, -1, -1, -1, -2, -1 },
    { -1, -1, -1, -1, -1, -2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -2, -1 },
    { -1, -2, -1, -1, -1, -1, -1, -2, -1, -1, -1, -1, -1, -1, -1, -1, -2, -1 }
};
GameNpcInfo game_npc_info[67];    // by the same numbers as game_npc_point
int game_npc_score_ranking_new[15];    // the numbers of all who take part, the best first
static int game_npc_tour_num;
static int game_npc_group_num;
static int game_npc_member[10];    // who takes part, up to the first -1
GameNpcGroup game_npc_group[5];
int game_npc_bad_event[2];    // 1: has happened, see game_NpcEventCheck
int game_npc_good_event;
int game_npc_hole_out_group_order[5];
char game_npc_next_hole_out;    // index in game_npc_hole_out_group_order

/*
================
game_NpcTransNpcScore

Copies a score to where the boards and the opening program read it
================
*/
void game_NpcTransNpcScore(GameInfo *game, int player, int hole)
{
    if (player < GOLF_PLAYER_MAX) {
        GLB_common->Player[player].Score[hole] = game_npc_info[player].score[hole];
    } else {
        GLB_common->NpcPlayer[player - GOLF_PLAYER_MAX].Score[hole] = game_npc_info[player].score[hole];
    }
}

/*
================
game_NpcMakeScore

Lets a group play its next hole.
BUG: par_cnt is the par of the hole that the players are on, and the groups are ahead of them. Where the pars of the two
holes differ, the total is wrong
================
*/
void game_NpcMakeScore(GameInfo *game, int groupNo, int hole, int event_flag)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int total;
    int player;

    if (game_npc_group[groupNo].holeNo == 18) {
        return;
    }

    for (i = 0; i < 2; i++) {
        player = game_npc_group[groupNo].member[i];
        if (player == -1) {
            break;
        }
        game_npc_info[player].score[hole] = game_NpcGetScore(game, player, hole);
        game_npc_info[player].cur_hole = hole + 1;

        game_NpcTransNpcScore(game, player, hole);
    }

    for (i = 0; i < 2; i++) {
        player = game_npc_group[groupNo].member[i];
        if (player == -1) {
            break;
        }
        if (hole == 0) {
            game_npc_info[player].total_score[hole] = game_npc_info[player].score[hole] - game->par_cnt;
        } else {
            total = game_npc_info[player].total_score[hole - 1];
            game_npc_info[player].total_score[hole] += total + game_npc_info[player].score[hole] - game->par_cnt;
        }

        game_npc_info[player].cur_score = game_npc_info[player].total_score[hole];

        if (event_flag) {
            game_NpcEventCheck(game, hole, player);
        }
    }

    game_npc_group[groupNo].holeOutFlag = 1;

    game_npc_group[groupNo].holeNo++;
}

/*
================
game_NpcAllPlayerHoleOut

The end of a hole: the groups that are still playing finish theirs, and all get their new ranks
================
*/
void game_NpcAllPlayerHoleOut(GameInfo *game, int hole)
{
    int i;
    int group;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    printf("AllNpcGroupHoleOut!!   \n");
    for (i = 0; i < game_npc_group_num; i++) {
        if (game_npc_group[i].holeOutFlag == 0 && game_npc_group[i].member[0] != -1) {
            printf("%d", i);
            game_NpcMakeScore(game, i, game_npc_group[i].holeNo, 1);
        }
    }
    printf("\n");

    game_NpcGetPlayerGroupScore(game, hole);

    for (i = 0; i < 5; i++) {
        game_npc_group[i].holeOutFlag = 0;
    }

    game_NpcMakeHoleOutOrder(game);

    game_NpcScoreRankingSort(game);
}

/*
================
game_NpcEventCheck

Keeps a tour exciting. Somebody who is five strokes or more ahead of the player gets one more in a third of the cases, unless the
player himself is four over par or worse. Two holes of each course give one of the first three a triple bogey, and one hole gives
one of the first ten an eagle, each of them once in a tour
================
*/
static void game_NpcEventCheck(GameInfo *game, int hole, int player)
{
    char bad_flag = 0;
    char good_flag = 0;
    char p_score;
    int j;
    int total;

    p_score = game->cur_plyr->pl_totalScore;

    if (p_score < 4 && game_npc_info[player].cur_score + 5 <= p_score) {
        j = RND_Generate(0) % 3;
        if (j == 0) {
            game_npc_info[player].score[hole] += 1;

            total = game_npc_info[player].total_score[hole - 1];
            game_npc_info[player].total_score[hole] = total + game_npc_info[player].score[hole]
                    - DAT_GetPar(game->course, hole);

            game_npc_info[player].cur_score = game_npc_info[player].total_score[hole];

            game_NpcTransNpcScore(game, player, hole);
        }
    }

    switch (GLB_common->PlayerCourse + 1) {
    case 1:
        if (hole == 5) {
            bad_flag = 1;
        }
        if (hole == 13) {
            bad_flag = 2;
        }
        if (hole == 8) {
            good_flag = 1;
        }
        break;
    case 2:
        if (hole == 5) {
            bad_flag = 1;
        }
        if (hole == 12) {
            bad_flag = 2;
        }
        if (hole == 16) {
            good_flag = 1;
        }
        break;
    case 3:
        if (hole == 7) {
            bad_flag = 1;
        }
        if (hole == 14) {
            bad_flag = 2;
        }
        if (hole == 17) {
            good_flag = 1;
        }
        break;
    }
    if (!bad_flag && !good_flag) {
        return;
    }

    if (bad_flag == 1 && game_npc_bad_event[0] == 0) {
        if (game_npc_info[player].new_rank < 4) {
            game_npc_info[player].score[hole] = DAT_GetPar(game->course, hole) + 3;

            total = game_npc_info[player].total_score[hole - 1];
            game_npc_info[player].total_score[hole] = total + game_npc_info[player].score[hole]
                    - DAT_GetPar(game->course, hole);

            game_npc_info[player].cur_score = game_npc_info[player].total_score[hole];

            game_NpcTransNpcScore(game, player, hole);
            game_npc_bad_event[0] = 1;
        }
    }
    if (bad_flag == 2 && game_npc_bad_event[1] == 0) {
        if (game_npc_info[player].new_rank < 4) {
            game_npc_info[player].score[hole] = game->par_cnt + 3;    // BUG: see game_NpcMakeScore

            total = game_npc_info[player].total_score[hole - 1];
            game_npc_info[player].total_score[hole] = total + game_npc_info[player].score[hole]
                    - DAT_GetPar(game->course, hole);

            game_npc_info[player].cur_score = game_npc_info[player].total_score[hole];

            game_NpcTransNpcScore(game, player, hole);
            game_npc_bad_event[1] = 1;
        }
    }

    if (good_flag == 1 && game_npc_good_event == 0) {
        if (game_npc_info[player].new_rank < 11) {
            game_npc_info[player].score[hole] = DAT_GetPar(game->course, hole) - 2;

            total = game_npc_info[player].total_score[hole - 1];
            game_npc_info[player].total_score[hole] = total + game_npc_info[player].score[hole]
                    - DAT_GetPar(game->course, hole);

            game_npc_info[player].cur_score = game_npc_info[player].total_score[hole];

            game_NpcTransNpcScore(game, player, hole);
            game_npc_good_event = 1;
        }
    }
}

/*
================
game_NpcPlayerCourseStart

Chooses who takes part, and lets the groups play the holes that they are ahead
================
*/
void game_NpcPlayerCourseStart(GameInfo *game)
{
    int i, group, hole = 0;

    game_npc_bad_event[0] = 0;
    game_npc_bad_event[1] = 0;
    game_npc_good_event = 0;

    game_NpcPlayerInit(game);

    memset(game_npc_score_ranking_new, 0, sizeof(game_npc_score_ranking_new));

    game_NpcSetGroupMember(game);
    printf("===================   Make score Course Start !!  ======================\n");

    for (hole = 0; hole < game_npc_group_num; hole++) {
        for (group = game_npc_group_num - 1 - hole; group >= 0; group--) {
            printf("game_npc_group:%d  hole:%d\n", group, hole);
            game_NpcMakeScore(game, group, hole, 0);
        }
        printf("\n");
    }

    for (i = 0; i < 5; i++) {
        game_npc_group[i].holeOutFlag = 0;
    }

    game_NpcMakeHoleOutOrder(game);
    game_npc_next_hole_out = 0;
}

/*
================
game_NpcGetScore

Makes up a score. Of the eagles three quarters become birdies, and half of the birdies become pars
================
*/
static char game_NpcGetScore(GameInfo *game, int playerNo, int holeNo)
{
    int score;
    int point;
    int adj;
    int bonus;
    u_char kitei;
    int roundLevel;

    roundLevel = 0;

    point = game_npc_point[playerNo].level;

    if (game_npc_point[playerNo].course[GLB_common->PlayerCourse] == 1) {
        point += 3;
    }

    point += 2;

    kitei = DAT_GetPar(game->course, holeNo);
    bonus = (kitei + roundLevel) * 10;
    bonus = RND_Generate(0) % (bonus + 1);

    score = (kitei * 10 - point + bonus) / 10;

    if (game_npc_hole_max[GLB_common->PlayerCourse][holeNo] > score - kitei) {
        score = game_npc_hole_max[GLB_common->PlayerCourse][holeNo] + kitei;
    }

    if (score == kitei - 2) {
        adj = RND_Generate(0) % 4;
        if (adj) {
            score = kitei - 1;
        }
    } else if (score == kitei - 1) {
        adj = RND_Generate(0) % 2;
        if (adj) {
            score = kitei;
        }
    }
    return score;
}

/*
================
game_NpcPlayerInit
================
*/
static void game_NpcPlayerInit(GameInfo *game)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; i < 67; i++) {
        memset(&game_npc_info[i], 0, sizeof(GameNpcInfo));
    }
}

/*
================
game_NpcGetPlayerGroupScore

Enters what the players of the game scored
================
*/
static void game_NpcGetPlayerGroupScore(GameInfo *game, int holeNo)
{
    int player;
    int total;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    Plyr *plyr;

    for (i = 0; i < game->player_num; i++) {
        plyr = &game->plyr_ary[i];
        player = plyr->pd->no;
        game_npc_info[player].score[holeNo] = plyr->pl_count;
        game_npc_info[player].cur_hole++;
    }
    for (i = 0; i < game->player_num; i++) {
        plyr = &game->plyr_ary[i];
        player = plyr->pd->no;
        game_npc_info[player].total_score[holeNo] = plyr->pl_totalScore;

        game_npc_info[player].cur_score = plyr->pl_totalScore;
    }
}

/*
================
game_NpcScoreRankingSort

Sorts all who take part by score and gives them their ranks. The same score means the same rank, and the ranks after it are left
out. rank_info is the number of places won
================
*/
static void game_NpcScoreRankingSort(GameInfo *game)
{
    int tmp;
    int i;
    int j;
    int abs;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int rank;
    int plus;
    int player[2];
    int member[20];

    rank = 1;
    plus = 0;

    for (i = 0; i < game->player_num; i++) {
        member[i] = game->plyr_ary[i].pd->no;
    }
    for (j = 0; game_npc_member[j] != -1; j++, i++) {
        if (j >= 10) {
            break;
        }
        member[i] = game_npc_member[j];
    }
    member[i] = -1;

    for (i = 0; member[i] != -1; i++) {
        game_npc_score_ranking_new[i] = member[i];
    }

    for (j = 0; j < game_npc_tour_num + game->player_num - 1; j++) {
        for (i = j; i < game_npc_tour_num + game->player_num - 1; i++) {
            if (game_npc_info[game_npc_score_ranking_new[j]].cur_score
                    > game_npc_info[game_npc_score_ranking_new[i + 1]].cur_score) {
                tmp = game_npc_score_ranking_new[j];
                game_npc_score_ranking_new[j] = game_npc_score_ranking_new[i + 1];
                game_npc_score_ranking_new[i + 1] = tmp;
            }
        }
    }

    for (i = 0; i < 10; i++) {
        printf("%d : %d\n", i, game_npc_score_ranking_new[i]);
    }

    for (i = 0; i < game_npc_tour_num + game->player_num - 1; i++) {
        player[0] = game_npc_score_ranking_new[i];
        player[1] = game_npc_score_ranking_new[i + 1];

        game_npc_info[player[0]].old_rank = game_npc_info[player[0]].new_rank;
        game_npc_info[player[0]].new_rank = rank;
        if (game_npc_info[player[0]].cur_score == game_npc_info[player[1]].cur_score) {
            plus++;
        }
        if (game_npc_info[player[0]].cur_score != game_npc_info[player[1]].cur_score) {
            rank++;
            rank += plus;
            plus = 0;
        }

        game_npc_info[player[1]].old_rank = game_npc_info[player[1]].new_rank;
        game_npc_info[player[1]].new_rank = rank;
    }

    for (i = 0; i < game_npc_tour_num + game->player_num; i++) {
        player[0] = game_npc_score_ranking_new[i];
        game_npc_info[player[0]].rank_info = game_npc_info[player[0]].old_rank - game_npc_info[player[0]].new_rank;
    }
}

/*
================
game_NpcMakeHoleOutOrder

Shuffles the groups
================
*/
static void game_NpcMakeHoleOutOrder(GameInfo *game)
{
    int i;
    int group;
    int tmp;

    for (i = 0; i < game_npc_group_num; i++) {
        game_npc_hole_out_group_order[i] = i;
    }

    game_npc_hole_out_group_order[i] = -1;

    for (i = 0; i < game_npc_group_num; i++) {
        group = RND_Generate(0) % game_npc_group_num;
        tmp = game_npc_hole_out_group_order[i];
        game_npc_hole_out_group_order[i] = game_npc_hole_out_group_order[group];
        game_npc_hole_out_group_order[group] = tmp;
    }
}

/*
================
game_NpcRandomHoleOut

Lets the next group finish its hole. Returns its number, or -1 if all have finished
================
*/
int game_NpcRandomHoleOut(GameInfo *game)
{
    int no;

    if (game_npc_hole_out_group_order[game_npc_next_hole_out] == -1) {
        return -1;
    }

    no = game_npc_hole_out_group_order[game_npc_next_hole_out];

    while (game_npc_group[no].holeNo == 18) {
        game_npc_next_hole_out++;
        if (game_npc_hole_out_group_order[game_npc_next_hole_out] == -1) {
            return -1;
        }
        no = game_npc_hole_out_group_order[game_npc_next_hole_out];
    }

    printf("RondomHoleOut   game_npc_group:%d\n", no);
    game_NpcMakeScore(game, no, game_npc_group[no].holeNo, 1);
    game_npc_next_hole_out++;

    return no;
}

/*
================
game_NpcSetGroupMember

Whoever plays the player's tour this month takes part: the computer players, and those of the seven players who are in
nobody's hands (PlayerST 2). The groups are filled two by two
================
*/
static void game_NpcSetGroupMember(GameInfo *game)
{
    int i;
    int j;
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int tour;

    printf("=====================   Tournament game_npc_group game_npc_member Set !!   =======================\n");

    for (i = 0; i < 10; i++) {
        game_npc_member[i] = -1;
    }
    memset(game_npc_group, -1, sizeof(game_npc_group));
    for (i = 0; i < 5; i++) {
        game_npc_group[i].holeNo = 0;
        game_npc_group[i].holeOutFlag = 0;
    }

    tour = game->plyr_ary[0].pd->NowPlay;

    for (i = 0, j = 0; i < 60; i++) {
        if (j >= 10) {
            break;
        }
        if (GLB_common->NpcPlayer[i].NowPlay == tour) {
            game_npc_member[j] = i + GOLF_PLAYER_MAX;
            j++;
        }
    }

    for (i = 0; i < GOLF_PLAYER_MAX; i++) {
        if (j >= 10) {
            break;
        }
        if (GLB_common->Player[i].NowPlay == tour && GLB_common->Player[i].PlayerST == 2) {
            game_npc_member[j] = i;
            j++;
        }
    }

    for (i = 0; game_npc_member[i] != -1; i++) {
        if (i >= 10) {
            break;
        }
        game_npc_group[i / 2].member[i % 2] = game_npc_member[i];
    }

    game_npc_tour_num = j;
    i--;
    game_npc_group_num = i / 2 + 1;
    printf("game_npc_group_num=%d\n", game_npc_group_num);

    printf("game_npc_tour_num=%d  game_npc_group_num=%d\n", game_npc_tour_num, game_npc_group_num);

    for (i = 0; i < game_npc_tour_num; i++) {
        game_npc_group[i / 2].member[i % 2] = game_npc_member[i];
        printf("game_npc_group[%d].member[%d] = %d\n", i / 2, i % 2, game_npc_group[i / 2].member[i % 2]);
    }
}

/*
================
game_NpcGetRank
================
*/
int game_NpcGetRank(int no)
{
    return game_npc_info[no].new_rank;
}

/*
================
game_NpcGetHole
================
*/
int game_NpcGetHole(int no)
{
    return game_npc_info[no].cur_hole;
}

/*
================
game_NpcGetCurScore
================
*/
int game_NpcGetCurScore(int no)
{
    return game_npc_info[no].cur_score;
}

/*
================
game_NpcGetRankingLine
================
*/
int game_NpcGetRankingLine(int line)
{
    return game_npc_score_ranking_new[line];
}
