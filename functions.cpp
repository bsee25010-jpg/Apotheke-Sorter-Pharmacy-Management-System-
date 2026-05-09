#include "functions.h"

int    g_staffIdCounter  = 2000;
int    g_totalStaffCount = 0;
double g_totalBudgetSpent = 0.0;
int    g_poCounter       = 5000;

vector<Staff*>               g_allStaff;
vector<Branch*>              g_allBranches;
vector<TransferLog>          g_transferLogs;
vector<Medication*>          g_medications;
vector<PurchaseOrder>        g_purchaseOrders;
map<int, vector<ClockEntry>> g_timesheetLog;


Staff::Staff(string nm, Role r, string cert, Mobility mob)
    : name(nm), role(r), certification(cert), mobility(mob),
      currentBranchId(-1) {

    id = g_staffIdCounter++;
    g_totalStaffCount++;

    assignmentCapacity = 10;
    assignmentCount    = 0;
    assignments        = new ShiftAssignment[assignmentCapacity];
}

Staff::~Staff() {
    delete[] assignments;
}

void Staff::addAssignment(ShiftAssignment sa) {
    if (assignmentCount == assignmentCapacity) {
        assignmentCapacity *= 2;
        ShiftAssignment* newArr = new ShiftAssignment[assignmentCapacity];
        for (int i = 0; i < assignmentCount; i++)
            newArr[i] = assignments[i];
        delete[] assignments;
        assignments = newArr;
    }
    assignments[assignmentCount++] = sa;
}

bool Staff::hasConflict(Shift s, string date) const {
    for (int i = 0; i < assignmentCount; i++)
        if (assignments[i].shift == s && assignments[i].date == date)
            return true;
    return false;
}

string Staff::roleToStr() const {
    string roles[] = {"Pharmacist","Technician","Cashier","Lab Assistant","Manager"};
    return roles[(int)role];
}

string Staff::mobilityToStr() const {
    return (mobility == FLOATING) ? "Floating" : "Fixed";
}

void Staff::printInfo() const {
    cout << left
         << setw(6)  << id
         << setw(20) << name
         << setw(16) << roleToStr()
         << setw(10) << mobilityToStr()
         << assignmentCount << " assignments\n";
}

Branch::Branch(int id, string loc, int req)
    : branchId(id), location(loc), staffRequirement(req) {}

void Branch::addStaff(int staffId)    { assignedStaffIds.push_back(staffId); }

void Branch::removeStaff(int staffId) {
    for (auto it = assignedStaffIds.begin(); it != assignedStaffIds.end(); ++it) {
        if (*it == staffId) { assignedStaffIds.erase(it); return; }
    }
}

int  Branch::currentCount()   const { return (int)assignedStaffIds.size(); }
bool Branch::isUnderstaffed() const { return currentCount() < staffRequirement; }
bool Branch::isOverstaffed()  const { return currentCount() > staffRequirement; }

void Branch::printStatus() const {
    string health = isUnderstaffed() ? "UNDER" : (isOverstaffed() ? "OVER" : "OK");
    cout << left
         << setw(5)  << branchId
         << setw(20) << location
         << setw(10) << staffRequirement
         << setw(10) << currentCount()
         << "[" << health << "]\n";
}

void addStaff() {
    string name, cert;
    int    roleChoice, mobChoice;

    cin.ignore();
    cout << "Enter staff name: ";        getline(cin, name);
    cout << "Enter certification: ";     getline(cin, cert);
    cout << "Role (0=Pharmacist, 1=Technician, 2=Cashier, 3=Lab Assistant, 4=Manager): ";
    cin >> roleChoice;
    cout << "Mobility (0=Floating, 1=Fixed): ";
    cin >> mobChoice;

    Staff* s = new Staff(name, (Role)roleChoice, cert, (Mobility)mobChoice);
    g_allStaff.push_back(s);

    cout << "Staff added! ID = " << s->id << "\n";
    saveStaffToFile();
}

void viewAllStaff() {
    if (g_allStaff.empty()) { cout << "No staff found.\n"; return; }

    cout << "\n" << left
         << setw(6)  << "ID"
         << setw(20) << "Name"
         << setw(16) << "Role"
         << setw(10) << "Mobility"
         << "Assignments\n";
    cout << string(65, '-') << "\n";

    printStaffRecursive(0);

    cout << "\nTotal staff: " << g_totalStaffCount << "\n";
}

