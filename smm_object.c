//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//
//  The object structure is defined ONLY in this file (data encapsulation).
//  Other files handle an object as (void*) through the functions below.
//

#define _CRT_SECURE_NO_WARNINGS    // Visual Studio : allow strncpy

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9

static char* smmNodeName[MAX_NODETYPE] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

static char* smmGradeName[MAX_GRADE] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

static float smmGradePoint[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};

/* one structure for every object : node / food card / festival card / grade */
typedef struct smmObject {
    char         name[MAX_CHARNAME];    // node name, food name, festival mission, lecture name
    smmObjType_e objType;               // kind of object
    int          type;                  // node type
    int          credit;                // credit (lecture / grade)
    int          energy;                // consumed or supplied energy
    smmGrade_e   grade;                 // grade (grade object only)
} smmObject_t;



//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));

    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type    = type;
    ptr->credit  = credit;
    ptr->energy  = energy;
    ptr->grade   = grade;

    return (void*)ptr;
}



//member retrieving
char* smmObj_getObjectName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

smmObjType_e smmObj_getObjectType(void* obj)
{
    return ((smmObject_t*)obj)->objType;
}

int smmObj_getNodeType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getNodeCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getNodeEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}



//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    if ((int)type < 0 || (int)type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if ((int)grade < 0 || (int)grade >= MAX_GRADE)
        return "--";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    if ((int)grade < 0 || (int)grade >= MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}
