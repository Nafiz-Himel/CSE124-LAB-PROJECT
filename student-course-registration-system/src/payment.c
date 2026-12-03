#include "../include/payment.h"
#include "../include/types.h"
#include "../include/utils.h"
#include "../include/ui.h"
#include "../include/course.h"
#include "../include/list.h"

Payment *paymentHead = NULL;

static int match_payment_by_student_semester(const void *node, const void *key)
{
    const Payment *p = (const Payment *)node;
    const char **k = (const char **)key;
    return strcmp(p->studentID, k[0]) == 0 && p->semester == atoi(k[1]);
}

static Payment *findPayment(const char *studentID, int semester)
{
    char sem_buf[16];
    snprintf(sem_buf, sizeof(sem_buf), "%d", semester);
    const char *key[2] = { studentID, sem_buf };
    return list_find(paymentHead, match_payment_by_student_semester, key, offsetof(Payment, nxt));
}

static void appendPayment(Payment *p)
{
    list_append((void **)&paymentHead, p, offsetof(Payment, nxt));
}

void loadPayments(void)
{
    FILE *fp = fopen("data/payments.txt", "r");
    Payment *p;
    if (fp == NULL)
        return;
    while (1)
    {
        p = malloc(sizeof(Payment));
        if (p == NULL)
        {
            fclose(fp);
            return;
        }
        if (fscanf(fp, "%20[^|]|%d|%f|%f|%15[^|]|%31[^|]|%31[^\n]\n",
                   p->studentID, &p->semester, &p->amount, &p->paidAmount,
                   p->status, p->dueDate, p->paidDate) != 7)
        {
            free(p);
            break;
        }
        appendPayment(p);
    }
    fclose(fp);
}

void savePayments(void)
{
    FILE *fp = fopen("data/payments.txt", "w");
    Payment *t = paymentHead;
    if (fp == NULL)
    {
        printError("Unable to save payments.");
        return;
    }
    while (t != NULL)
    {
        fprintf(fp, "%s|%d|%.2f|%.2f|%s|%s|%s\n",
                t->studentID, t->semester, t->amount, t->paidAmount,
                t->status, t->dueDate,
                t->paidDate[0] == '\0' ? "-" : t->paidDate);
        t = t->nxt;
    }
    fclose(fp);
}

void freePayments(void)
{
    list_free_all((void **)&paymentHead, free, offsetof(Payment, nxt));
}

int isFeeCleared(const char *studentID, int semester)
{
    Payment *p = findPayment(studentID, semester);
    if (p == NULL)
        return 0; /* No payment record means fee not cleared */
    if (strcmp(p->status, "PAID") == 0)
        return 1;
    if (p->paidAmount >= p->amount && p->amount > 0.0f)
        return 1;
    return 0;
}

static void updateStudentFeeCleared(const char *studentID, int cleared)
{
    Student *s = findStudentByID(studentID);
    if (s != NULL)
        s->feeCleared = cleared;
}

void recordPayment(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    if (s == NULL)
    {
        printError("Student not found.");
        return;
    }

    int semester = s->currentSemester;
    Payment *existing = findPayment(studentID, semester);
    if (existing != NULL && strcmp(existing->status, "PAID") == 0)
    {
        printInfo("Fee for this semester is already marked PAID.");
        return;
    }

    float amount = 5000.0f; /* Default flat registration fee per semester */
    if (existing == NULL)
    {
        existing = malloc(sizeof(Payment));
        if (existing == NULL)
        {
            printError("Memory allocation failed.");
            return;
        }
        strcpy(existing->studentID, studentID);
        existing->semester = semester;
        existing->amount = amount;
        existing->paidAmount = 0.0f;
        strcpy(existing->status, "PENDING");
        strcpy(existing->dueDate, "");
        strcpy(existing->paidDate, "");
        appendPayment(existing);
    }

    char bar[160], buf[64];
    ui_format_bar(bar, sizeof(bar), existing->paidAmount, existing->amount, 18);
    ui_card_begin("Record Payment");
    snprintf(buf, sizeof(buf), "%s (%s)", studentID, s->name);
    ui_card_kv("Student", buf);
    snprintf(buf, sizeof(buf), "Semester %d", semester);
    ui_card_kv("Semester", buf);
    snprintf(buf, sizeof(buf), "%.2f BDT", existing->amount);
    ui_card_kv("Fee Due", buf);
    ui_card_linef("%s%-20s%s : %.2f BDT  %s",
                  ui_c(C_GRAY), "Already Paid", ui_c(C_RESET), existing->paidAmount, bar);
    snprintf(buf, sizeof(buf), "%.2f BDT", existing->amount - existing->paidAmount);
    ui_card_kv("Balance", buf);
    ui_card_kv_badge("Current Status", existing->status);
    ui_card_end();

    float pay = readFloat("Enter amount to pay: ");
    if (pay < 0.0f)
    {
        printError("Amount cannot be negative.");
        return;
    }

    existing->paidAmount += pay;
    if (existing->paidAmount >= existing->amount)
    {
        strcpy(existing->status, "PAID");
        readToken("Enter paid date (or -): ", existing->paidDate, 31);
        if (strcmp(existing->paidDate, "-") == 0)
            existing->paidDate[0] = '\0';
        updateStudentFeeCleared(studentID, 1);
        printSuccess("Fee fully paid. Status: PAID.");
    }
    else
    {
        strcpy(existing->status, "PARTIAL");
        updateStudentFeeCleared(studentID, 0);
        printSuccess("Partial payment recorded. Status: PARTIAL.");
    }
    savePayments();
    saveStudents();
}