void printStaffRecursive(int idx) {
    if (idx >= (int)g_allStaff.size()) return;
    g_allStaff[idx]->printInfo();
    printStaffRecursive(idx + 1);
}

int countFloatingStaff(int idx) {
    if (idx >= (int)g_allStaff.size()) return 0;
    int here = (g_allStaff[idx]->mobility == FLOATING) ? 1 : 0;
    return here + countFloatingStaff(idx + 1);
}

Staff* findStaffById(int id) {
    for (auto s : g_allStaff)
        if (s->id == id) return s;
    return nullptr;
}

void assignShift() {
    int    staffId, shiftChoice, deptChoice;
    string date;

    cout << "Enter Staff ID: ";  cin >> staffId;
    Staff* s = findStaffById(staffId);
    if (!s) { cout << "Staff not found.\n"; return; }

    cout << "Date (YYYY-MM-DD): ";                                           cin >> date;
    cout << "Shift (0=Morning, 1=Evening, 2=Night): ";                       cin >> shiftChoice;
    cout << "Department (0=Front Desk, 1=Lab, 2=Inventory, 3=Dispensary): "; cin >> deptChoice;

    Shift sh = (Shift)shiftChoice;

    if (s->hasConflict(sh, date)) {
        cout << "CONFLICT: " << s->name
             << " already has a shift on " << date << " at that time!\n";
        return;
    }

    ShiftAssignment sa;
    sa.staffId = staffId;
    sa.shift   = sh;
    sa.dept    = (Dept)deptChoice;
    sa.date    = date;
    s->addAssignment(sa);

    string shiftNames[] = {"Morning","Evening","Night"};
    string deptNames[]  = {"Front Desk","Lab","Inventory","Dispensary"};
    cout << "Assigned " << s->name << " to " << deptNames[deptChoice]
         << " on " << date << " (" << shiftNames[shiftChoice] << " shift).\n";
}

void viewShiftsByDate() {
    string date;
    cout << "Enter date (YYYY-MM-DD): "; cin >> date;

    string shiftNames[] = {"Morning","Evening","Night"};
    string deptNames[]  = {"Front Desk","Lab","Inventory","Dispensary"};
    bool   found = false;

    cout << "\nShifts on " << date << ":\n" << string(60, '-') << "\n";
    for (auto s : g_allStaff) {
        for (int i = 0; i < s->assignmentCount; i++) {
            if (s->assignments[i].date == date) {
                cout << s->name << " | "
                     << shiftNames[(int)s->assignments[i].shift] << " | "
                     << deptNames[(int)s->assignments[i].dept]   << "\n";
                found = true;
            }
        }
    }
    if (!found) cout << "No shifts scheduled for this date.\n";
}

void addBranch() {
    string loc;
    int    req;
    int    branchId = (int)g_allBranches.size() + 1;

    cin.ignore();
    cout << "Enter branch location: ";                   getline(cin, loc);
    cout << "Staff requirement (headcount per shift): "; cin >> req;

    Branch* b = new Branch(branchId, loc, req);
    g_allBranches.push_back(b);
    cout << "Branch added! ID = " << branchId << "\n";
    saveBranchesToFile();
}

void viewBranches() {
    if (g_allBranches.empty()) { cout << "No branches found.\n"; return; }

    cout << "\n" << left
         << setw(5)  << "ID"
         << setw(20) << "Location"
         << setw(10) << "Required"
         << setw(10) << "Current"
         << "Health\n";
    cout << string(55, '-') << "\n";
    for (auto b : g_allBranches) b->printStatus();
}

Branch* findBranchById(int id) {
    for (auto b : g_allBranches)
        if (b->branchId == id) return b;
    return nullptr;
}

