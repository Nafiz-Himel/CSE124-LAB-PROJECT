#include "../include/section.h"
#include "../include/types.h"
#include "../include/dept_batch_section.h"
#include "../include/registration.h"
#include "../include/list.h"
#include "../include/utils.h"
#include "../include/ui.h"

SectionRequest *sectionRequestHead = NULL;

static int match_section_request_by_id(const void *node, const void *key)
{
    return strcmp(((const SectionRequest *)node)->requestID, (const char *)key) == 0;
}

static int match_section_request_student_status(const void *node, const void *key)
{
    const SectionRequest *r = (const SectionRequest *)node;
    const char **k = (const char **)key;
    return strcmp(r->studentID, k[0]) == 0 &&
           (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "ALT_OFFERED") == 0);
}

SectionRequest *findPendingSectionRequestByStudent(const char *studentID)
{
    const char *key[1] = { studentID };
    return list_find(sectionRequestHead, match_section_request_student_status, key, offsetof(SectionRequest, nxt));
}

SectionRequest *findSectionRequestByID(const char *requestID)
{
    return list_find(sectionRequestHead, match_section_request_by_id, requestID, offsetof(SectionRequest, nxt));
}

void loadSectionRequests()
{
    FILE *fp = fopen("data/section_requests.txt", "r");
    SectionRequest *r;
    if (fp == NULL) return;
    while (1)
    {
        r = malloc(sizeof(SectionRequest));
        if (r == NULL) { fclose(fp); return; }
        if (fscanf(fp, "%20[^|]|%20[^|]|%d|%20[^|]|%20[^|]|%20[^\n]\n",
                   r->requestID, r->studentID, &r->batch,
                   r->preferredSection, r->alternativeSection, r->status) != 6)
        {
            free(r);
            break;
        }
        if (strcmp(r->alternativeSection, "-") == 0) r->alternativeSection[0] = '\0';
        list_append((void **)&sectionRequestHead, r, offsetof(SectionRequest, nxt));
    }
    fclose(fp);
}

void saveSectionRequests()
{
    FILE *fp = fopen("data/section_requests.txt", "w");
    SectionRequest *t = sectionRequestHead;
    if (fp == NULL) { printError("Unable to save section requests."); return; }
    while (t != NULL)
    {
        fprintf(fp, "%s|%s|%d|%s|%s|%s\n",
                t->requestID, t->studentID, t->batch,
                t->preferredSection,
                t->alternativeSection[0] == '\0' ? "-" : t->alternativeSection,
                t->status);
        t = t->nxt;
    }
    fclose(fp);
}

void freeSectionRequests()
{
    list_free_all((void **)&sectionRequestHead, free, offsetof(SectionRequest, nxt));
}

