/*
 * Parking Lot Manager
 * --------------------
 * - 20 numbered slots: 1-10 for bikes (2-wheelers), 11-20 for cars (4-wheelers)
 * - Park a vehicle, remove a vehicle, see free slots
 * - Fee is calculated from real entry/exit time (time.h)
 * - Bikes and cars have different hourly rates
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BIKE_SLOTS   10
#define CAR_SLOTS    10
#define TOTAL_SLOTS  (BIKE_SLOTS + CAR_SLOTS)

#define BIKE_RATE    10    /* Rs per hour */
#define CAR_RATE     30    /* Rs per hour */

/* Everything we remember about each slot */
int    taken[TOTAL_SLOTS + 1];        /* 1 = occupied, 0 = free */
char   plate[TOTAL_SLOTS + 1][20];    /* vehicle number */
time_t entryTime[TOTAL_SLOTS + 1];    /* when the vehicle came in */
int    ticketCode[TOTAL_SLOTS + 1];   /* secret code given to the driver */

/* Slots 1-10 are bike slots, 11-20 are car slots */
int isBikeSlot(int slot) {
    return slot <= BIKE_SLOTS;
}

/* Look for a vehicle by its number. Returns slot number, or 0 if not found */
int findVehicle(char *number) {
    for (int i = 1; i <= TOTAL_SLOTS; i++) {
        if (taken[i] && strcmp(plate[i], number) == 0) {
            return i;
        }
    }
    return 0;
}

/* Look for a vehicle using its ticket code. Returns slot number, or 0 if not found */
int findByCode(int code) {
    for (int i = 1; i <= TOTAL_SLOTS; i++) {
        if (taken[i] && ticketCode[i] == code) {
            return i;
        }
    }
    return 0;
}

/* Ask the driver to choose a 4-digit code (or type 0 for a random one) */
int askForCode() {
    int code;
    while (1) {
        printf("Choose a 4-digit code for your vehicle (or 0 for a random code): ");
        if (scanf("%d", &code) != 1) {
            while (getchar() != '\n');   /* throw away wrong input */
            printf("Please enter numbers only.\n");
            continue;
        }
        if (code == 0) {                  /* make a random unused code */
            do {
                code = 1000 + rand() % 9000;
            } while (findByCode(code) != 0);
            return code;
        }
        if (code < 1000 || code > 9999) {
            printf("Code must be exactly 4 digits (1000 - 9999).\n");
        } else if (findByCode(code) != 0) {
            printf("This code is already used by another vehicle. Try a different one.\n");
        } else {
            return code;
        }
    }
}

void parkVehicle() {
    int type;
    char number[20];

    printf("Enter vehicle type (2 = bike, 4 = car): ");
    scanf("%d", &type);

    if (type != 2 && type != 4) {
        printf("Wrong type! Please enter 2 or 4.\n");
        return;
    }

    printf("Enter vehicle number: ");
    scanf("%19s", number);

    if (findVehicle(number) != 0) {
        printf("This vehicle is already parked.\n");
        return;
    }

    /* Decide which slots to search */
    int first = (type == 2) ? 1 : BIKE_SLOTS + 1;
    int last  = (type == 2) ? BIKE_SLOTS : TOTAL_SLOTS;

    for (int i = first; i <= last; i++) {
        if (!taken[i]) {
            taken[i] = 1;
            strcpy(plate[i], number);
            entryTime[i] = time(NULL);   /* current time */
            ticketCode[i] = 0;            /* clear old code first */
            ticketCode[i] = askForCode(); /* code to unpark later */

            /* Show the entry time automatically - no need to type it */
            char timeStr[30];
            strftime(timeStr, sizeof(timeStr), "%d-%b-%Y %I:%M %p", localtime(&entryTime[i]));

            printf("Done! %s parked at slot %d.\n", number, i);
            printf("Entry time recorded automatically: %s\n", timeStr);
            printf("\n*** YOUR PARKING CODE: %d ***\n", ticketCode[i]);
            printf("Keep it safe! You need it to take your vehicle out.\n");
            return;
        }
    }

    printf("Sorry, no free slots for this vehicle type.\n");
}

