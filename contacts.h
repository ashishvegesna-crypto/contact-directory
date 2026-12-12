/*
 * ============================================================
 *  File        : contacts.h
 *  Project     : Simple Contact Directory (Project 16)
 *  Description : Header file - contains the Contact structure,
 *                constants and declarations of all library
 *                functions defined in contacts.c
 * ============================================================
 */

#ifndef CONTACTS_H
#define CONTACTS_H

/* ---------- Size limits ---------- */
#define MAX_CONTACTS   100      /* maximum contacts in the directory */
#define NAME_LEN       50
#define PHONE_LEN      20
#define EMAIL_LEN      60
#define CATEGORY_LEN   20
#define LINE_LEN       256      /* one line of the data file         */

/* ---------- Validation rules ---------- */
#define PHONE_DIGITS   10       /* phone number must have 10 digits  */

/* ---------- Data file ---------- */
#define DATA_FILE      "contacts.txt"

/* ---------- Structure to store one contact ---------- */
typedef struct {
    char name[NAME_LEN];
    char phone[PHONE_LEN];
    char email[EMAIL_LEN];
    char category[CATEGORY_LEN];
} Contact;

/* ---------- File handling ---------- */
int  load_contacts(const char *filename, Contact list[], int max);
int  save_contacts(const char *filename, const Contact list[], int count);

/* ---------- Main operations (menu options) ---------- */
/* add, edit and delete return 1 if the list was changed, 0 if not */
int  add_contact(Contact list[], int *count);
void display_contacts(const Contact list[], int count);
void search_contacts(const Contact list[], int count);
int  edit_contact(Contact list[], int count);
int  delete_contact(Contact list[], int *count);

/* ---------- Searching helpers ---------- */
int  find_by_phone(const Contact list[], int count, const char *phone);
int  find_by_exact_name(const Contact list[], int count, const char *name);
int  contains_ignore_case(const char *text, const char *word);

/* ---------- Validation helpers ---------- */
int  is_valid_name(const char *name);
int  is_valid_phone(const char *phone);
int  is_valid_email(const char *email);
int  choose_category(char *category, int allow_keep);

/* ---------- Other helpers ---------- */
int  read_line(const char *prompt, char *buffer, int size);
int  select_contact(const Contact list[], int count);
void print_header(void);
void print_contact(const Contact *c, int number);
void sort_by_name(Contact list[], int count);

#endif /* CONTACTS_H */