void allocateStaffToBranches() {
    if (g_allBranches.empty()) { cout << "No branches defined.\n"; return; }

    int* underIdx  = new int[g_allBranches.size()];
    int* overIdx   = new int[g_allBranches.size()];
    int  underCount = 0, overCount = 0;

    for (int i = 0; i < (int)g_allBranches.size(); i++) {
        if (g_allBranches[i]->isUnderstaffed()) underIdx[underCount++] = i;
        if (g_allBranches[i]->isOverstaffed())  overIdx[overCount++]  = i;
    }

    if (underCount == 0) {
        cout << "All branches are adequately staffed. No reallocation needed.\n";
        delete[] underIdx;
        delete[] overIdx;
        return;
    }

    int transfersMade = 0;

    for (int o = 0; o < overCount && underCount > 0; o++) {
        Branch* fromBranch = g_allBranches[overIdx[o]];

        int* floatingHere  = new int[fromBranch->assignedStaffIds.size()];
        int  floatingCount = 0;

        for (int sid : fromBranch->assignedStaffIds) {
            Staff* st = findStaffById(sid);
            if (st && st->mobility == FLOATING)
                floatingHere[floatingCount++] = sid;
        }

        for (int f = 0; f < floatingCount && underCount > 0; f++) {
            Branch* toBranch = g_allBranches[underIdx[underCount - 1]];
            int     sid      = floatingHere[f];
            Staff*  stf      = findStaffById(sid);

            fromBranch->removeStaff(sid);
            toBranch->addStaff(sid);
            stf->currentBranchId = toBranch->branchId;

            TransferLog tl;
            tl.staffId      = sid;
            tl.staffName    = stf->name;
            tl.fromBranchId = fromBranch->branchId;
            tl.toBranchId   = toBranch->branchId;
            tl.timestamp    = "2025-05-09";
            g_transferLogs.push_back(tl);

            cout << "[TRANSFER] " << stf->name
                 << " moved from Branch " << fromBranch->branchId
                 << " (" << fromBranch->location << ")"
                 << " -> Branch " << toBranch->branchId
                 << " (" << toBranch->location << ")\n";

            transfersMade++;
            if (!toBranch->isUnderstaffed()) underCount--;
        }

        delete[] floatingHere;
    }

    cout << "\n" << transfersMade << " transfer(s) completed.\n";
    saveTransferLog();

    delete[] underIdx;
    delete[] overIdx;
}

void printStaffingHealthReport() {
    cout << "\n========= STAFFING HEALTH REPORT =========\n";
    viewBranches();
    int floating = countFloatingStaff(0);
    cout << "\nFloating staff available system-wide: " << floating << "\n";
    cout << "Total transfers logged: " << g_transferLogs.size() << "\n";
    cout << "===========================================\n";
}

void printTransferLog() {
    if (g_transferLogs.empty()) { cout << "No transfers logged.\n"; return; }
    cout << "\n--- Transfer Log ---\n";
    for (auto& tl : g_transferLogs) {
        cout << tl.timestamp
             << " | Staff " << tl.staffId << " (" << tl.staffName << ")"
             << " | Branch " << tl.fromBranchId
             << " -> Branch " << tl.toBranchId << "\n";
    }
}

void saveStaffToFile() {
    ofstream f("staff_data.csv");
    f << "id,name,role,certification,mobility,branchId\n";
    for (auto s : g_allStaff)
        f << s->id << "," << s->name << "," << (int)s->role << ","
          << s->certification << "," << (int)s->mobility << ","
          << s->currentBranchId << "\n";
    f.close();
}

void loadStaffFromFile() {
    ifstream f("staff_data.csv");
    if (!f) return;
    string line;
    getline(f, line);
    while (getline(f, line)) {
        vector<string> t;
        string tok;
        for (char c : line) {
            if (c == ',') { t.push_back(tok); tok = ""; } else tok += c;
        }
        t.push_back(tok);
        if (t.size() < 6) continue;

        int    id       = stoi(t[0]);
        string name     = t[1];
        int    roleInt  = stoi(t[2]);
        string cert     = t[3];
        int    mobInt   = stoi(t[4]);
        int    branchId = stoi(t[5]);

        Staff* s = new Staff(name, (Role)roleInt, cert, (Mobility)mobInt);
        s->id              = id;
        s->currentBranchId = branchId;
        g_allStaff.push_back(s);
        if (id >= g_staffIdCounter) g_staffIdCounter = id + 1;
    }
    f.close();
}

