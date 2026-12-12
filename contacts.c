/*
 * ============================================================
 *  File        : contacts.c
 *  Project     : Simple Contact Directory (Project 16)
 *  Description : Library source file - definitions of all the
 *                functions declared in contacts.h.
 *                This file is compiled into the shared library
 *                libcontacts.so
 * ============================================================
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "contacts.h"

/* List of allowed categories */
static const char *CATEGORIES[] = { "Family", "Friend", "Work", "Emergency", "Other" };
#define NUM_CATEGORIES 5


/* ============================================================
 *                     INPUT HELPER
 * ============================================================ */

/*
 * Prints a prompt and reads one line from the keyboard.
 * Removes the newline and extra spaces at the start/end.
 * Returns 1 on success, 0 if input has ended (EOF).
 */
int read_line(const char *prompt, char *buffer, int size)
{
    int start, end, i;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    /* If the line was too long, throw away the remaining characters */
    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }

    /* Remove trailing newline and spaces */
    end = (int)strlen(buffer) - 1;
    while (end >= 0 && isspace((unsigned char)buffer[end])) {
        buffer[end] = '\0';
        end--;
    }

    /* Remove leading spaces */
    start = 0;
    while (isspace((unsigned char)buffer[start]))
        start++;
    if (start > 0) {
        for (i = 0; buffer[start + i] != '\0'; i++)
            buffer[i] = buffer[start + i];
        buffer[i] = '\0';
    }
    return 1;
}


/* ============================================================
 *                     FILE HANDLING
 * ============================================================ */

/*
 * Copies 'filename' to 'filename.bak'.
 * Returns 1 on success, 0 on failure.
 */
static int backup_file(const char *filename)
{
    char backup[LINE_LEN];
    FILE *in, *out;
    int ch, ok;

    snprintf(backup, sizeof(backup), "%s.bak", filename);

    in = fopen(filename, "rb");
    if (in == NULL)
        return 0;
    out = fopen(backup, "wb");
    if (out == NULL) {
        fclose(in);
        return 0;
    }

    while ((ch = fgetc(in)) != EOF)
        fputc(ch, out);

    ok = !ferror(in) && !ferror(out);
    fclose(in);
    if (fclose(out) != 0)
        ok = 0;

    if (ok)
        printf("The original file was copied to '%s'.\n", backup);
    return ok;
}

/*
 * Loads contacts from the data file into the array.
 * File format (one contact per line):
 *     name|phone|email|category
 * If some lines cannot be loaded, the file is backed up first,
 * because the next save will not contain those lines.
 * Returns the number of contacts loaded, or -1 if the backup failed.
 */
int load_contacts(const char *filename, Contact list[], int max)
{
    FILE *fp;
    char line[LINE_LEN];
    int count = 0, line_no = 0, skipped = 0, extra = 0;

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Note: '%s' not found. Starting with an empty directory.\n", filename);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        Contact c;
        line_no++;

        line[strcspn(line, "\r\n")] = '\0';   /* remove newline */
        if (line[0] == '\0')                  /* skip empty lines */
            continue;

        if (count >= max) {                   /* no room left */
            extra++;
            continue;
        }

        if (sscanf(line, "%49[^|]|%19[^|]|%59[^|]|%19[^\n]",
                   c.name, c.phone, c.email, c.category) == 4) {
            list[count] = c;
            count++;
        } else {
            printf("Warning: skipped invalid line %d in '%s'.\n", line_no, filename);
            skipped++;
        }
    }

    fclose(fp);

    if (extra > 0)
        printf("Warning: directory is full (%d contacts), %d more line(s) not loaded.\n",
               max, extra);
    if ((skipped > 0 || extra > 0) && !backup_file(filename))
        return -1;

    return count;
}

/*
 * Saves all contacts to the data file.
 * Writes to a temporary file first, so the old data stays safe
 * if something goes wrong while writing.
 * Returns 1 on success, 0 on failure.
 */
int save_contacts(const char *filename, const Contact list[], int count)
{
    char temp[LINE_LEN];
    FILE *fp;
    int i, ok;

    snprintf(temp, sizeof(temp), "%s.tmp", filename);

    fp = fopen(temp, "w");
    if (fp == NULL) {
        printf("Error: could not open '%s' for saving!\n", temp);
        return 0;
    }

    for (i = 0; i < count; i++) {
        fprintf(fp, "%s|%s|%s|%s\n",
                list[i].name, list[i].phone, list[i].email, list[i].category);
    }

    ok = !ferror(fp);
    if (fclose(fp) != 0)
        ok = 0;
    if (!ok) {
        printf("Error: could not write the contacts! '%s' was not changed.\n", filename);
        remove(temp);
        return 0;
    }

    /* On Windows rename() fails if the file exists, so remove it and retry */
    if (rename(temp, filename) != 0) {
        remove(filename);
        if (rename(temp, filename) != 0) {
            printf("Error: could not replace '%s'. Your contacts are in '%s'.\n",
                   filename, temp);
            return 0;
        }
    }
    return 1;
}


