#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "level.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <cstdio>
#include <cstring>
using namespace std;

static const char* Save_File="out/savegame.txt";
static const char* Summary_File="out/game_summary.txt";
static bool EchoInput=false;

void SetEchoInput (bool enabled) 
{
EchoInput=enabled;
}

static void ChargeCost (int& Energy,int& Time,int DeltaEnergy,int DeltaTime)
{
ApplyResourceDelta(Energy,Time,DeltaEnergy,DeltaTime);
}

static bool FindEntity (const char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOORS][MAX_ENTITIES_PER_ROOM],int Floor,int Room,int EntityCount,char Symbol)
{
for (int i = 0; i < EntityCount; i++)
if(RoomEntities[Floor-1][Room-1][i] == Symbol)
return true;
   
return false;
}
static void RemoveEntity (char RoomEntities[NUM_FLOOR][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int Floor, int Room, int& EntityCount, char Symbol)
{
for (int i = 0; i < EntityCount; i++) 
{
if (RoomEntities[Floor - 1][Room - 1][i] == Symbol)
{
for (int j = i; j < EntityCount - 1; j++)
RoomEntities[Floor - 1][Room - 1][j] = RoomEntities[Floor - 1][Room - 1][j + 1];
RoomEntities[Floor - 1][Room - 1][EntityCount - 1] = ENT_NONE;
EntityCount--;
return;
}
}
}
static bool IsLift2Operational(bool Objectives[NUM_OBJECTIVES],const char Inventory[MAX_INVENTORY_CAPACITY], int InventoryCount)
{
bool Operational = (Objectives[OBJECTIVE_FUSE_INSTALLED]) && (hasItem(Inventory, InventoryCount, ENT_LIFT_PASS));
Objectives[OBJECTIVE_LIFT2_ACTIVE] = Operational;
return Operational;
}

static char SymbolFromToken(const char* Token) 
{
if ((Token[0] != '\0') && (Token[1] == '\0')) 
return Token[0];
if ((stringEquals(Token, "key")) || (stringEquals(Token, "masterkey"))) 
return ENT_MASTER_KEY;
if ((stringEquals(Token, "pack")) || (stringEquals(Token, "energy"))) 
return ENT_ENERGY_PACK;
if (stringEquals(Token, "toolkit"))
return ENT_EMERGENCY_TOOLKIT;
if (stringEquals(Token, "fuse")) 
return ENT_FUSE;
if (stringEquals(Token, "cat")) 
return ENT_CAT;
if ((stringEquals(Token, "pass")) || (stringEquals(Token, "liftpass"))) 
return ENT_LIFT_PASS;
if (stringEquals(Token, "passenger")) 
return ENT_PASSENGER;
if ((stringEquals(Token, "kit")) || (stringEquals(Token_MEDICAL_KIT)));
return ENT_MEDICAL_KIT
if (stringEquals(Token, "card")) 
return ENT_EMERGENCY_CARD;
if (stringEquals(Token, "carrier")) 
return ENT_CAT_CARRIER;
if (stringEquals(Token, "token")) 
return ENT_OBSERVATION_TOKEN;
if ((stringEquals(Token, "trainkey")) || (stringEquals(tok, "cabinet"))) 
return ENT_CABINET_TRAIN_KEY;
return ENT_NONE;
}





// TODO: move the player if the rooms are connected and allowed; take energy/time
bool handleMoveCommand(int TargetFloor,int TargetRoom,int& CurrentFloor,int& CurrentRoom,int& Energy,int& Time,const char HorizontalConnection[NUM_FLOORS][ROOMS_PER_FLOOR - 1],const char Inventory[MAX_INVENTORY_CAPACITY],int InventoryCount,int& EmergencyTripsLeft,bool Lift2_Operational)
{
if ((TargetFloor < 1) || (TargetFloor > NUM_FLOORS) || (TargetRoom < 1) || (TargetRoom > ROOMS_PER_FLOOR)) 
{
cout << "The Room Number that you have entered is invalid."<<endl;
return false;
}
if ((TargetFloor == CurrentFloor) && (TargetRoom == CurrentRoom)) 
{
cout << "You are already in this room"<<endl;
return false;
}
char Type = CONN_NONE;
if (!isDirectlyConnected(CurrentFloor, CurrentRoom, TargetFloor, TargetRoom, HorizontalConnection, Type)) 
{
if (Type == CONN_SOLID_WALL) 
cout << "You can't enter because a solid wall is blocking your way"<<endl;
else 
cout << "Entry Denied because F" << TargetFloor << "-R" << TargetRoom << " is not directly connected."<<endl;
return false;
}
if (!canTraverse(TargetFloor, TargetRoom, Type, Inventory, InventoryCount, EmergencyTripsLeft, Lift2_Operational)) 
{
if (Type == CONN_LOCKED_DOOR)
cout << "You can't open this door because it is locked. You need the Master Key to open it."<<endl;
else 
cout << "Entry denied because lift 2 is not operating at the moment,Install the Fuse and hold the Lift Pass to access it,or use Emergency Access Card trips."<<endl;                          
return false;
}
if ((Type == CONN_LIFT1) && (!canUseLift1(CurrentFloor, TargetFloor)))
return false;
if ((Type == CONN_LIFT2) && (!canUseLift2(CurrentFloor, TargetFloor, Lift2_Operational, EmergencyTripsLeft))) 
return false;
const char* Method= "Door";
int DeltaEnergy = COST_MOVE_ORDINARY_ENERGY, DeltaTime = COST_MOVE_ORDINARY_TIME;
if (Type == CONN_WINDOW) 
{ 
Method = "window"; 
DeltaEnergy = COST_MOVE_WINDOW_ENERGY; 
DeltaTime = COST_MOVE_WINDOW_TIME; 
}
else if (Type == CONN_STAIRS) 
Method = "Stairs";
else if (Type == CONN_LOCKED_DOOR) 
Method = "Unlocked door";
else if ((Type == CONN_LIFT1) || (type == CONN_LIFT2)) 
{
Method = (Type == CONN_LIFT1) ? "Lift 1" : "Lift 2";
DeltaEnergy= COST_MOVE_LIFT_ENERGY; 
DeltaTime = COST_MOVE_LIFT_TIME;
if ((Type == CONN_LIFT2) && (!Lift2_Operational)) 
{
EmergencyTripsLeft--;
cout << "Emergency trips used. (" << EmergencyTripsLeft << " left)."<<endl;
}
}
applyResourceDelta(Energy, Time, DeltaEnergy, DeltaTime);
CurrentFloor = TargetFloor;
CurrentRoom = TargetRoom;
cout << "You travel by " << Method << " to F" << CurrentFloor << "-R" << CurrentRoom << " (" << getRoomName(CurrentFloor, CurrentRoom) << ")."<<endl;
return true;
}

// TODO: search the room, reveal clue digits, take energy/time
bool handleInspectCommand(int CurrentFloor,int CurrentRoom,int& Energy,int& Time,const char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int EntityCount,bool Objectives[NUM_OBJECTIVES],int& Score)
{
ChargeCost(Energy, Time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
renderRoomDetails(CurrentFloor, CurrentRoom, RoomEntities, EntityCount);
for (int i = 0; i < EntityCount; i++) 
{
char Symbol = RoomEntities[CurrentFloor - 1][CurrentRoom - 1][i];
int Index = -1;
if (Symbol == ENTITY_CLUE_4) 
Index = OBJECTIVE_CLUE_4;
else if(Symbol == ENT_CLUE_2)
Index = OBJECTIVE_CLUE_2;
else if (Symbol == ENT_CLUE_7) 
Index = OBJECTIVE_CLUE_7;
if ((Index >= 0) && (!Objectives[Index]))
{
Objectives[Index] = true;
applyScoreDelta(Score, SCORE_CLUE_FOUND);
cout << "  >> Cabinet code digit: " << Symbol << " , has been recorded! (+" << SCORE_CLUE_FOUND << ")"<<endl;
}
}        
return true;
}

// TODO: pick up an item from the room into the inventory, apply bonuses/score
bool handleCollectCommand(char ItemSymbol,int CurrentFloor,int CurrentRoom,int& Energy,int& Time,int& Score,char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& EntityCount,char Inventory[MAX_INVENTORY_CAPACITY],int& InventoryCount,bool Objectives[NUM_OBJECTIVES])
{
if (!findEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount, ItemSymbol))  
{
cout << "This particular Entity is not present in this room"<<endl;
return false;
}
if (ItemSymbol == ENT_ENERGY_PACK) 
{
removeEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount, ItemSymbol);
applyResourceDelta(Energy, Time, BONUS_ENERGY_PACK, 0);
cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy."<<endl;
return true;
}
if (ItemSymbol == ENT_EMERGENCY_TOOLKIT) 
{
removeEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount,itemSymbol);
applyResourceDelta(Energy, Time, BONUS_EMERGENCY_TOOLKIT, 0);
cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy."<<endl;
return true;
}
if (ItemSymbol == ENT_OBSERVATION_TOKEN) 
{
removeEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount, ItemSymbol);
applyResourceDelta(Energy, Time, 0, BONUS_OBSERVATION_TOKEN);
cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time."<<endl;
return true;
}
if ((ItemSymbol == ENT_CLUE_4) || (ItemSymbol == ENT_CLUE_2) || (ItemSymbol == ENT_CLUE_7)) 
{
cout << "Rejected because clue digits are discovered with 'inspect', not collected."<<endl;
return false;
}
if (ItemSymbol == ENT_CONTROL_PANEL) 
{
cout << "Denied because the Control Panel is fixed. Use the Fuse here with this button:'use *'."<<endl;
return false;
}
if (ItemSymbol == ENT_PASSENGER) 
{
cout << "Declined:Please treat the passenger with the Medical Kit ('use %') instead."<<endl;
return false;
}
if ((ItemSymbol == ENT_CAT) && (!hasItem(Inventory, InventoryCount, ENT_CAT_CARRIER))) 
{
cout << "Access is not permitted because the cat will not come without a Cat Carrier."<<endl;
return false;
}
if (ItemSymbol == ENT_CABINET_TRAIN_KEY && Objectives[OBJECTIVE_CABINET_UNLOCKED]) 
{
cout << "Unable to open because the cabinet is locked. Enter the code with 'unlock <code>'."<<endl;
return false;
}
bool GoesToInventory = (ItemSymbol != ENT_CAT);
if ((GoesToInventory) && (InventoryCount >= MAX_INVENTORY_CAPACITY)) 
{
cout << "Can't store more items as inventory is full."<<endl;
return false;
}
chargeCost(Energy, Time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
removeEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount, ItemSymbol);
if (GoesToInventory) 
addItem(Inventory, InventoryCount, ItemSymbol);
switch (ItemSymbol) 
{
case (ENT_MASTER_KEY):
Objectives[OBJECTIVE_MASTER_KEY] = true;
applyScoreDelta(Score, SCORE_KEY_COLLECT);
break;
case (ENT_FUSE):
Objectives[OBJECTIVE_FUSE_COLLECTED] = true;
break;
case (ENT_LIFT_PASS):
Objectives[OBJECTIVE_LIFT_PASS] = true;
applyScoreDelta(Score, SCORE_LIFT_PASS);
break;
case (ENT_CAT_CARRIER):
Objectives[OBJECTIVE_CAT_CARRIER] = true;
break;
case (ENT_CAT):
Objectives[OBJECTIVE_CAT_SECURED] = true;
applyScoreDelta(Score, SCORE_SECURE_CAT);
break;
case (ENT_CABINET_TRAIN_KEY):
Objectives[OBJECTIVE_TRAIN_KEY] = true;
applyScoreDelta(Score, SCORE_TRAIN_KEY);
break;
default:
break;                              
}
if (ItemSymbol == ENT_CAT) 
cout << "The cat is safely secured in the carrier!"<<endl;
else 
cout << "Collected: " << getEntityName(ItemSymbol) <<endl;
return true;
}