void saveBranchesToFile() {
    ofstream f("branches_data.csv");
    f << "branchId,location,requirement,staffIds\n";
    for (auto b : g_allBranches) {
        f << b->branchId << "," << b->location << "," << b->staffRequirement << ",";
        for (int i = 0; i < (int)b->assignedStaffIds.size(); i++) {
            f << b->assignedStaffIds[i];
            if (i + 1 < (int)b->assignedStaffIds.size()) f << ";";
        }
        f << "\n";
    }
    f.close();
}

void loadBranchesFromFile() {
    ifstream f("branches_data.csv");
    if (!f) return;
    string line;
    getline(f, line);
    while (getline(f, line)) {
        vector<string> t;
        string tok;
        for (char c : line) {
            if (c == ',') { t.push_back(tok); tok = ""; } else tok += c;
        }
        t.push_back(tok);
        if (t.size() < 4) continue;

        Branch* b = new Branch(stoi(t[0]), t[1], stoi(t[2]));
        if (!t[3].empty()) {
            string stok;
            for (char c : t[3]) {
                if (c == ';') { if (!stok.empty()) b->addStaff(stoi(stok)); stok = ""; }
                else stok += c;
            }
            if (!stok.empty()) b->addStaff(stoi(stok));
        }
        g_allBranches.push_back(b);
    }
    f.close();
}

void saveTransferLog() {
    ofstream f("transfer_log.csv", ios::app);
    for (auto& tl : g_transferLogs)
        f << tl.timestamp << "," << tl.staffId << ","
          << tl.staffName << "," << tl.fromBranchId << ","
          << tl.toBranchId << "\n";
    f.close();
}

void staffMenu() {
    int choice;
    do {
        cout << "\n===== Staff Management =====\n"
             << "1. Add Staff\n"
             << "2. View All Staff\n"
             << "3. Assign Shift\n"
             << "4. View Shifts by Date\n"
             << "5. Add Branch\n"
             << "6. View Branches\n"
             << "7. Auto-Allocate Staff to Branches\n"
             << "8. Staffing Health Report\n"
             << "9. View Transfer Log\n"
             << "0. Back\n"
             << "Choice: ";
        cin >> choice;
        switch (choice) {
            case 1: addStaff();                  break;
            case 2: viewAllStaff();              break;
            case 3: assignShift();               break;
            case 4: viewShiftsByDate();          break;
            case 5: addBranch();                 break;
            case 6: viewBranches();              break;
            case 7: allocateStaffToBranches();   break;
            case 8: printStaffingHealthReport(); break;
            case 9: printTransferLog();          break;
        }
    } while (choice != 0);
}

void freeStaffMemory() {
    for (auto s : g_allStaff)    delete s;
    for (auto b : g_allBranches) delete b;
    g_allStaff.clear();
    g_allBranches.clear();
}


Medication::Medication(int medId, string nm, string medSku, string sup,
                       double cost, int stock, int threshold, int reorderAmt)
    : id(medId), name(nm), sku(medSku), supplier(sup),
      costPerUnit(cost), stockLevel(stock),
      reorderThreshold(threshold), reorderQty(reorderAmt) {}

bool Medication::needsReorder() const { return stockLevel < reorderThreshold; }

void Medication::printInfo() const {
    cout << left
         << setw(5)  << id
         << setw(22) << name
         << setw(12) << sku
         << setw(18) << supplier
         << "Cost: " << setw(10) << costPerUnit
         << "Stock: " << setw(6) << stockLevel
         << "Threshold: " << reorderThreshold;
    if (needsReorder()) cout << "  [REORDER NEEDED]";
    cout << "\n";
}

void addMedication() {
    string nm, sku, sup;
    double cost;
    int    stock, threshold, reorderQty;
    int    newId = (int)g_medications.size() + 100;

    cin.ignore();
    cout << "Medication name: ";     getline(cin, nm);
    cout << "SKU: ";                 getline(cin, sku);
    cout << "Supplier: ";            getline(cin, sup);
    cout << "Cost per unit (PKR): "; cin >> cost;
    cout << "Current stock: ";       cin >> stock;
    cout << "Reorder threshold: ";   cin >> threshold;
    cout << "Reorder quantity: ";    cin >> reorderQty;

    Medication* m = new Medication(newId, nm, sku, sup, cost, stock, threshold, reorderQty);
    g_medications.push_back(m);
    cout << "Medication added! ID = " << newId << "\n";
    saveMedicationsToFile();
}