/* ============================================================
 *                     VALIDATION
 * ============================================================ */

/* Name: not empty, only letters, spaces and dots */
int is_valid_name(const char *name)
{
    int i, letters = 0;

    if (name[0] == '\0')
        return 0;

    for (i = 0; name[i] != '\0'; i++) {
        if (isalpha((unsigned char)name[i]))
            letters++;
        else if (name[i] != ' ' && name[i] != '.')
            return 0;
    }
    return letters > 0;
}

/* Phone: only digits and exactly PHONE_DIGITS digits */
int is_valid_phone(const char *phone)
{
    int i;

    for (i = 0; phone[i] != '\0'; i++) {
        if (!isdigit((unsigned char)phone[i]))
            return 0;
    }
    return i == PHONE_DIGITS;
}

/*
 * Email: simple check
 *  - exactly one '@', not at the start
 *  - at least one '.' after the '@' (not right after '@', not at the end)
 *  - no spaces and no '|' (used as separator in the file)
 */
int is_valid_email(const char *email)
{
    const char *at, *dot;
    int len = (int)strlen(email);

    if (len == 0 || strchr(email, ' ') != NULL || strchr(email, '|') != NULL)
        return 0;

    at = strchr(email, '@');
    if (at == NULL || at == email || strchr(at + 1, '@') != NULL)
        return 0;

    dot = strrchr(at, '.');
    if (dot == NULL || dot == at + 1 || dot == email + len - 1)
        return 0;

    return 1;
}

/*
 * Shows the category menu and copies the chosen category.
 * If allow_keep is 1, pressing Enter keeps the old category.
 * Returns 1 on success, 0 if input has ended.
 */
int choose_category(char *category, int allow_keep)
{
    char input[20];
    int i, choice;

    printf("  Categories: ");
    for (i = 0; i < NUM_CATEGORIES; i++)
        printf("%d.%s  ", i + 1, CATEGORIES[i]);
    printf("\n");

    while (1) {
        if (!read_line(allow_keep ? "  Choose category (1-5, Enter to keep): "
                                  : "  Choose category (1-5): ",
                       input, sizeof(input)))
            return 0;

        if (allow_keep && input[0] == '\0')
            return 1;                              /* keep old value */

        if (sscanf(input, "%d", &choice) == 1 && choice >= 1 && choice <= NUM_CATEGORIES) {
            strcpy(category, CATEGORIES[choice - 1]);
            return 1;
        }
        printf("  Invalid choice! Please enter a number from 1 to %d.\n", NUM_CATEGORIES);
    }
}


/* ============================================================
 *                     SEARCHING HELPERS
 * ============================================================ */

/* Returns 1 if 'word' appears inside 'text' (case is ignored) */
int contains_ignore_case(const char *text, const char *word)
{
    int i, j;

    if (word[0] == '\0')
        return 1;

    for (i = 0; text[i] != '\0'; i++) {
        for (j = 0; word[j] != '\0' && text[i + j] != '\0'; j++) {
            if (tolower((unsigned char)text[i + j]) != tolower((unsigned char)word[j]))
                break;
        }
        if (word[j] == '\0')
            return 1;
    }
    return 0;
}

/* Linear search by phone. Returns index or -1 if not found. */
int find_by_phone(const Contact list[], int count, const char *phone)
{
    int i;
    for (i = 0; i < count; i++) {
        if (strcmp(list[i].phone, phone) == 0)
            return i;
    }
    return -1;
}

/* Linear search by full name (case ignored). Returns index or -1. */
int find_by_exact_name(const Contact list[], int count, const char *name)
{
    int i, j;
    for (i = 0; i < count; i++) {
        for (j = 0; list[i].name[j] != '\0' && name[j] != '\0'; j++) {
            if (tolower((unsigned char)list[i].name[j]) != tolower((unsigned char)name[j]))
                break;
        }
        if (list[i].name[j] == '\0' && name[j] == '\0')
            return i;
    }
    return -1;
}

/*
 * Asks the user for a name or phone number and returns the index
 * of the matching contact. If several names match, the user picks one.
 * Returns -1 if nothing is found.
 */
