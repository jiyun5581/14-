//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#define _CRT_SECURE_NO_WARNINGS    // Visual Studio : allow fopen/fscanf/sscanf

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player
typedef struct player {
    char name[MAX_CHARNAME];
    int  position;          //index of the node where the player is
    int  energy;            //current energy (can be negative because of experiments)
    int  accumCredit;       //accumulated credit
    int  flag_exp;          //1 : experimenting
    int  exp_threshold;     //success criterion of the experiment
    int  flag_graduate;     //1 : graduated
} player_t;

static player_t* cur_player;
static int player_nr;


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
int rolldie(int player);
void actionNode(int player);

static void readLine(char* buf, int size);
static int  readNumber(char* prompt, int min, int max);
static int  findLaboratory(void);
static int  tryExperiment(int player);



//keyboard input helpers (fgets based, so fflush(stdin) is not needed)
static void readLine(char* buf, int size)
{
    if (fgets(buf, size, stdin) == NULL)
    {
        buf[0] = '\0';
        return;
    }

    if (strchr(buf, '\n') != NULL)
        buf[strcspn(buf, "\n")] = '\0';
    else
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)     //flush the rest of a long line
            ;
    }
}

static int readNumber(char* prompt, int min, int max)
{
    char buf[MAX_CHARNAME];
    int value;

    while (1)
    {
        printf("%s", prompt);
        readLine(buf, MAX_CHARNAME);
        if (sscanf(buf, "%d", &value) == 1 && value >= min && value <= max)
            return value;
        printf("  -> invalid input! (%d ~ %d)\n", min, max);
    }
}



//player ---------------------------------------------------------------------------------
void generatePlayers(int n, int initEnergy)
{
    int i;
    char buf[MAX_CHARNAME];

    for (i = 0; i < n; i++)
    {
        do {
            printf("Input player %i's name : ", i + 1);
            readLine(buf, MAX_CHARNAME);
        } while (buf[0] == '\0');

        strncpy(cur_player[i].name, buf, MAX_CHARNAME - 1);
        cur_player[i].name[MAX_CHARNAME - 1] = '\0';
        cur_player[i].position = 0;             //start at home
        cur_player[i].energy = initEnergy;      //energy of the home node
        cur_player[i].accumCredit = 0;
        cur_player[i].flag_exp = 0;
        cur_player[i].exp_threshold = 0;
        cur_player[i].flag_graduate = 0;
    }
}

void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);

        printf("%s : at %s(%i), %s, credit %i/%i, energy %i\n",
               cur_player[i].name,
               smmObj_getObjectName(boardPtr), cur_player[i].position,
               cur_player[i].flag_exp ? "experimenting" : "not experimenting",
               cur_player[i].accumCredit, GRADUATE_CREDIT,
               cur_player[i].energy);
    }
    printf("===================================================================\n");
}

int isGraduated(void)
{
    int i;

    for (i = 0; i < player_nr; i++)
        if (cur_player[i].flag_graduate == 1)
            return 1;
    return 0;
}



//grade ---------------------------------------------------------------------------------
void* findGrade(int player, char *lectureName)
{
    int i;
    int listNr = LISTNO_OFFSET_GRADE + player;
    int len = smmdb_len(listNr);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(listNr, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}

smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % (smmGrade_Cm + 1));     //A+ ~ C- random
    void* gradePtr = smmObj_genObject(lectureName, smmObjType_grade, smmNode_lecture, credit, 0, grade);

    if (gradePtr == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr) != 0)
    {
        printf("[ERROR] failed to store the grade of %s\n", lectureName);
        return smmGrade_none;
    }

    cur_player[player].accumCredit += credit;
    return grade;
}

float calcAverageGrade(int player)
{
    int i;
    int listNr = LISTNO_OFFSET_GRADE + player;
    int len = smmdb_len(listNr);
    int totalCredit = 0;
    float sum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(listNr, i);
        sum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * smmObj_getNodeCredit(gradePtr);
        totalCredit += smmObj_getNodeCredit(gradePtr);
    }

    return (totalCredit > 0) ? sum / totalCredit : 0.0f;
}