void viewMedications() {
    if (g_medications.empty()) { cout << "No medications in system.\n"; return; }

    cout << "\n" << left
         << setw(5)  << "ID"
         << setw(22) << "Name"
         << setw(12) << "SKU"
         << setw(18) << "Supplier"
         << setw(16) << "Cost/Unit"
         << setw(10) << "Stock"
         << "Threshold\n"
         << string(95, '-') << "\n";
    for (auto m : g_medications) m->printInfo();
}

void updateStock() {
    int id, units;
    cout << "Enter Medication ID: "; cin >> id;
    Medication* m = findMedicationById(id);
    if (!m) { cout << "Medication not found.\n"; return; }
    cout << "Current stock: " << m->stockLevel << "\n";
    cout << "Add to stock (units received): "; cin >> units;
    m->stockLevel += units;
    cout << "Updated stock: " << m->stockLevel << "\n";
    saveMedicationsToFile();
}

Medication* findMedicationById(int id) {
    for (auto m : g_medications)
        if (m->id == id) return m;
    return nullptr;
}

void generatePurchaseOrders() {
    if (g_medications.empty()) { cout << "No medications to check.\n"; return; }

    int generated = 0;
    for (auto m : g_medications) {
        if (!m->needsReorder()) continue;

        bool alreadyOpen = false;
        for (auto& po : g_purchaseOrders)
            if (po.medicationId == m->id && !po.fulfilled) { alreadyOpen = true; break; }
        if (alreadyOpen) continue;

        PurchaseOrder po;
        po.poId            = g_poCounter++;
        po.medicationId    = m->id;
        po.medicationName  = m->name;
        po.supplier        = m->supplier;
        po.quantityOrdered = m->reorderQty;
        po.totalCost       = m->costPerUnit * m->reorderQty;
        po.date            = "2025-05-09";
        po.fulfilled       = false;
        g_purchaseOrders.push_back(po);

        cout << "[PO CREATED] PO#" << po.poId
             << " | " << po.medicationName
             << " | Qty: " << po.quantityOrdered
             << " | Total: PKR " << po.totalCost
             << " | Supplier: " << po.supplier << "\n";
        generated++;
    }

    cout << (generated == 0 ? "No reorder needed at this time.\n"
                            : to_string(generated) + " purchase order(s) generated.\n");
    savePurchaseOrdersToFile();
}

void viewPurchaseOrders() {
    if (g_purchaseOrders.empty()) { cout << "No purchase orders.\n"; return; }

    cout << "\n" << left
         << setw(8)  << "PO ID"
         << setw(22) << "Medication"
         << setw(18) << "Supplier"
         << setw(8)  << "Qty"
         << setw(14) << "Total Cost"
         << "Status\n"
         << string(80, '-') << "\n";
    for (auto& po : g_purchaseOrders)
        cout << left
             << setw(8)  << po.poId
             << setw(22) << po.medicationName
             << setw(18) << po.supplier
             << setw(8)  << po.quantityOrdered
             << setw(14) << po.totalCost
             << (po.fulfilled ? "Fulfilled" : "PENDING") << "\n";

    double total = recursiveTotalCost(0);
    cout << "\nTotal value of all POs: PKR " << fixed << setprecision(2) << total << "\n";
}

void fulfillPurchaseOrder() {
    int poId;
    cout << "Enter PO ID to mark fulfilled: "; cin >> poId;

    for (auto& po : g_purchaseOrders) {
        if (po.poId != poId) continue;
        if (po.fulfilled) { cout << "Already fulfilled.\n"; return; }

        Medication* m = findMedicationById(po.medicationId);
        if (m) {
            m->stockLevel += po.quantityOrdered;
            cout << m->name << " stock updated to " << m->stockLevel << "\n";
        }

        po.fulfilled        = true;
        g_totalBudgetSpent += po.totalCost;

        cout << "PO#" << poId << " fulfilled. PKR "
             << po.totalCost << " charged to budget.\n";
        saveMedicationsToFile();
        savePurchaseOrdersToFile();
        return;
    }
    cout << "PO not found.\n";
}

