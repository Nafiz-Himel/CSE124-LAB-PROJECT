#include "../include/payment.h"
#include "../include/types.h"
#include "../include/utils.h"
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

    printf("\n--- Record Payment ---\n");
    printf("Student: %s (%s)\n", studentID, s->name);
    printf("Semester: %d\n", semester);
    printf("Fee Due: %.2f\n", existing->amount);
    printf("Already Paid: %.2f\n", existing->paidAmount);
    printf("Balance: %.2f\n", existing->amount - existing->paidAmount);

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
    int found = 0;
    printf("\n--- Payment History for %s ---\n", studentID);
    printf("%-10s %-10s %-10s %-12s %-10s %-16s %s\n",
           "Semester", "Due", "Paid", "Balance", "Status", "Due Date", "Paid Date");
    while (p != NULL)
    {
        if (strcmp(p->studentID, studentID) == 0)
        {
            printf("%-10d %-10.2f %-10.2f %-12.2f %-10s %-16s %s\n",
                   p->semester, p->amount, p->paidAmount,
                   p->amount - p->paidAmount, p->status,
                   p->dueDate[0] == '\0' ? "-" : p->dueDate,
                   p->paidDate[0] == '\0' ? "-" : p->paidDate);
            found = 1;
        }
        p = p->nxt;
    }
    if (!found)
        printInfo("No payment records found.");
}

void viewAllPayments(void)
{
    Payment *p = paymentHead;
    int count = 0;
    printf("\n--- All Payment Records ---\n");
    printf("%-12s %-10s %-10s %-12s %-10s %-16s %s\n",
           "StudentID", "Semester", "Due", "Paid", "Balance", "Status", "Due Date");
    while (p != NULL)
    {
        printf("%-12s %-10d %-10.2f %-10.2f %-12.2f %-10s %-16s\n",
               p->studentID, p->semester, p->amount, p->paidAmount,
               p->amount - p->paidAmount, p->status,
               p->dueDate[0] == '\0' ? "-" : p->dueDate);
        count++;
        p = p->nxt;
    }
    if (count == 0)
        printInfo("No payment records found.");
    else
        printf("\nTotal records: %d\n", count);
}

void adminManagePayments(void)
{
    int choice;
    char studentID[21];
    while (1)
    {
        printf("\n--- Manage Student Fees / Payments ---\n");
        printf("1. Record Payment for a Student\n");
        printf("2. View Payment History of a Student\n");
        printf("3. View All Payment Records\n");
        printf("4. Mark Fee Cleared / Uncleared (Manual)\n");
        printf("0. Back\n");
        choice = readInt("Enter choice: ");
        if (choice == 0)
            return;

        if (choice == 1)
        {
            readToken("Enter Student ID: ", studentID, 20);
            recordPayment(studentID);
        }
        else if (choice == 2)
        {
            readToken("Enter Student ID: ", studentID, 20);
            viewPaymentHistory(studentID);
        }
        else if (choice == 3)
        {
            viewAllPayments();
        }
        else if (choice == 4)
        {
            int cleared;
            readToken("Enter Student ID: ", studentID, 20);
            Student *s = findStudentByID(studentID);
            if (s == NULL)
            {
                printError("Student not found.");
                continue;
            }
            printf("Current feeCleared: %d\n", s->feeCleared);
            cleared = readInt("Set feeCleared (1 = cleared, 0 = not cleared): ");
            if (cleared != 0 && cleared != 1)
            {
                printError("Invalid value. Use 0 or 1.");
                continue;
            }
            s->feeCleared = cleared;
            saveStudents();
            printSuccess("Student fee status updated.");
        }
        else
        {
            printError("Invalid choice.");
        }
    }
}
