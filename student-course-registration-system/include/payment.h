#ifndef PAYMENT_H
#define PAYMENT_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct Payment
{
    char studentID[21];
    int    semester;
    float  amount;      /* Total fee due for the semester */
    float  paidAmount;  /* Amount paid so far */
    char   status[16];  /* PENDING / PARTIAL / PAID */
    char   dueDate[32];
    char   paidDate[32];
    struct Payment *nxt;
} Payment;

extern Payment *paymentHead;

void loadPayments(void);
void savePayments(void);
void freePayments(void);

void recordPayment(const char *studentID);
void viewPaymentHistory(const char *studentID);
void viewAllPayments(void);
int  isFeeCleared(const char *studentID, int semester);
void adminManagePayments(void);

#endif