void printBudgetSummary() {
    cout << "\n====== Budget Summary ======\n";
    cout << "Total spent on procurement: PKR "
         << fixed << setprecision(2) << g_totalBudgetSpent << "\n";

    int n = (int)g_purchaseOrders.size();
    if (n == 0) { cout << "No orders placed.\n"; return; }

    double* costs     = new double[n];
    int     pending   = 0;
    int     fulfilled = 0;

    for (int i = 0; i < n; i++) {
        costs[i] = g_purchaseOrders[i].totalCost;
        if (g_purchaseOrders[i].fulfilled) fulfilled++;
        else pending++;
    }
    cout << "Pending orders: "   << pending   << "\n";
    cout << "Fulfilled orders: " << fulfilled << "\n";

    delete[] costs;
}

double recursiveTotalCost(int idx) {
    if (idx >= (int)g_purchaseOrders.size()) return 0.0;
    return g_purchaseOrders[idx].totalCost + recursiveTotalCost(idx + 1);
}

void saveMedicationsToFile() {
    ofstream f("medications.csv");
    f << "id,name,sku,supplier,costPerUnit,stockLevel,reorderThreshold,reorderQty\n";
    for (auto m : g_medications)
        f << m->id << "," << m->name << "," << m->sku << "," << m->supplier << ","
          << m->costPerUnit << "," << m->stockLevel << ","
          << m->reorderThreshold << "," << m->reorderQty << "\n";
    f.close();
}

void loadMedicationsFromFile() {
    ifstream f("medications.csv");
    if (!f) return;
    string line;
    getline(f, line);
    while (getline(f, line)) {
        vector<string> t;
        string tok;
        for (char c : line) {
            if (c == ',') { t.push_back(tok); tok = ""; } else tok += c;
        }
        t.push_back(tok);
        if (t.size() < 8) continue;
        g_medications.push_back(new Medication(
            stoi(t[0]), t[1], t[2], t[3],
            stod(t[4]), stoi(t[5]), stoi(t[6]), stoi(t[7])));
    }
    f.close();
}

void savePurchaseOrdersToFile() {
    ofstream f("purchase_orders.csv");
    f << "poId,medicationId,medicationName,supplier,quantityOrdered,totalCost,date,fulfilled\n";
    for (auto& po : g_purchaseOrders)
        f << po.poId << "," << po.medicationId << "," << po.medicationName << ","
          << po.supplier << "," << po.quantityOrdered << "," << po.totalCost << ","
          << po.date << "," << (po.fulfilled ? 1 : 0) << "\n";
    f.close();
}

void loadPurchaseOrdersFromFile() {
    ifstream f("purchase_orders.csv");
    if (!f) return;
    string line;
    getline(f, line);
    while (getline(f, line)) {
        vector<string> t;
        string tok;
        for (char c : line) {
            if (c == ',') { t.push_back(tok); tok = ""; } else tok += c;
        }
        t.push_back(tok);
        if (t.size() < 8) continue;
        PurchaseOrder po;
        po.poId            = stoi(t[0]);
        po.medicationId    = stoi(t[1]);
        po.medicationName  = t[2];
        po.supplier        = t[3];
        po.quantityOrdered = stoi(t[4]);
        po.totalCost       = stod(t[5]);
        po.date            = t[6];
        po.fulfilled       = (stoi(t[7]) == 1);
        g_purchaseOrders.push_back(po);
        if (po.poId >= g_poCounter) g_poCounter = po.poId + 1;
    }
    f.close();
}

void procurementMenu() {
    int choice;
    do {
        cout << "\n===== Medication Procurement =====\n"
             << "1. Add Medication\n"
             << "2. View Medications\n"
             << "3. Update Stock (manual)\n"
             << "4. Generate Purchase Orders (auto)\n"
             << "5. View Purchase Orders\n"
             << "6. Fulfill Purchase Order\n"
             << "7. Budget Summary\n"
             << "0. Back\n"
             << "Choice: ";
        cin >> choice;
        switch (choice) {
            case 1: addMedication();          break;
            case 2: viewMedications();        break;
            case 3: updateStock();            break;
            case 4: generatePurchaseOrders(); break;
            case 5: viewPurchaseOrders();     break;
            case 6: fulfillPurchaseOrder();   break;
            case 7: printBudgetSummary();     break;
        }
    } while (choice != 0);
}

