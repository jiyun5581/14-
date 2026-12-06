//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum smmNode {
    smmNode_lecture = 0,
    smmNode_restaurant,
    smmNode_laboratory,
    smmNode_home,
    smmNode_experiment,
    smmNode_foodChance,
    smmNode_festival
} smmNode_e;

/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    smmGrade_Ap = 0,
    smmGrade_A0,
    smmGrade_Am,
    smmGrade_Bp,
    smmGrade_B0,
    smmGrade_Bm,
    smmGrade_Cp,
    smmGrade_C0,
    smmGrade_Cm,
    smmGrade_none           // not a grade object
} smmGrade_e;

/* object kind : node, food card, festival card and grade share ONE structure */
typedef enum smmObjType {
    smmObjType_board = 0,
    smmObjType_food,
    smmObjType_fest,
    smmObjType_grade
} smmObjType_e;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char*        smmObj_getObjectName(void* obj);
smmObjType_e smmObj_getObjectType(void* obj);
int          smmObj_getNodeType(void* obj);
int          smmObj_getNodeCredit(void* obj);
int          smmObj_getNodeEnergy(void* obj);
smmGrade_e   smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradePoint(smmGrade_e grade);


#endif /* smm_object_h */