void printGrades(int player)
{
    int i;
    int listNr = LISTNO_OFFSET_GRADE + player;
    int len = smmdb_len(listNr);

    printf("\n  ------ %s's grade history ------\n", cur_player[player].name);
    if (len == 0)
        printf("  (no lecture yet)\n");
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(listNr, i);
        printf("  %2i. %s : credit %i, grade %s\n", i + 1,
               smmObj_getObjectName(gradePtr),
               smmObj_getNodeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  total credit : %i, average grade : %.2f\n", cur_player[player].accumCredit, calcAverageGrade(player));
    printf("  ---------------------------------\n");
}



//game actions ---------------------------------------------------------------------------------
int rolldie(int player)
{
    char buf[MAX_CHARNAME];

    while (1)
    {
        printf(" %s, press Enter to roll a die (press g + Enter to see grade): ", cur_player[player].name);
        readLine(buf, MAX_CHARNAME);

        if (buf[0] == 'g' || buf[0] == 'G')
            printGrades(player);
        else
            break;
    }

    return (rand()%MAX_DIE + 1);
}

//move "step" nodes printing all the passed nodes. stops immediately when the player graduates
void goForward(int player, int step)
{
    int i;
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);

    printf("  %s moves : %s", cur_player[player].name, smmObj_getObjectName(boardPtr));

    for (i = 0; i < step; i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf(" -> %s", smmObj_getObjectName(boardPtr));

        if (smmObj_getNodeType(boardPtr) == smmNode_home)
        {
            //passing home : energy supply
            cur_player[player].energy += smmObj_getNodeEnergy(boardPtr);
            printf("(+%i energy)", smmObj_getNodeEnergy(boardPtr));

            //enough credit and arrived at home : graduation (game ends immediately)
            if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                break;
            }
        }
    }
    printf("\n");
}

static int findLaboratory(void)
{
    int i;

    for (i = 0; i < board_nr; i++)
        if (smmObj_getNodeType(smmdb_getData(LISTNO_NODE, i)) == smmNode_laboratory)
            return i;
    return -1;
}

//experimenting player tries the experiment. returns the die value if succeeded (can move), 0 if failed
static int tryExperiment(int player)
{
    void* labPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int die;

    printf("  %s is experimenting. (success : die >= %i)\n", cur_player[player].name, cur_player[player].exp_threshold);
    die = rolldie(player);

    cur_player[player].energy -= smmObj_getNodeEnergy(labPtr);     //energy can be negative
    printf("  die : %i, experiment consumed %i energy (energy %i)\n", die, smmObj_getNodeEnergy(labPtr), cur_player[player].energy);

    if (die >= cur_player[player].exp_threshold)
    {
        cur_player[player].flag_exp = 0;
        printf("  Experiment succeeded! %s finishes the experiment and moves.\n", cur_player[player].name);
        return die;
    }

    printf("  Experiment failed... %s stays in %s.\n", cur_player[player].name, smmObj_getObjectName(labPtr));
    return 0;
}