void freeMedicationMemory() {
    for (auto m : g_medications) delete m;
    g_medications.clear();
}


void clockIn() {
    int    staffId;
    string date, time;

    cout << "Staff ID: "; cin >> staffId;
    Staff* s = findStaffById(staffId);
    if (!s) { cout << "Staff not found.\n"; return; }

    cout << "Date (YYYY-MM-DD): ";     cin >> date;
    cout << "Clock-in time (HH:MM): "; cin >> time;

    if (isCurrentlyClockedIn(staffId, date)) {
        cout << s->name << " is already clocked in for " << date << ".\n";
        return;
    }

    ClockEntry ce;
    ce.staffId     = staffId;
    ce.date        = date;
    ce.clockIn     = time;
    ce.clockOut    = "";
    ce.hoursWorked = 0.0;

    g_timesheetLog[staffId].push_back(ce);
    cout << s->name << " clocked in at " << time << " on " << date << ".\n";
    saveTimesheetToFile();
}

void clockOut() {
    int    staffId;
    string date, time;

    cout << "Staff ID: "; cin >> staffId;
    Staff* s = findStaffById(staffId);
    if (!s) { cout << "Staff not found.\n"; return; }

    cout << "Date (YYYY-MM-DD): ";      cin >> date;
    cout << "Clock-out time (HH:MM): "; cin >> time;

    if (g_timesheetLog.find(staffId) == g_timesheetLog.end()) {
        cout << "No clock-in record found for " << s->name << ".\n";
        return;
    }

    bool found = false;
    for (auto& ce : g_timesheetLog[staffId]) {
        if (ce.date == date && ce.clockOut.empty()) {
            ce.clockOut    = time;
            ce.hoursWorked = computeHours(ce.clockIn, ce.clockOut);
            found = true;
            cout << s->name << " clocked out at " << time
                 << ". Hours worked: " << fixed << setprecision(2)
                 << ce.hoursWorked << "\n";
            break;
        }
    }
    if (!found)
        cout << "No open clock-in found for " << s->name << " on " << date << ".\n";

    saveTimesheetToFile();
}

bool isCurrentlyClockedIn(int staffId, string date) {
    if (g_timesheetLog.find(staffId) == g_timesheetLog.end()) return false;
    for (auto& ce : g_timesheetLog[staffId])
        if (ce.date == date && ce.clockOut.empty()) return true;
    return false;
}

double computeHours(string in, string out) {
    int    hIn  = stoi(in.substr(0, 2)),  mIn  = stoi(in.substr(3, 2));
    int    hOut = stoi(out.substr(0, 2)), mOut = stoi(out.substr(3, 2));
    double inMins  = hIn  * 60.0 + mIn;
    double outMins = hOut * 60.0 + mOut;
    if (outMins < inMins) outMins += 24 * 60;
    return (outMins - inMins) / 60.0;
}

double recursiveTotalHours(int staffId, int idx) {
    auto& entries = g_timesheetLog[staffId];
    if (idx >= (int)entries.size()) return 0.0;
    return entries[idx].hoursWorked + recursiveTotalHours(staffId, idx + 1);
}

void viewWeeklyHours() {
    string weekStart;
    cout << "Enter week start date (YYYY-MM-DD): "; cin >> weekStart;

    cout << "\n===== Weekly Hours (" << weekStart << ") =====\n"
         << left << setw(8) << "ID" << setw(22) << "Name" << "Hours\n"
         << string(40, '-') << "\n";

    int n = (int)g_allStaff.size();
    if (n == 0) { cout << "No staff found.\n"; return; }

    int* ids = new int[n];
    for (int i = 0; i < n; i++) ids[i] = g_allStaff[i]->id;

    for (int i = 0; i < n; i++) {
        int sid = ids[i];
        if (g_timesheetLog.find(sid) == g_timesheetLog.end()) continue;

        double weekHours = 0.0;
        for (auto& ce : g_timesheetLog[sid])
            if (ce.date >= weekStart) weekHours += ce.hoursWorked;

        Staff* s = findStaffById(sid);
        if (s && weekHours > 0)
            cout << setw(8) << sid << setw(22) << s->name
                 << fixed << setprecision(2) << weekHours << " hrs\n";
    }

    delete[] ids;
}