int select_contact(const Contact list[], int count)
{
    char key[NAME_LEN], input[20];
    int matches[MAX_CONTACTS];
    int i, found = 0, choice;

    if (!read_line("Enter name or phone number of the contact: ", key, sizeof(key)))
        return -1;
    if (key[0] == '\0') {
        printf("Nothing entered.\n");
        return -1;
    }

    /* If input is a phone number, search by phone */
    if (isdigit((unsigned char)key[0])) {
        i = find_by_phone(list, count, key);
        if (i == -1)
            printf("No contact found with phone number %s.\n", key);
        return i;
    }

    /* Otherwise search by (part of) the name */
    for (i = 0; i < count; i++) {
        if (contains_ignore_case(list[i].name, key))
            matches[found++] = i;
    }

    if (found == 0) {
        printf("No contact found with name '%s'.\n", key);
        return -1;
    }
    if (found == 1)
        return matches[0];

    /* More than one match: let the user choose */
    printf("\n%d contacts match '%s':\n", found, key);
    print_header();
    for (i = 0; i < found; i++)
        print_contact(&list[matches[i]], i + 1);

    if (!read_line("Enter the number (No.) of the contact: ", input, sizeof(input)))
        return -1;
    if (sscanf(input, "%d", &choice) == 1 && choice >= 1 && choice <= found)
        return matches[choice - 1];

    printf("Invalid choice.\n");
    return -1;
}


/* ============================================================
 *                     DISPLAY HELPERS
 * ============================================================ */

void print_header(void)
{
    printf("%-4s %-22s %-12s %-28s %-10s\n", "No.", "Name", "Phone", "Email", "Category");
    printf("---- ---------------------- ------------ ---------------------------- ----------\n");
}

void print_contact(const Contact *c, int number)
{
    printf("%-4d %-22.22s %-12s %-28.28s %-10s\n",
           number, c->name, c->phone, c->email, c->category);
}