void viewAvailableSectionsForStudent(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    Section *sec;
    int found = 0;
    char title[64];
    if (s == NULL) { printError("Student not found."); return; }
    snprintf(title, sizeof(title), "Available Sections - Batch %d", s->batch);
    ui_card_begin(title);
    ui_card_linef("%s%-10s %-6s %-8s %-7s %-24s %-6s%s",
                  ui_c(C_BOLD), "Section", "Cap", "Filled", "Avail", "Occupancy", "Status", ui_c(C_RESET));
    ui_card_divider();
    sec = sectionHead;
    while (sec != NULL)
    {
        if (sec->batchYear == s->batch)
        {
            int filled = countStudentsInSection(sec->batchYear, sec->sectionName);
            int avail = sec->capacity - filled;
            int pct = sec->capacity > 0 ? (filled * 100) / sec->capacity : 0;
            const char *st = (filled >= sec->capacity) ? "FULL" : ((avail <= 5) ? "LOW" : "OPEN");
            char bar[160];
            ui_format_bar(bar, sizeof(bar), (float)filled, (float)sec->capacity, 16);
            ui_card_linef("%-10s %-6d %-8d %-7d %s %3d%%  %s",
                          sec->sectionName, sec->capacity, filled, avail, bar, pct,
                          ui_status_badge(st));
            found = 1;
        }
        sec = sec->nxt;
    }
    if (!found) ui_card_linef("%sNo sections found for your batch.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

int nextSectionRequestSeq(const char *prefix)
{
    SectionRequest *r = sectionRequestHead;
    int maxSeq = 0;
    int pLen = (int)strlen(prefix);
    while (r != NULL)
    {
        if (strncmp(r->requestID, prefix, pLen) == 0)
        {
            int n = atoi(r->requestID + pLen);
            if (n > maxSeq) maxSeq = n;
        }
        r = r->nxt;
    }
    return maxSeq + 1;
}

void submitSectionPreferences(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    Section *sec;
    SectionRequest *r;
    char pref[21];
    if (s == NULL) { printError("Student not found."); return; }
    if (!s->feeCleared)
    {
        printError("Registration fee not cleared for this semester. Please clear your fee with the admin before requesting a section.");
        return;
    }
    if (!studentHasAdvisor(studentID))
    {
        printError("No advisor assigned to you. Ask an admin to assign one first.");
        return;
    }
    if (s->section[0] != '\0')
    {
        printInfo("You already have an allocated section. Use Request Section Change.");
        return;
    }
    if (findPendingSectionRequestByStudent(studentID) != NULL)
    {
        printInfo("You already have a pending section request.");
        return;
    }
    viewAvailableSectionsForStudent(studentID);
    readToken("Enter preferred section name: ", pref, 20);
    sec = findSection(s->batch, pref);
    if (sec == NULL) { printError("Section not found for your batch."); return; }
    r = malloc(sizeof(SectionRequest));
    if (r == NULL) { printError("Memory allocation failed."); return; }
    snprintf(r->requestID, sizeof(r->requestID), "SR%04d", nextSectionRequestSeq("SR"));
    strcpy(r->studentID, studentID);
    r->batch = s->batch;
    strcpy(r->preferredSection, pref);
    r->alternativeSection[0] = '\0';
    strcpy(r->status, "PENDING");
    list_append((void **)&sectionRequestHead, r, offsetof(SectionRequest, nxt));
    saveSectionRequests();
    pushHistory(studentID, "SEC_REQ", "-", pref);
    saveHistory();
    printSuccess("Section request submitted. Waiting for advisor approval.");
}

void viewSectionRequestStatus(const char *studentID)
{
    SectionRequest *r = sectionRequestHead;
    int found = 0;
    Student *s = findStudentByID(studentID);
    ui_card_begin("Section Request Status");
    if (s != NULL)
    {
        ui_card_kv("Current Section", s->section[0] == '\0' ? "Not allocated" : s->section);
        ui_card_divider();
    }
    ui_card_linef("%s%-12s %-14s %-14s %-15s%s",
                  ui_c(C_BOLD), "Request ID", "Preferred", "Alternative", "Status", ui_c(C_RESET));
    ui_card_divider();
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0)
        {
            ui_card_linef("%-12s %-14s %-14s %s",
                          r->requestID, r->preferredSection,
                          r->alternativeSection[0] == '\0' ? "-" : r->alternativeSection,
                          ui_status_badge(r->status));
            found = 1;
        }
        r = r->nxt;
    }
    if (!found) ui_card_linef("%sNo section requests found.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void respondToAlternativeSection(const char *studentID)
{
    SectionRequest *r = findPendingSectionRequestByStudent(studentID);
    if (r == NULL || strcmp(r->status, "ALT_OFFERED") != 0)
    {
        printInfo("No alternative section offer pending.");
        return;
    }
    ui_card_begin("Alternative Section Offer");
    ui_card_kv("Request ID", r->requestID);
    ui_card_kv("Preferred Section", r->preferredSection);
    ui_card_kv("Offered Section", r->alternativeSection);
    ui_card_kv_badge("Status", r->status);
    ui_card_end();
    if (confirmYesNo("Accept alternative section? (Y/N): "))
    {
        Student *s = findStudentByID(studentID);
        Section *sec = findSection(r->batch, r->alternativeSection);
        if (s == NULL || sec == NULL || s->batch != r->batch)
        {
            printError("Unable to process alternative section.");
            return;
        }
        if (!s->feeCleared)
        {
            printError("Registration fee not cleared. Cannot accept a section.");
            return;
        }
        if (strcmp(s->section, r->alternativeSection) == 0)
        {
            printError("You are already allocated to that section.");
            return;
        }
        if (countStudentsInSection(r->batch, r->alternativeSection) >= sec->capacity)
        {
            printError("Alternative section is now full.");
            return;
        }
        strcpy(s->section, r->alternativeSection);
        strcpy(r->status, "APPROVED");
        saveStudents();
        saveSectionRequests();
        pushHistory(studentID, "SEC_ALT_ACC", "-", r->alternativeSection);
        saveHistory();
        printSuccess("Alternative section accepted and allocated.");
    }
    else
    {
        strcpy(r->status, "REJECTED");
        saveSectionRequests();
        pushHistory(studentID, "SEC_ALT_REJ", "-", r->alternativeSection);
        saveHistory();
        printInfo("Alternative section rejected.");
    }
}

void requestSectionChange(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    SectionRequest *r;
    char pref[21];
    if (s == NULL) { printError("Student not found."); return; }
    if (!s->feeCleared)
    {
        printError("Registration fee not cleared for this semester. Please clear your fee with the admin before requesting a section.");
        return;
    }
    if (!studentHasAdvisor(studentID))
    {
        printError("No advisor assigned to you. Ask an admin to assign one first.");
        return;
    }
    if (s->section[0] == '\0') { printInfo("No current section allocated. Submit section preference first."); return; }
    if (findPendingSectionRequestByStudent(studentID) != NULL) { printInfo("You already have a pending request."); return; }
    viewAvailableSectionsForStudent(studentID);
    readToken("Enter requested new section: ", pref, 20);
    if (strcmp(pref, s->section) == 0) { printError("Requested section is same as current section."); return; }
    if (findSection(s->batch, pref) == NULL) { printError("Section not found."); return; }
    r = malloc(sizeof(SectionRequest));
    if (r == NULL) { printError("Memory allocation failed."); return; }
    snprintf(r->requestID, sizeof(r->requestID), "SC%04d", nextSectionRequestSeq("SC"));
    strcpy(r->studentID, studentID);
    r->batch = s->batch;
    strcpy(r->preferredSection, pref);
    r->alternativeSection[0] = '\0';
    strcpy(r->status, "PENDING");
    list_append((void **)&sectionRequestHead, r, offsetof(SectionRequest, nxt));
    saveSectionRequests();
    pushHistory(studentID, "SEC_CHG_REQ", "-", pref);
    saveHistory();
    printSuccess("Section change request submitted.");
}

void viewSectionChangeStatus(const char *studentID)
{
    viewSectionRequestStatus(studentID);
}

static int isSectionRequestForAdvisor(const SectionRequest *r, const char *advisorID)
{
    Student *s = findStudentByID(r->studentID);
    return s != NULL && strcmp(s->advisorID, advisorID) == 0;
}

void manageSectionRequestsForAdvisor(const char *advisorID)
{
    int choice;
    static const MenuItem sec_req_items[] = {
        {1, "View Pending Requests", NULL},
        {2, "Approve Request", NULL},
        {3, "Reject Request", NULL},
        {4, "Offer Alternative Section", NULL},
        {0, "Back", NULL},
    };
    while (1)
    {
        ui_clear();
        ui_banner("MANAGE SECTION REQUESTS", "Advisor > Section Requests", advisorID, "");
        choice = ui_menu_single("Section Request Actions", sec_req_items, 5);
        if (choice == 0) return;
        if (choice == 1)
        {
            SectionRequest *r = sectionRequestHead;
            int found = 0;
            ui_card_begin("Active Section Requests");
            ui_card_linef("%s%-10s %-13s %-6s %-10s %-10s %-12s%s",
                          ui_c(C_BOLD), "Req ID", "Student", "Batch", "Pref", "Alt", "Status", ui_c(C_RESET));
            ui_card_divider();
            while (r != NULL)
            {
                if ((strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "ALT_OFFERED") == 0) &&
                    isSectionRequestForAdvisor(r, advisorID))
                {
                    ui_card_linef("%-10s %-13s %-6d %-10s %-10s %s",
                                  r->requestID, r->studentID, r->batch,
                                  r->preferredSection,
                                  r->alternativeSection[0] == '\0' ? "-" : r->alternativeSection,
                                  ui_status_badge(r->status));
                    found = 1;
                }
                r = r->nxt;
            }
            if (!found) ui_card_linef("%sNo pending section requests.%s", ui_c(C_GRAY), ui_c(C_RESET));
            ui_card_end();
            ui_pause();
        }
        else if (choice == 2)
        {
            char reqID[21];
            SectionRequest *r;
            Student *s;
            Section *sec;
            readToken("Enter Request ID: ", reqID, 20);
            r = findSectionRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); ui_pause(); continue; }
            if (!isSectionRequestForAdvisor(r, advisorID))
            {
                printError("Section request is not for your assigned student.");
                ui_pause();
                continue;
            }
            if (strcmp(r->status, "PENDING") != 0) { printError("Request is not pending."); ui_pause(); continue; }
            s = findStudentByID(r->studentID);
            if (s == NULL) { printError("Student not found."); ui_pause(); continue; }
            if (s->batch != r->batch) { printError("Student batch no longer matches this request."); ui_pause(); continue; }
            if (!s->feeCleared)
            {
                printError("Student fee is not cleared. Cannot assign a section.");
                ui_pause();
                continue;
            }
            if (strcmp(s->section, r->preferredSection) == 0)
            {
                printError("Student is already allocated to the requested section.");
                ui_pause();
                continue;
            }
            sec = findSection(r->batch, r->preferredSection);
            if (sec == NULL) { printError("Preferred section no longer exists."); ui_pause(); continue; }
            if (countStudentsInSection(r->batch, r->preferredSection) >= sec->capacity)
            {
                printError("Preferred section is full. Offer alternative instead.");
                ui_pause();
                continue;
            }
            strcpy(s->section, r->preferredSection);
            strcpy(r->status, "APPROVED");
            saveStudents();
            saveSectionRequests();
            pushHistory(r->studentID, "SEC_APPROVE", "-", r->preferredSection);
            saveHistory();
            printSuccess("Section request approved.");
            ui_pause();
        }
        else if (choice == 3)
        {
            char reqID[21];
            SectionRequest *r;
            readToken("Enter Request ID: ", reqID, 20);
            r = findSectionRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); ui_pause(); continue; }
            if (!isSectionRequestForAdvisor(r, advisorID))
            {
                printError("Section request is not for your assigned student.");
                ui_pause();
                continue;
            }
            if (strcmp(r->status, "PENDING") != 0 && strcmp(r->status, "ALT_OFFERED") != 0) { printError("Request is not active."); ui_pause(); continue; }
            strcpy(r->status, "REJECTED");
            saveSectionRequests();
            pushHistory(r->studentID, "SEC_REJECT", "-", r->preferredSection);
            saveHistory();
            printSuccess("Section request rejected.");
            ui_pause();
        }
        else if (choice == 4)
        {
            char reqID[21], alt[21];
            SectionRequest *r;
            Student *s;
            Section *sec;
            readToken("Enter Request ID: ", reqID, 20);
            r = findSectionRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); ui_pause(); continue; }
            if (!isSectionRequestForAdvisor(r, advisorID))
            {
                printError("Section request is not for your assigned student.");
                ui_pause();
                continue;
            }
            if (strcmp(r->status, "PENDING") != 0) { printError("Request is not pending."); ui_pause(); continue; }
            s = findStudentByID(r->studentID);
            if (s == NULL) { printError("Student not found."); ui_pause(); continue; }
            if (s->batch != r->batch) { printError("Student batch no longer matches this request."); ui_pause(); continue; }
            readToken("Enter alternative section: ", alt, 20);
            if (strcmp(alt, r->preferredSection) == 0 || strcmp(alt, s->section) == 0)
            {
                printError("Alternative section must differ from the preferred and current section.");
                ui_pause();
                continue;
            }
            sec = findSection(r->batch, alt);
            if (sec == NULL) { printError("Alternative section not found."); ui_pause(); continue; }
            if (countStudentsInSection(r->batch, alt) >= sec->capacity) { printError("Alternative section is full."); ui_pause(); continue; }
            strcpy(r->alternativeSection, alt);
            strcpy(r->status, "ALT_OFFERED");
            saveSectionRequests();
            pushHistory(r->studentID, "SEC_ALT", "-", alt);
            saveHistory();
            printSuccess("Alternative section offered.");
            ui_pause();
        }
        else
        {
            printError("Invalid choice.");
            ui_pause();
        }
    }
}