void viewPaymentHistory(const char *studentID)
{
    Payment *p = paymentHead;
    Student *s = findStudentByID(studentID);
    int found = 0;

    if (s != NULL)
    {
        Payment *cur = findPayment(studentID, s->currentSemester);
        char bar[160];
        float due = cur ? cur->amount : 5000.0f;
        float paid = cur ? cur->paidAmount : 0.0f;
        int pct = due > 0.0f ? (int)((paid * 100.0f) / due + 0.5f) : 0;
        if (pct > 100) pct = 100;
        ui_format_bar(bar, sizeof(bar), paid, due, 18);

        ui_card_begin("Current Semester Fee Summary");
        ui_card_linef("Fee Due     : %.2f BDT", due);
        ui_card_linef("Paid So Far : %.2f BDT   %s  %d%%", paid, bar, pct);
        ui_card_linef("Balance     : %.2f BDT", due - paid > 0.0f ? due - paid : 0.0f);
        ui_card_kv_badge("Clearance", s->feeCleared ? "CLEARED" : "NOT CLEARED");
        ui_card_end();
    }

    ui_card_begin("Payment History");
    ui_card_linef("%s%-6s %-10s %-10s %-10s %-10s %-12s %s%s",
                  ui_c(C_BOLD), "Sem", "Due", "Paid", "Balance", "Status", "Due Date", "Paid Date", ui_c(C_RESET));
    ui_card_divider();
    while (p != NULL)
    {
        if (strcmp(p->studentID, studentID) == 0)
        {
            ui_card_linef("%-6d %-10.2f %-10.2f %-10.2f %-19s %-12s %s",
                          p->semester, p->amount, p->paidAmount,
                          p->amount - p->paidAmount, ui_status_badge(p->status),
                          p->dueDate[0] == '\0' ? "-" : p->dueDate,
                          p->paidDate[0] == '\0' ? "-" : p->paidDate);
            found = 1;
        }
        p = p->nxt;
    }
    if (!found)
        ui_card_linef("%sNo payment records found.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void viewAllPayments(void)
{
    Payment *p = paymentHead;
    int count = 0;
    ui_card_begin("All Payment Records");
    ui_card_linef("%s%-12s %-5s %-10s %-10s %-10s %-10s %s%s",
                  ui_c(C_BOLD), "StudentID", "Sem", "Due", "Paid", "Balance", "Status", "Due Date", ui_c(C_RESET));
    ui_card_divider();
    while (p != NULL)
    {
        ui_card_linef("%-12s %-5d %-10.2f %-10.2f %-10.2f %-19s %s",
                      p->studentID, p->semester, p->amount, p->paidAmount,
                      p->amount - p->paidAmount, ui_status_badge(p->status),
                      p->dueDate[0] == '\0' ? "-" : p->dueDate);
        count++;
        p = p->nxt;
    }
    if (count == 0)
        ui_card_linef("%sNo payment records found.%s", ui_c(C_GRAY), ui_c(C_RESET));
    else
    {
        ui_card_divider();
        ui_card_linef("Total records: %d", count);
    }
    ui_card_end();
}

void adminManagePayments(void)
{
    int choice;
    char studentID[21];
    static const MenuItem pay_items[] = {
        {1, "Record Payment for a Student", NULL},
        {2, "View Payment History of a Student", NULL},
        {3, "View All Payment Records", NULL},
        {4, "Mark Fee Cleared / Uncleared (Manual)", NULL},
        {0, "Back", NULL},
    };
    while (1)
    {
        ui_clear();
        ui_banner("MANAGE STUDENT FEES / PAYMENTS", "Admin > Payments", "Semester Fee: 5000.00", "");
        choice = ui_menu_single("Payment Operations", pay_items, 5);
        if (choice == 0)
            return;

        if (choice == 1)
        {
            readToken("Enter Student ID: ", studentID, 20);
            recordPayment(studentID);
            ui_pause();
        }
        else if (choice == 2)
        {
            readToken("Enter Student ID: ", studentID, 20);
            viewPaymentHistory(studentID);
            ui_pause();
        }
        else if (choice == 3)
        {
            viewAllPayments();
            ui_pause();
        }
        else if (choice == 4)
        {
            int cleared;
            readToken("Enter Student ID: ", studentID, 20);
            Student *s = findStudentByID(studentID);
            if (s == NULL)
            {
                printError("Student not found.");
                ui_pause();
                continue;
            }
            ui_info("Current feeCleared for %s: %s", s->studentID,
                    s->feeCleared ? "CLEARED (1)" : "NOT CLEARED (0)");
            cleared = readInt("Set feeCleared (1 = cleared, 0 = not cleared): ");
            if (cleared != 0 && cleared != 1)
            {
                printError("Invalid value. Use 0 or 1.");
                ui_pause();
                continue;
            }
            s->feeCleared = cleared;
            saveStudents();
            printSuccess("Student fee status updated.");
            ui_pause();
        }
        else
        {
            printError("Invalid choice.");
            ui_pause();
        }
    }
}