//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int type = smmObj_getNodeType(boardPtr);
    char* name = smmObj_getObjectName(boardPtr);
    int credit = smmObj_getNodeCredit(boardPtr);
    int energy = smmObj_getNodeEnergy(boardPtr);
    char buf[MAX_CHARNAME];

    printf("  -> %s stays at %s (%s)\n", cur_player[player].name, name, smmObj_getNodeName((smmNode_e)type));

    switch(type)
    {
        case smmNode_lecture:
            if (findGrade(player, name) != NULL)
            {
                printf("     %s already took %s.\n", cur_player[player].name, name);
            }
            else if (cur_player[player].energy < energy)
            {
                printf("     not enough energy to take %s (need %i, current %i).\n", name, energy, cur_player[player].energy);
            }
            else
            {
                printf("     lecture %s : credit %i, energy %i\n", name, credit, energy);
                if (readNumber("     take the lecture? (1 : take, 0 : drop) : ", 0, 1) == 1)
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    if (grade != smmGrade_none)
                    {
                        cur_player[player].energy -= energy;
                        printf("     %s took %s and got %s! (credit %i, energy %i)\n", cur_player[player].name, name,
                               smmObj_getGradeName(grade), cur_player[player].accumCredit, cur_player[player].energy);
                    }
                }
                else
                    printf("     %s dropped %s.\n", cur_player[player].name, name);
            }
            break;

        case smmNode_restaurant:
            cur_player[player].energy += energy;
            printf("     let's eat! %s gets %i energy (energy %i)\n", cur_player[player].name, energy, cur_player[player].energy);
            break;

        case smmNode_laboratory:
            if (cur_player[player].flag_exp)
                printf("     %s is experimenting here.\n", cur_player[player].name);
            else
                printf("     just visiting. (not experimenting)\n");
            break;

        case smmNode_home:
            //energy was already supplied when passing home (goForward)
            printf("     home sweet home. (energy %i)\n", cur_player[player].energy);
            break;

        case smmNode_experiment:
        {
            int lab = findLaboratory();

            if (lab < 0)
            {
                printf("     there is no laboratory on the board.\n");
                break;
            }
            cur_player[player].flag_exp = 1;
            cur_player[player].exp_threshold = rand()%MAX_DIE + 1;     //within the die range
            cur_player[player].position = lab;
            printf("     experiment time! %s moves to %s. (success : die >= %i)\n", cur_player[player].name,
                   smmObj_getObjectName(smmdb_getData(LISTNO_NODE, lab)), cur_player[player].exp_threshold);
            break;
        }

        case smmNode_foodChance:
            if (food_nr > 0)
            {
                void* foodPtr;

                printf("     food chance! press Enter to pick a food card : ");
                readLine(buf, MAX_CHARNAME);
                foodPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
                cur_player[player].energy += smmObj_getNodeEnergy(foodPtr);
                printf("     %s picks %s : %+i energy (energy %i)\n", cur_player[player].name,
                       smmObj_getObjectName(foodPtr), smmObj_getNodeEnergy(foodPtr), cur_player[player].energy);
            }
            break;

        case smmNode_festival:
            if (festival_nr > 0)
            {
                void* festPtr;

                printf("     festival! press Enter to pick a festival card : ");
                readLine(buf, MAX_CHARNAME);
                festPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
                printf("     MISSION : %s\n", smmObj_getObjectName(festPtr));
                printf("     (press Enter when the mission is done) ");
                readLine(buf, MAX_CHARNAME);
            }
            break;

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* boardObj;

        if (board_nr == 0 && type != smmNode_home)
        {
            printf("[ERROR] the first node must be home!\n");
            fclose(fp);
            return -1;
        }

        boardObj = smmObj_genObject(name, smmObjType_board, type, credit, energy, smmGrade_none);
        if (smmdb_addTail(LISTNO_NODE, boardObj) == 0)
        {
            printf("  node %i : %s, %s(%i), credit %i, energy %i\n", board_nr, name,
                   smmObj_getNodeName((smmNode_e)type), type, credit, energy);
            board_nr++;
        }
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node!\n");
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* foodObj = smmObj_genObject(name, smmObjType_food, 0, 0, energy, smmGrade_none);
        if (smmdb_addTail(LISTNO_FOODCARD, foodObj) == 0)
        {
            printf("  food %i : %s, energy %i\n", food_nr, name, energy);
            food_nr++;
        }
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void* festObj = smmObj_genObject(name, smmObjType_fest, 0, 0, 0, smmGrade_none);
        if (smmdb_addTail(LISTNO_FESTCARD, festObj) == 0)
        {
            printf("  festival %i : %s\n", festival_nr, name);
            festival_nr++;
        }
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);



    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n=======================================================\n");
    printf("        Sookmyung Marble !! Let's graduate (%i credits)\n", GRADUATE_CREDIT);
    printf("=======================================================\n\n");

    sprintf(name, "input player number (1 ~ %i) : ", MAX_PLAYER);
    player_nr = readNumber(name, 1, MAX_PLAYER);     //repeats until a valid number is given

    cur_player = (player_t*)malloc(player_nr * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate players\n");
        return -1;
    }
    generatePlayers(player_nr, smmObj_getNodeEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n>>> %s's turn <<<\n", cur_player[turn].name);

        //4-2. die rolling (if not in experiment)
        if (cur_player[turn].flag_exp)
        {
            die_result = tryExperiment(turn);
        }
        else
        {
            die_result = rolldie(turn);
            printf("  die : %i\n", die_result);
        }

        if (die_result > 0)
        {
            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (cur_player[turn].flag_graduate == 0)
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end : print the lecture history of the graduated player
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate)
        {
            printf("\n*******************************************************\n");
            printf("   Congratulations! %s graduated! (credit %i)\n", cur_player[i].name, cur_player[i].accumCredit);
            printf("*******************************************************\n");
            printGrades(i);
        }
    }

    free(cur_player);

    printf("\npress Enter to exit...");
    readLine(name, MAX_CHARNAME);

    return 0;
}