void removeVehicle() {
    int code;

    printf("Enter your parking code: ");
    scanf("%d", &code);

    int slot = findByCode(code);
    if (slot == 0) {
        printf("Wrong code! No vehicle found with this code.\n");
        return;
    }

    /* How long did it stay? */
    time_t now = time(NULL);
    double seconds = difftime(now, entryTime[slot]);

    /* Convert to hours, round up, minimum 1 hour */
    int hours = (int)(seconds / 3600);
    if (seconds > hours * 3600) hours++;
    if (hours < 1) hours = 1;

    int rate = isBikeSlot(slot) ? BIKE_RATE : CAR_RATE;
    int fee  = hours * rate;

    char inStr[30], outStr[30];
    strftime(inStr,  sizeof(inStr),  "%d-%b-%Y %I:%M %p", localtime(&entryTime[slot]));
    strftime(outStr, sizeof(outStr), "%d-%b-%Y %I:%M %p", localtime(&now));

    printf("\n----- RECEIPT -----\n");
    printf("Vehicle : %s\n", plate[slot]);
    printf("Slot    : %d\n", slot);
    printf("Entry   : %s\n", inStr);
    printf("Exit    : %s\n", outStr);
    printf("Parked  : %d hr %d min\n", (int)seconds / 3600, ((int)seconds % 3600) / 60);
    printf("Billed  : %d hr(s) at Rs %d per hour\n", hours, rate);
    printf("Total   : Rs %d\n", fee);
    printf("-------------------\n");

    taken[slot] = 0;   /* slot is free again */
}

void showFreeSlots() {
    printf("\nFree bike slots: ");
    for (int i = 1; i <= BIKE_SLOTS; i++) {
        if (!taken[i]) printf("%d ", i);
    }

    printf("\nFree car slots : ");
    for (int i = BIKE_SLOTS + 1; i <= TOTAL_SLOTS; i++) {
        if (!taken[i]) printf("%d ", i);
    }
    printf("\n");
}

void showParkedVehicles() {
    int count = 0;
    time_t now = time(NULL);
    printf("\nSlot  Vehicle        Entry Time    Parked So Far\n");
    for (int i = 1; i <= TOTAL_SLOTS; i++) {
        if (taken[i]) {
            char timeStr[30];
            strftime(timeStr, sizeof(timeStr), "%I:%M %p", localtime(&entryTime[i]));
            int mins = (int)difftime(now, entryTime[i]) / 60;
            printf("%-5d %-14s %-13s %d hr %d min\n", i, plate[i], timeStr, mins / 60, mins % 60);
            count++;
        }
    }
    if (count == 0) printf("No vehicles parked.\n");
}

int main() {
    int choice;

    srand((unsigned)time(NULL));   /* so codes are different every run */

    printf("=== Parking Lot Manager ===\n");
    printf("Rates: Bike Rs %d/hr, Car Rs %d/hr\n", BIKE_RATE, CAR_RATE);

    do {
        printf("\n1. Park vehicle\n");
        printf("2. Remove vehicle\n");
        printf("3. Show free slots\n");
        printf("4. Show parked vehicles\n");
        printf("0. Exit\n");
        printf("Your choice: ");
        if (scanf("%d", &choice) != 1) break;   /* stop if input is not a number */

        if      (choice == 1) parkVehicle();
        else if (choice == 2) removeVehicle();
        else if (choice == 3) showFreeSlots();
        else if (choice == 4) showParkedVehicles();
        else if (choice == 0) printf("Thank you! Bye.\n");
        else                  printf("Invalid choice, try again.\n");

    } while (choice != 0);

    return 0;
}