/* Bubble sort - arranges contacts alphabetically by name */
void sort_by_name(Contact list[], int count)
{
    int i, j, k;
    Contact temp;

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1 - i; j++) {
            /* compare names ignoring case */
            for (k = 0; list[j].name[k] != '\0' &&
                        tolower((unsigned char)list[j].name[k]) ==
                        tolower((unsigned char)list[j + 1].name[k]); k++)
                ;
            if (tolower((unsigned char)list[j].name[k]) >
                tolower((unsigned char)list[j + 1].name[k])) {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}


/* ============================================================
 *                     MAIN OPERATIONS
 * ============================================================ */

/* 1. Add a new contact */
int add_contact(Contact list[], int *count)
{
    Contact c;

    if (*count >= MAX_CONTACTS) {
        printf("Directory is full! Cannot add more than %d contacts.\n", MAX_CONTACTS);
        return 0;
    }

    printf("\n----- Add New Contact -----\n");

    /* Name */
    while (1) {
        if (!read_line("  Name     : ", c.name, sizeof(c.name))) return 0;
        if (!is_valid_name(c.name)) {
            printf("  Invalid name! Use letters, spaces and dots only.\n");
        } else if (find_by_exact_name(list, *count, c.name) != -1) {
            printf("  A contact named '%s' already exists.\n", c.name);
        } else {
            break;
        }
    }

    /* Phone */
    while (1) {
        if (!read_line("  Phone    : ", c.phone, sizeof(c.phone))) return 0;
        if (!is_valid_phone(c.phone)) {
            printf("  Invalid phone! It must contain exactly %d digits (0-9).\n", PHONE_DIGITS);
        } else if (find_by_phone(list, *count, c.phone) != -1) {
            printf("  This phone number is already saved.\n");
        } else {
            break;
        }
    }

    /* Email */
    while (1) {
        if (!read_line("  Email    : ", c.email, sizeof(c.email))) return 0;
        if (is_valid_email(c.email))
            break;
        printf("  Invalid email! Example of a valid email: name@example.com\n");
    }

    /* Category */
    if (!choose_category(c.category, 0)) return 0;

    list[*count] = c;
    (*count)++;
    sort_by_name(list, *count);

    printf("Contact '%s' added successfully.\n", c.name);
    return 1;
}

/* 2. Display all contacts */
void display_contacts(const Contact list[], int count)
{
    int i;

    printf("\n----- All Contacts (%d) -----\n", count);
    if (count == 0) {
        printf("The directory is empty.\n");
        return;
    }

    print_header();
    for (i = 0; i < count; i++)
        print_contact(&list[i], i + 1);
}

/* 3. Search contacts by name or phone number */
void search_contacts(const Contact list[], int count)
{
    char input[20], key[NAME_LEN];
    int i, found = 0, choice;

    if (count == 0) {
        printf("The directory is empty.\n");
        return;
    }

    printf("\n----- Search Contact -----\n");
    printf("  1. Search by name\n");
    printf("  2. Search by phone number\n");
    if (!read_line("Enter choice: ", input, sizeof(input))) return;
    if (sscanf(input, "%d", &choice) != 1 || (choice != 1 && choice != 2)) {
        printf("Invalid choice.\n");
        return;
    }

    if (choice == 1) {
        if (!read_line("Enter name (full or part): ", key, sizeof(key))) return;
        if (key[0] == '\0') {
            printf("Nothing entered.\n");
            return;
        }
        for (i = 0; i < count; i++) {
            if (contains_ignore_case(list[i].name, key)) {
                if (found == 0) print_header();
                found++;
                print_contact(&list[i], found);
            }
        }
    } else {
        if (!read_line("Enter phone number (full or part): ", key, sizeof(key))) return;
        if (key[0] == '\0') {
            printf("Nothing entered.\n");
            return;
        }
        for (i = 0; i < count; i++) {
            if (strstr(list[i].phone, key) != NULL) {
                if (found == 0) print_header();
                found++;
                print_contact(&list[i], found);
            }
        }
    }

    if (found == 0)
        printf("No matching contact found.\n");
    else
        printf("%d contact(s) found.\n", found);
}

/* 4. Edit an existing contact (press Enter to keep a field unchanged) */
int edit_contact(Contact list[], int count)
{
    Contact c;
    char input[LINE_LEN];
    int index, other;

    if (count == 0) {
        printf("The directory is empty.\n");
        return 0;
    }

    printf("\n----- Edit Contact -----\n");
    index = select_contact(list, count);
    if (index == -1) return 0;

    c = list[index];          /* work on a copy, save only at the end */
    printf("\nEditing contact (press Enter to keep the current value):\n");

    /* Name */
    while (1) {
        printf("  Current name     : %s\n", c.name);
        if (!read_line("  New name         : ", input, NAME_LEN)) return 0;
        if (input[0] == '\0') break;
        other = find_by_exact_name(list, count, input);
        if (!is_valid_name(input))
            printf("  Invalid name! Use letters, spaces and dots only.\n");
        else if (other != -1 && other != index)
            printf("  A contact named '%s' already exists.\n", input);
        else {
            strcpy(c.name, input);
            break;
        }
    }

    /* Phone */
    while (1) {
        printf("  Current phone    : %s\n", c.phone);
        if (!read_line("  New phone        : ", input, PHONE_LEN)) return 0;
        if (input[0] == '\0') break;
        other = find_by_phone(list, count, input);
        if (!is_valid_phone(input))
            printf("  Invalid phone! It must contain exactly %d digits (0-9).\n", PHONE_DIGITS);
        else if (other != -1 && other != index)
            printf("  This phone number belongs to another contact.\n");
        else {
            strcpy(c.phone, input);
            break;
        }
    }

    /* Email */
    while (1) {
        printf("  Current email    : %s\n", c.email);
        if (!read_line("  New email        : ", input, EMAIL_LEN)) return 0;
        if (input[0] == '\0') break;
        if (is_valid_email(input)) {
            strcpy(c.email, input);
            break;
        }
        printf("  Invalid email! Example of a valid email: name@example.com\n");
    }

    /* Category */
    printf("  Current category : %s\n", c.category);
    if (!choose_category(c.category, 1)) return 0;

    list[index] = c;
    sort_by_name(list, count);
    printf("Contact updated successfully.\n");
    return 1;
}

/* 5. Delete a contact (asks for confirmation) */
int delete_contact(Contact list[], int *count)
{
    char answer[10];
    int index, i;

    if (*count == 0) {
        printf("The directory is empty.\n");
        return 0;
    }

    printf("\n----- Delete Contact -----\n");
    index = select_contact(list, *count);
    if (index == -1) return 0;

    printf("\n");
    print_header();
    print_contact(&list[index], index + 1);

    if (!read_line("Are you sure you want to delete this contact? (y/n): ", answer, sizeof(answer)))
        return 0;
    if (answer[0] != 'y' && answer[0] != 'Y') {
        printf("Delete cancelled.\n");
        return 0;
    }

    printf("Contact '%s' deleted.\n", list[index].name);

    /* shift the remaining contacts one place to the left */
    for (i = index; i < *count - 1; i++)
        list[i] = list[i + 1];
    (*count)--;
    return 1;
}
