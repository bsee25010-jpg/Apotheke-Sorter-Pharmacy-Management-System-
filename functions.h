#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <string>
#include <iomanip>

using namespace std;

extern int    g_staffIdCounter;
extern int    g_totalStaffCount;
extern double g_totalBudgetSpent;
extern int    g_poCounter;

enum Role     { PHARMACIST, TECHNICIAN, CASHIER, LAB_ASSISTANT, MANAGER };
enum Shift    { MORNING, EVENING, NIGHT };
enum Dept     { FRONT_DESK, LAB, INVENTORY, DISPENSARY };
enum Mobility { FLOATING, FIXED };

struct ShiftAssignment {
    int    staffId;
    Shift  shift;
    Dept   dept;
    string date;
};

class Staff {
public:
    int        id;
    string     name;
    Role       role;
    string     certification;
    Mobility   mobility;
    int        currentBranchId;

    ShiftAssignment* assignments;
    int              assignmentCount;
    int              assignmentCapacity;

    Staff(string nm, Role r, string cert, Mobility mob = FLOATING);
    ~Staff();

    void   addAssignment(ShiftAssignment sa);
    bool   hasConflict(Shift s, string date) const;
    void   printInfo()       const;
    string roleToStr()       const;
    string mobilityToStr()   const;
};

class Branch {
public:
    int         branchId;
    string      location;
    int         staffRequirement;
    vector<int> assignedStaffIds;

    Branch(int id, string loc, int req);

    void addStaff(int staffId);
    void removeStaff(int staffId);
    int  currentCount()   const;
    bool isUnderstaffed() const;
    bool isOverstaffed()  const;
    void printStatus()    const;
};

struct TransferLog {
    int    staffId;
    string staffName;
    int    fromBranchId;
    int    toBranchId;
    string timestamp;
};

extern vector<Staff*>       g_allStaff;
extern vector<Branch*>      g_allBranches;
extern vector<TransferLog>  g_transferLogs;

void    addStaff();
void    viewAllStaff();
Staff*  findStaffById(int id);
void    assignShift();
void    viewShiftsByDate();
void    addBranch();
void    viewBranches();
Branch* findBranchById(int id);
void    allocateStaffToBranches();
void    printStaffingHealthReport();
void    printTransferLog();
int     countFloatingStaff(int idx);
void    printStaffRecursive(int idx);
void    saveStaffToFile();
void    loadStaffFromFile();
void    saveBranchesToFile();
void    loadBranchesFromFile();
void    saveTransferLog();
void    staffMenu();
void    freeStaffMemory();

class Medication {
public:
    int    id;
    string name;
    string sku;
    string supplier;
    double costPerUnit;
    int    stockLevel;
    int    reorderThreshold;
    int    reorderQty;

    Medication(int medId, string nm, string medSku, string sup,
               double cost, int stock, int threshold, int reorderAmt);

    bool needsReorder() const;
    void printInfo()    const;
};

struct PurchaseOrder {
    int    poId;
    int    medicationId;
    string medicationName;
    string supplier;
    int    quantityOrdered;
    double totalCost;
    string date;
    bool   fulfilled;
};

extern vector<Medication*>   g_medications;
extern vector<PurchaseOrder> g_purchaseOrders;

void        addMedication();
void        viewMedications();
void        updateStock();
Medication* findMedicationById(int id);
void        generatePurchaseOrders();
void        viewPurchaseOrders();
void        fulfillPurchaseOrder();
void        printBudgetSummary();
double      recursiveTotalCost(int idx);
void        saveMedicationsToFile();
void        loadMedicationsFromFile();
void        savePurchaseOrdersToFile();
void        loadPurchaseOrdersFromFile();
void        procurementMenu();
void        freeMedicationMemory();

struct ClockEntry {
    int    staffId;
    string date;
    string clockIn;
    string clockOut;
    double hoursWorked;
};

extern map<int, vector<ClockEntry>> g_timesheetLog;

void   clockIn();
void   clockOut();
bool   isCurrentlyClockedIn(int staffId, string date);
void   viewWeeklyHours();
void   viewMonthlyHours();
void   viewStaffTimesheet(int staffId);
double computeHours(string clockIn, string clockOut);
double recursiveTotalHours(int staffId, int idx);
void   printHoursSummary(int* staffIds, int n);
void   saveTimesheetToFile();
void   loadTimesheetFromFile();
void   timesheetMenu();

#endif
