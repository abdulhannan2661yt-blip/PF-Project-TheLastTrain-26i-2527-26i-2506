#include "switches.h"
#include "physics.h"
#include "util.h"

bool Lift2Floor(int floor){
    return floor==2||floor==4||floor==5;
}
bool canUseLift1(int fromFloor,int toFloor){
if(fromFloor==1&&toFloor==2){
    return true;
}
if(fromFloor==2&&toFloor==1){
    return true;
}
   return false;
}
bool canUseLift2(int fromFloor,int toFloor,bool lift2Operational,int emergencyTripsLeft)
{
if(!Lift2Floor(fromFloor)||!Lift2Floor(toFloor)){
   return false;
}
    
    
if(fromFloor==toFloor){
   return false;
}
    
if(lift2Operational){
return true;
}
return emergencyTripsLeft>0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount)
{
return hasItem(inventory,inventoryCount,ENT_MASTER_KEY);
}
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& score)
{
if(objectives[OBJ_FUSE_INSTALLED]){
return false;
}
if(!removeItem(inventory,inventoryCount,ENT_FUSE)){
   return false;
}
objectives[OBJ_FUSE_INSTALLED]=true;
applyScoreDelta(score,SCORE_INSTALL_FUSE);

if(hasItem(inventory,inventoryCount,ENT_LIFT_PASS)){
objectives[OBJ_LIFT2_ACTIVE]=true;
}
return true;
}

bool verifyCabinetCode(const char* enteredCode,const bool objectives[NUM_OBJECTIVES]){
if(!objectives[OBJ_CLUE_4]||!objectives[OBJ_CLUE_2]||!objectives[OBJ_CLUE_7]){
return false;
}
return stringEquals(enteredCode,"427");
}