// TODO: use an item (fuse at F3-R4, medical kit at F4-R1, train key at F5-R2)
bool handleUseCommand(char ItemSymbol,int CurrentFloor,int CurrentRoom,int& Energy,int& Time,int& Score,char Inventory[MAX_INVENTORY_CAPACITY],int& InventoryCount,bool Objectives[NUM_OBJECTIVES])
{
 if (!hasItem(Inventory, InventoryCount,ItemSymbol)) 
 {
cout << "Error:You don't have this item"<<endl;
return false;
}
if (ItemSymbol == ENT_FUSE) 
{
if ((CurrentFloor != 3) || (CurrentRoom != 4)) 
{
cout << "Invalid: This Fuse goes into the Control Panel in F3-R4."<<endl;
return false;
}
if (!installFuseControlPanel(Inventory, InventoryCount, Objectives, Score)) 
return false;
chargeCost(Energy, Time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "Fuse installed. Lift 2 repaired (you still need the Lift Pass to make Lift 2 run normally)."<<endl;
return true;
}
if (ItemSymbol == ENT_MEDICAL_KIT)
{
if ((CurrentFloor != 4) || (CurrentRoom != 1)) 
{
cout << "Rejected: the injured passenger is in F4-R1."<<<endl;
return false;
}
if (Objectives[OBJECTIVE_PASSENGER_RESCUED]) 
return false;
removeItem(Inventory, InventoryCount, ENT_MEDICAL_KIT);
Objectives[OBJECTIVE_PASSENGER_RESCUED] = true;
applyScoreDelta(Score, SCORE_RESCUE_PASSENGER);
chargeCost(Energy, Time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "Medical Kit has been used. The passenger has been treated and rescued successfully!"<<endl;
return true;
}
if (ItemSymbol == ENT_CABINET_TRAIN_KEY) 
{
if ((CurrentFloor != 5) || (CurrentRoom != 2)) 
{
cout << "Wrong Location: The Train is at the Boarding Platform (F5-R2)."<<endl;
return false;
}
if ((!Objectives[OBJECTIVE_PASSENGER_RESCUED]) || (!Objectives[OBJECTIVE_CAT_SECURED])) 
{
cout << "Error: the train cannot leave without the passenger and the cat."<<endl;
return false;
}
chargeCost(Energy, Time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
Objectives[OBJECTIVE_TRAIN_PREPARED] = true;
Objectives[OBJECTIVE_MISSION_WON] = true;
applyScoreDelta(Score, SCORE_PREPARE_TRAIN);
applyScoreDelta(Score, SCORE_MISSION_VICTORY);
cout << "The key has been successfully inserted in the engine and the train has started. It is fully prepared and completely boarded!"<<endl;;
return true;
}
cout << "Note: This item has no use here (the keys work automatically and the packs are used at pickup)."<<endl;
return false;
}

// TODO: open the cabinet in F5-R1 with code 427
bool handleUnlockCabinetCommand(const char* Code,int CurrentFloor,int CurrentRoom,bool Objectives[NUM_OBJECTIVES],int& Score,char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& EntityCount)
{
if ((CurrentFloor != 5) || (CurrentRoom != 1) ||  (!findEntity(RoomEntities, CurrentFloor, CurrentRoom, EntityCount, ENT_CABINET_TRAIN_KEY))) 
{
cout << "Wrong Floor/Room: The Cabinet is in F5-R1.\n";
return false;
}
if (Objectives[OBJECTIVE_CABINET_UNLOCKED]) 
{
cout << "Invalid: The cabinet has already been opened. Use this buttom: 'collect ^'."<<endl;
return false;
}
if ((!Objectives[OBJECTIVE_CLUE_4]) || (!Objectives[OBJECTIVE_CLUE_2]) || (!Objectives[OBJECTIVE_CLUE_7])) 
{
cout << "You can't open the cabinet because you have not found all three clue digits yet."<<endl;
return false;
}
if (!verifyCabinetCode(Code, Objectives)) 
{
cout << "Error: wrong code".<<endl;
return false;
}
Objectives[OBJECTIVE_CABINET_UNLOCKED] = true;
applyScoreDelta(Score, SCORE_CABINET_UNLOCK);
cout << "Click! The cabinet is open! The Train Key is inside, use this button to collect it: ('collect ^')."<<endl;
return true;
}

// TODO: return true if the game is over (energy or time is 0, or the mission is won)
bool checkEndConditions(int Energy,int Time,const bool Objectives[NUM_OBJECTIVES])
{
if ((Objectives[OBJECTIVE_MISSION_WON]) || (Objectives[OBJ_MISSION_FAILED])) 
return true;
return (Energy <= 0) || (Time <= 0);
}
static void PrintHelp() 
{
cout << "Commands:"<<endl;
cout<< "  move <floor> <room>   or  move F3-R1     travel to an adjacent room"<<endl;
cout<< "  inspect                                  search the room (finds clue digits)"<<endl;
cout<< "  collect <symbol|name>                    pick up an item (e.g. collect <  /  collect key)"<<endl;
cout<< "  use <symbol|name>                        use an item (* fuse, % medical kit, ^ train key)"<<endl;
cout<< "  unlock <code>                            enter the cabinet code (F5-R1)"<<endl;
cout<< "  status | map | objectives | help"<<endl;
cout<< "  save | load                              write / read out/savegame.txt"<<endl;
cout<< "  quit                                     end the session"<<endl;
}
static void FinishSession(int PlayerFloor, int PlayerRoom, int Energy, int Time, int Score,const char Inventory[MAX_INVENTORY_CAPACITY], int InventoryCount,bool Objectives[NUM_OBJECTIVES], int EmergencyTripsLeft,const char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int EntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
 bool Victory = Objectives[OBJECTIVE_MISSION_WON];
if (!Victory && (Energy <= 0 || Time <= 0)) 
Objectives[OBJECTIVE_MISSION_FAILED] = true;
if (Victory) 
cout << " MISSION COMPLETE - VICTORY! "<<endl;
else if 
(Objectives[OBJECTIVE_MISSION_FAILED]) 
{
cout << "MISSION FAILED - " << (Energy <= 0 ? "Energy" : "Time") << " ran out."<< endl;
} 
else 
cout << "Session ended."<<endl;
WriteGameSummaryReport(Summary_File, Score, Energy, Time, Objectives, Victory);
bool Saved = saveGameStateToFile(Save_File, PlayerFloor, PlayerRoom, Energy, Time, Score,Inventory, InventoryCount, Objectives, EmergencyTripsLeft,RoomEntities,EntityCounts);
cout << "Final score: " << Score << " / 520"<<endl;
cout << "Report written to: " << Summary_File << (Saved ? " and state saved to " : " (SAVE FAILED: ")<< Save_File << (Saved ? "" : ")") <<endl;
}
static bool ChooseStartingRoom(int& PlayerFloor, int& PlayerRoom,const char HorizontalConnction[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
char Line[MAX_LINE_LEN];
while (true) 
{
cout << "Choose your starting room (e.g. 1 1 or F1-R1): "<<endl;
if (!cin.getline(Line, MAX_LINE_LEN)) 
{ 
cout << endl; 
return false; 
}
if (EchoInput) 
cout << Line;
cout << endl;
char* Tokens[4];
int n =Tokenize_Line(Line, Tokens, 4);
int F = 0, R = 0;
bool Parsed = (((n == 1) && (parseRoomToken(Tokens[0], F, R))) ||((n == 2 && parseIntToken(Tokens[0], F)) && (parseIntToken(Tokens[1], R)));
if ((Parsed) && (validateStartingRoom(F, R, HorizontalConnection))) 
{
PlayerFloor = F;
PlayerRoom = R;
return true;
}
cout << "Invalid starting room: Floors 1-5, rooms 1-4."<<endl;
}
}
static void Audit(const char* Text, int Energy, int Time, int Score) 
{
LogAuditEntry(Text, Energy, Time, Score);
}
void runSimulation(int& PlayerFloor, int& PlayerRoom,int& Energy, int& Time, int& Score,char Inventory[MAX_INVENTORY_CAPACITY], int& InventoryCount,bool Objectives[NUM_OBJECTIVES], int& EmergencyTripsLeft,char HorizontalConnection[NUM_FLOORS][ROOMS_PER_FLOOR - 1],char RoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int EntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
bool Lift2_Operational = IsLift2Operational(Objectives, Inventory, InventoryCount);
PrintHelp();
if (PlayerFloor == 0) 
{
cout << "Map check: " << countReachableRooms(1, 1, HorizontalConnection, true, true) << "/" << TOTAL_ROOMS << " rooms reachable with all gates open."<<endl;
if (!ChooseStartingRoom(PlayerFloor, PlayerRoom, HorizontalConnection)) 
{
FinishSession(1, 1, Energy, Time, Score, Inventory, InventoryCount, Objectives, EmergencyTripsLeft, RoomEntities, EntityCounts);
return;
}
char Text[AUDIT_LINE_LEN];
snprintf(Text, sizeof(Text), "START F%d-R%d", PlayerFloor, PlayerRoom);
Audit(Text, Energy, Time, Score);
}
char Line[MAX_LINE_LEN];
while (!checkEndConditions(Energy, Time, Objectives)) 
{
renderDashboard(PlayerFloor, PlayerRoom, Energy, Time, Score, Inventory, InventoryCount, EmergencyTripsLeft);
cout << "> "<<endl;
if (!cin.getline(Line, MAX_LINE_LEN)) 
{ 
cout << "End of input"<<endl; 
break; 
}
if (EchoInput) 
cout << Line;
cout << endl;
char* Tokens[8];
int n = Tokenize_Line(Line, Tokens, 8);
if (n == 0) 
continue;
char Text[AUDIT_LINE_LEN];
int& RoomCount = EntityCounts[PlayerFloor - 1][layerRoom - 1];
if (stringEquals(Tokens[0], "quit")) || (stringEquals(Tokens[0], "exit")) 
{
break;
} 
else if (stringEquals(Tokens[0], "help")) 
{
PrintHelp();
} 
else if (stringEquals(Tokens[0], "status")) 
{
renderRoomDetails(PlayerFloor, PlayerRoom, RoomEntities, RoomCount);
} 
else if (stringEquals(Tokens[0], "map")) 
{
renderAsciiBuilding(PlayerFloor, PlayerRoom);
} 
else if (stringEquals(Tokens[0], "objectives")) 
{
renderObjectivesChecklist(Objectives);
} 
else if (stringEquals(Tokens[0], "save")) 
{
bool Ok = saveGameStateToFile(Save_File, PlayerFloor, PlayerRoom, Energy, Time, Score, Inventory, InventoryCount, Objectives, EmergencyTripsLeft, RoomEntities, EntityCounts);
cout << (Ok ? "Game saved to " : "Save FAILED: ") << Save_File << endl;
if (Ok) 
Audit("SAVE", Energy, Time, Score);
} 
else if (stringEquals(Tokens[0], "load"))
{
bool Ok = loadGameStateFromFile(Save_File, PlayerFloor, PlayerRoom, Energy, Time, Score, Inventory, InventoryCount, Objectives, EmergencyTripsLeft, RoomEntities, EntityCounts);
cout << (Ok ? "Game loaded from " : "Load FAILED: ") << Save_File << endl;
if (Ok)
{
Lift2_Operational = IsLift2Operational(Objectives, Inventory, InventoryCount);
Audit("LOAD", Energy, Time, Score);
}
} 
else if (stringEquals(Tokens[0], "move"))
{
int floor = 0, room = 0;
bool Parsed = (n == 2 )&& (parseRoomToken(tokens[1], f, r)) || (n == 3 && parseIntToken(tokens[1], f)) && (parseIntToken(tokens[2], r));
if (!Parsed) 
{
cout << "Usage: move <floor> <room>  or  move F3-R1"<<endl;
continue;
}
int FromFloor = PlayerFloor, FromRoom = PlayerRoom;
if (handleMoveCommand(F, R, PlayerFloor, PlayerRoom, Energy, Time, HorizontalConnection, Inventory, InventoryCount, EmergencyTripsLeft, Lift2_Operational)) 
{
snprintf(Text, sizeof(Text), "MOVE F%d-R%d -> F%d-R%d", FromFloor, FromFloor, PlayerFloor, PlayerRoom);
Audit(Text, Energy, Time, Score);
}
} 
else if (stringEquals(Tokens[0], "inspect")) 
{
handleInspectCommand(PlayerFloor, PlayerRoom, Energy, Time, RoomEntities, RoomCount, Objectives, Score);
snprintf(Text, sizeof(Text), "INSPECT F%d-R%d", PlayerFloor, PlayerRoom);
Audit(Text, Energy, Time, Score);
} 
else if ((stringEquals(Tokens[0], "collect")) && (n == 2)) 
{
char Symbol = symbolFromToken(Tokens[1]);
if (handleCollectCommand(Symbol, PlayerFloor, PlayerRoom, Energy, Time, Score, RoomEntities, RoomCount, Inventory, InventoryCount, Objectives)) 
{
if (Symbol == ENT_EMERGENCY_CARD) 
EmergencyTripsLeft = EMERGENCY_TRIPS_GRANTED;
Lift2_Operational =IsLift2Operational(Objectives, Inventory, InventoryCount);
snprintf(Text, sizeof(Text), "COLLECT %s", getEntityName(Symbol));
Audit(Text, Energy, Time, Score);
}
} 
else if ((stringEquals(Tokens[0], "use")) && (n == 2)) 
{
char Symbol = symbolFromToken(Tokens[1]);
if (handleUseCommand(Symbol, PlayerFloor, PlayerRoom, Energy, Time, Score, Inventory, InventoryCount, Objectives)) 
{
Lift2_Operational = IsLift2Operational(Objectives, Inventory, InventoryCount);
snprintf(Text, sizeof(Text), "USE %s", getEntityName(Symbol));
Audit(Text, Energy, Time, Score);
}
} 
else if ((stringEquals(Tokens[0], "unlock")) && (n == 2))
{
if (handleUnlockCabinetCommand(Tokens[1], PlayerFloor, PlayerRoom, Objectives, Score, RoomEntities, RoomCount)) 
{
chargeCost(Energy, Time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);   
Audit("UNLOCK CABINET (427)", Energy, Time, Score);
}
} 
else 
{
cout << "Unknown command. Type 'help' if you are having trouble."<<endl;
}
}
FinishSession(PlayerFloor, PlayerRoom, Energy, Time, Score, Inventory, InventoryCount, Objectives, EmergencyTripsLeft, RoomEntities, EntityCounts);



















