/*
 * ============================================================
 *  File        : main.c
 *  Project     : Simple Contact Directory (Project 16)
 *  Description : Main program - shows the menu and calls the
 *                functions from the contacts library
 *                (libcontacts.so).
 * ============================================================
 */

#include <stdio.h>
#include "contacts.h"

int main(void)
{
    Contact list[MAX_CONTACTS];
    int count;
    int choice;
    int unsaved = 0;                    /* 1 if changes are not in the file yet */
    char input[20];

    /* Load saved contacts from the file at startup */
    count = load_contacts(DATA_FILE, list, MAX_CONTACTS);
    if (count < 0) {
        printf("Error: could not back up '%s'. Closing so no data is lost.\n", DATA_FILE);
        return 1;
    }
    sort_by_name(list, count);

    printf("==============================================\n");
    printf("        SIMPLE CONTACT DIRECTORY\n");
    printf("==============================================\n");
    printf("%d contact(s) loaded from '%s'.\n", count, DATA_FILE);

    while (1) {
        printf("\n================ MAIN MENU ================\n");
        printf("  1. Add contact\n");
        printf("  2. Display all contacts\n");
        printf("  3. Search contact\n");
        printf("  4. Edit contact\n");
        printf("  5. Delete contact\n");
        printf("  6. Save and Exit\n");
        printf("===========================================\n");

        if (!read_line("Enter your choice (1-6): ", input, sizeof(input))) {
            choice = 6;                 /* input ended: save and exit */
            printf("\n");
        } else if (sscanf(input, "%d", &choice) != 1) {
            choice = 0;                 /* not a number */
        }

        switch (choice) {
        case 1:
            if (add_contact(list, &count))
                unsaved = !save_contacts(DATA_FILE, list, count);
            break;
        case 2:
            display_contacts(list, count);
            break;
        case 3:
            search_contacts(list, count);
            break;
        case 4:
            if (edit_contact(list, count))
                unsaved = !save_contacts(DATA_FILE, list, count);
            break;
        case 5:
            if (delete_contact(list, &count))
                unsaved = !save_contacts(DATA_FILE, list, count);
            break;
        case 6:
            /* changes are saved as they are made; retry if that failed */
            if (unsaved && !save_contacts(DATA_FILE, list, count))
                return 1;
            printf("All changes are saved in '%s'. Goodbye!\n", DATA_FILE);
            return 0;
        default:
            printf("Invalid choice! Please enter a number from 1 to 6.\n");
        }
    }
}
