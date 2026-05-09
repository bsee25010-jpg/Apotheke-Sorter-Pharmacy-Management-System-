#include "functions.h"

void mainMenu() {
    int choice;
    do {
        cout << "\n";
        cout << "╔══════════════════════════════════════════╗\n";
        cout << "║   PHARMA MANAGEMENT SYSTEM — BSEE25010   ║\n";
        cout << "╠══════════════════════════════════════════╣\n";
        cout << "║  1. Staff Management & Allocation         ║\n";
        cout << "║  2. Medication Procurement                ║\n";
        cout << "║  3. Branch Timesheet                      ║\n";
        cout << "║  0. Exit                                  ║\n";
        cout << "╚══════════════════════════════════════════╝\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice) {
            case 1: staffMenu();       break;
            case 2: procurementMenu(); break;
            case 3: timesheetMenu();   break;
            case 0: cout << "Goodbye!\n"; break;
            default: cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);
}

int main() {
    loadStaffFromFile();
    loadBranchesFromFile();
    loadMedicationsFromFile();
    loadPurchaseOrdersFromFile();
    loadTimesheetFromFile();

    mainMenu();

    saveStaffToFile();
    saveBranchesToFile();
    saveMedicationsToFile();
    savePurchaseOrdersToFile();
    saveTimesheetToFile();
    saveTransferLog();

    freeStaffMemory();
    freeMedicationMemory();

    return 0;
}