void viewMonthlyHours() {
    string monthPrefix;
    cout << "Enter month (YYYY-MM): "; cin >> monthPrefix;

    cout << "\n===== Monthly Hours (" << monthPrefix << ") =====\n"
         << left << setw(8) << "ID" << setw(22) << "Name" << "Hours\n"
         << string(40, '-') << "\n";

    for (auto& [sid, entries] : g_timesheetLog) {
        double monthHours = 0.0;
        for (auto& ce : entries)
            if (ce.date.substr(0, 7) == monthPrefix) monthHours += ce.hoursWorked;

        Staff* s = findStaffById(sid);
        if (s && monthHours > 0)
            cout << setw(8) << sid << setw(22) << s->name
                 << fixed << setprecision(2) << monthHours << " hrs\n";
    }
}

void viewStaffTimesheet(int staffId) {
    Staff* s = findStaffById(staffId);
    if (!s) { cout << "Staff not found.\n"; return; }

    if (g_timesheetLog.find(staffId) == g_timesheetLog.end()) {
        cout << "No timesheet records for " << s->name << ".\n";
        return;
    }

    cout << "\n--- Timesheet: " << s->name << " ---\n"
         << left << setw(14) << "Date" << setw(10) << "In"
         << setw(10) << "Out" << "Hours\n"
         << string(44, '-') << "\n";

    for (auto& ce : g_timesheetLog[staffId])
        cout << setw(14) << ce.date
             << setw(10) << ce.clockIn
             << setw(10) << (ce.clockOut.empty() ? "---" : ce.clockOut)
             << fixed << setprecision(2) << ce.hoursWorked << "\n";

    double total = recursiveTotalHours(staffId, 0);
    cout << "Total hours logged: " << fixed << setprecision(2) << total << "\n";
}

void printHoursSummary(int* staffIds, int n) {
    cout << "\n===== Hours Summary =====\n";
    for (int i = 0; i < n; i++) {
        int    sid = staffIds[i];
        Staff* s   = findStaffById(sid);
        if (!s) continue;
        double total = (g_timesheetLog.find(sid) != g_timesheetLog.end())
                       ? recursiveTotalHours(sid, 0) : 0.0;
        cout << s->name << ": " << fixed << setprecision(2) << total << " hrs\n";
    }
}

void saveTimesheetToFile() {
    ofstream f("timesheet.csv");
    f << "staffId,date,clockIn,clockOut,hoursWorked\n";
    for (auto& [sid, entries] : g_timesheetLog)
        for (auto& ce : entries)
            f << ce.staffId << "," << ce.date << "," << ce.clockIn << ","
              << ce.clockOut << "," << ce.hoursWorked << "\n";
    f.close();
}

void loadTimesheetFromFile() {
    ifstream f("timesheet.csv");
    if (!f) return;
    string line;
    getline(f, line);
    while (getline(f, line)) {
        vector<string> t;
        string tok;
        for (char c : line) {
            if (c == ',') { t.push_back(tok); tok = ""; } else tok += c;
        }
        t.push_back(tok);
        if (t.size() < 5) continue;
        ClockEntry ce;
        ce.staffId     = stoi(t[0]);
        ce.date        = t[1];
        ce.clockIn     = t[2];
        ce.clockOut    = t[3];
        ce.hoursWorked = stod(t[4]);
        g_timesheetLog[ce.staffId].push_back(ce);
    }
    f.close();
}

void timesheetMenu() {
    int choice;
    do {
        cout << "\n===== Timesheet System =====\n"
             << "1. Clock In\n"
             << "2. Clock Out\n"
             << "3. View Staff Timesheet\n"
             << "4. Weekly Hours Report\n"
             << "5. Monthly Hours Report\n"
             << "0. Back\n"
             << "Choice: ";
        cin >> choice;
        switch (choice) {
            case 1: clockIn();  break;
            case 2: clockOut(); break;
            case 3: {
                int sid;
                cout << "Enter Staff ID: "; cin >> sid;
                viewStaffTimesheet(sid);
                break;
            }
            case 4: viewWeeklyHours();  break;
            case 5: viewMonthlyHours(); break;
        }
    } while (choice != 0);
}
