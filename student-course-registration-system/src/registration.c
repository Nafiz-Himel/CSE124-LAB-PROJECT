#include "../include/registration.h"
#include "../include/types.h"
#include "../include/course.h"
#include "../include/dept_batch_section.h"
#include "../include/section.h"
#include "../include/payment.h"
#include "../include/list.h"
#include "../include/utils.h"
#include "../include/ui.h"

Registration *registrationHead = NULL;
WaitQueue *waitQueueHead = NULL;
HistoryNode *historyTop = NULL;
RegistrationRequest *registrationRequestHead = NULL;

static int waitlistPosition(const char *courseCode, const char *section, const char *studentID)
{
    WaitQueue *q = waitQueueHead;
    while (q != NULL)
    {
        if (strcmp(q->courseCode, courseCode) == 0 && strcmp(q->section, section) == 0)
        {
            WaitNode *n = q->front;
            int position = 1;
            while (n != NULL)
            {
                if (strcmp(n->studentID, studentID) == 0)
                    return position;
                position++;
                n = n->nxt;
            }
        }
        q = q->nxt;
    }
    return 0;
}

static int match_waitqueue_by_course_section(const void *node, const void *key)
{
    const WaitQueue *q = (const WaitQueue *)node;
    const char **k = (const char **)key;
    return strcmp(q->courseCode, k[0]) == 0 && strcmp(q->section, k[1]) == 0;
}

static int match_registration_request_by_id(const void *node, const void *key)
{
    return strcmp(((const RegistrationRequest *)node)->requestID, (const char *)key) == 0;
}

static void appendRegistration(Registration *r)
{
    list_append((void **)&registrationHead, r, offsetof(Registration, nxt));
}

static WaitQueue *getOrCreateQueue(const char *courseCode, const char *section)
{
    const char *key[2] = { courseCode, section };
    WaitQueue *q = list_find(waitQueueHead, match_waitqueue_by_course_section, key, offsetof(WaitQueue, nxt));
    if (q != NULL) return q;
    q = malloc(sizeof(WaitQueue));
    if (q == NULL) return NULL;
    strcpy(q->courseCode, courseCode);
    strcpy(q->section, section);
    q->front = q->rear = NULL;
    q->nxt = waitQueueHead;
    waitQueueHead = q;
    return q;
}

static RegistrationRequest *findRegistrationRequestByID(const char *requestID)
{
    return list_find(registrationRequestHead, match_registration_request_by_id, requestID, offsetof(RegistrationRequest, nxt));
}

static int match_registration_request_pending(const void *node, const void *key)
{
    const RegistrationRequest *r = (const RegistrationRequest *)node;
    const char **k = (const char **)key;
    return strcmp(r->studentID, k[0]) == 0 &&
           strcmp(r->courseCode, k[1]) == 0 &&
           (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0);
}

static int hasPendingRegistrationRequest(const char *studentID, const char *courseCode)
{
    const char *key[2] = { studentID, courseCode };
    return list_find(registrationRequestHead, match_registration_request_pending, key, offsetof(RegistrationRequest, nxt)) != NULL;
}

static int nextRegistrationRequestSeq(void)
{
    RegistrationRequest *r = registrationRequestHead;
    int maxSeq = 0;
    while (r != NULL)
    {
        if (strncmp(r->requestID, "RR", 2) == 0)
        {
            int n = atoi(r->requestID + 2);
            if (n > maxSeq) maxSeq = n;
        }
        r = r->nxt;
    }
    return maxSeq + 1;
}

void pushHistory(const char *studentID, const char *action, const char *courseCode, const char *section)
{
    HistoryNode *n = malloc(sizeof(HistoryNode));
    if (n == NULL) return;
    strcpy(n->studentID, studentID);
    strcpy(n->action, action);
    strcpy(n->courseCode, (courseCode == NULL || courseCode[0] == '\0') ? "-" : courseCode);
    strcpy(n->section, (section == NULL || section[0] == '\0') ? "-" : section);
    n->nxt = historyTop;
    historyTop = n;
}

int enqueueWait(const char *courseCode, const char *section, const char *studentID)
{
    WaitQueue *q = getOrCreateQueue(courseCode, section);
    WaitNode *n;
    if (q == NULL)
    {
        printError("Unable to allocate waitlist queue.");
        return 0;
    }
    n = malloc(sizeof(WaitNode));
    if (n == NULL)
    {
        printError("Memory allocation failed.");
        return 0;
    }
    strcpy(n->studentID, studentID);
    strcpy(n->courseCode, courseCode);
    strcpy(n->section, section);
    n->nxt = NULL;
    if (q->rear == NULL) q->front = q->rear = n;
    else { q->rear->nxt = n; q->rear = n; }
    return 1;
}

int dequeueWait(const char *courseCode, const char *section, char *studentIDOut)
{
    WaitQueue *q = waitQueueHead;
    WaitNode *n;
    while (q != NULL)
    {
        if (strcmp(q->courseCode, courseCode) == 0 && strcmp(q->section, section) == 0) break;
        q = q->nxt;
    }
    if (q == NULL || q->front == NULL) return 0;
    n = q->front;
    strcpy(studentIDOut, n->studentID);
    q->front = n->nxt;
    if (q->front == NULL) q->rear = NULL;
    free(n);
    return 1;
}

int countCourseRegistrations(const char *courseCode)
{
    Registration *r = registrationHead;
    int count = 0;
    while (r != NULL)
    {
        if (strcmp(r->courseCode, courseCode) == 0 && strcmp(r->status, "REGISTERED") == 0) count++;
        r = r->nxt;
    }
    return count;
}

int countCourseSectionRegistrations(const char *courseCode, const char *section)
{
    Registration *r = registrationHead;
    int count = 0;
    while (r != NULL)
    {
        if (strcmp(r->courseCode, courseCode) == 0 && strcmp(r->section, section) == 0 &&
            strcmp(r->status, "REGISTERED") == 0) count++;
        r = r->nxt;
    }
    return count;
}

int countCourseSectionWaitlist(const char *courseCode, const char *section)
{
    WaitQueue *q = waitQueueHead;
    int count = 0;
    while (q != NULL)
    {
        if (strcmp(q->courseCode, courseCode) == 0 && strcmp(q->section, section) == 0)
        {
            WaitNode *n = q->front;
            while (n != NULL) { count++; n = n->nxt; }
            return count;
        }
        q = q->nxt;
    }
    return count;
}

int isStudentRegistered(const char *studentID, const char *courseCode)
{
    Registration *r = registrationHead;
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 && strcmp(r->courseCode, courseCode) == 0 &&
            (strcmp(r->status, "REGISTERED") == 0 || strcmp(r->status, "WAITING") == 0)) return 1;
        r = r->nxt;
    }
    return 0;
}

float countRegisteredCredits(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    Registration *r = registrationHead;
    float total = 0.0f;
    if (s == NULL) return total;
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 &&
            (strcmp(r->status, "REGISTERED") == 0 || strcmp(r->status, "WAITING") == 0))
        {
            Course *c = findCourse(r->courseCode);
            if (c != NULL && c->semester == s->currentSemester) total += c->credits;
        }
        r = r->nxt;
    }
    return total;
}

float countPendingCredits(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    RegistrationRequest *r = registrationRequestHead;
    float total = 0.0f;
    if (s == NULL) return total;
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 && r->semester == s->currentSemester &&
            (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0))
        {
            Course *c = findCourse(r->courseCode);
            if (c != NULL && c->semester == s->currentSemester) total += c->credits;
        }
        r = r->nxt;
    }
    return total;
}

static float countPendingCreditsExcept(const char *studentID, const RegistrationRequest *excluded)
{
    Student *s = findStudentByID(studentID);
    RegistrationRequest *r = registrationRequestHead;
    float total = 0.0f;
    if (s == NULL) return total;
    while (r != NULL)
    {
        if (r != excluded && strcmp(r->studentID, studentID) == 0 &&
            r->semester == s->currentSemester &&
            (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0))
        {
            Course *c = findCourse(r->courseCode);
            if (c != NULL && c->semester == s->currentSemester) total += c->credits;
        }
        r = r->nxt;
    }
    return total;
}

int validateRegistrationEligibility(const char *studentID, const char *courseCode,
                                    const char *section,
                                    int includePending, int checkCapacity,
                                    char *errorOut, size_t errorSize)
{
    Student *s = findStudentByID(studentID);
    Course *c;
    Section *sec;
    if (s == NULL)
    {
        snprintf(errorOut, errorSize, "Student not found.");
        return 0;
    }
    c = findCourse(courseCode);
    if (c == NULL)
    {
        snprintf(errorOut, errorSize, "Course not found.");
        return 0;
    }
    if (s->section[0] == '\0')
    {
        snprintf(errorOut, errorSize, "No home section allocated.");
        return 0;
    }
    sec = (section != NULL && section[0] != '\0') ? findSection(s->batch, section) : findSection(s->batch, s->section);
    if (sec == NULL)
    {
        snprintf(errorOut, errorSize, "Section not found for your batch.");
        return 0;
    }
    if (isStudentRegistered(studentID, courseCode))
    {
        snprintf(errorOut, errorSize, "Already registered or waiting for this course.");
        return 0;
    }
    if (includePending && hasPendingRegistrationRequest(studentID, courseCode))
    {
        snprintf(errorOut, errorSize, "Registration request already pending.");
        return 0;
    }
    if (!isCourseEligibleForSemester(courseCode, s->currentSemester))
    {
        snprintf(errorOut, errorSize, "Course is not offered in semester %d.", s->currentSemester);
        return 0;
    }
    if (!hasPrerequisitesSatisfied(studentID, courseCode))
    {
        snprintf(errorOut, errorSize, "Prerequisite courses not satisfied.");
        return 0;
    }
    if (countRegisteredCredits(studentID) + (includePending ? countPendingCredits(studentID) : 0.0f) + c->credits > 18.0f)
    {
        snprintf(errorOut, errorSize, "Credit limit exceeded (max 18).");
        return 0;
    }
    if (checkCapacity && countCourseSectionRegistrations(courseCode, sec->sectionName) >= sec->capacity)
    {
        snprintf(errorOut, errorSize, "Preferred section is full.");
        return 0;
    }
    return 1;
}

static int validatePendingRequestCreditLimit(const RegistrationRequest *request,
                                            char *errorOut, size_t errorSize)
{
    Course *course = findCourse(request->courseCode);
    if (course == NULL)
    {
        snprintf(errorOut, errorSize, "Course not found.");
        return 0;
    }
    if (countRegisteredCredits(request->studentID) +
        countPendingCreditsExcept(request->studentID, request) + course->credits > 18.0f)
    {
        snprintf(errorOut, errorSize, "Credit limit exceeded (max 18).");
        return 0;
    }
    return 1;
}

void loadRegistrations()
{
    FILE *fp = fopen("data/registrations.txt", "r");
    Registration *r;
    if (fp == NULL) return;
    while (1)
    {
        r = malloc(sizeof(Registration));
        if (r == NULL) { fclose(fp); return; }
        if (fscanf(fp, "%20[^|]|%20[^|]|%20[^|]|%20[^\n]\n",
                   r->studentID, r->courseCode, r->section, r->status) != 4)
        { free(r); break; }
        appendRegistration(r);
    }
    fclose(fp);
}

void saveRegistrations()
{
    FILE *fp = fopen("data/registrations.txt", "w");
    Registration *t = registrationHead;
    if (fp == NULL) { printError("Unable to save registrations."); return; }
    while (t != NULL)
    {
        fprintf(fp, "%s|%s|%s|%s\n", t->studentID, t->courseCode, t->section, t->status);
        t = t->nxt;
    }
    fclose(fp);
}

void loadWaitlists()
{
    FILE *fp = fopen("data/waitlists.txt", "r");
    char sid[21], code[21], section[21];
    if (fp == NULL) return;
    while (fscanf(fp, "%20[^|]|%20[^|]|%20[^\n]\n", sid, code, section) == 3)
    {
        if (!enqueueWait(code, section, sid))
        {
            fclose(fp);
            return;
        }
    }
    fclose(fp);
}

void saveWaitlists()
{
    FILE *fp = fopen("data/waitlists.txt", "w");
    WaitQueue *q = waitQueueHead;
    if (fp == NULL) { printError("Unable to save waitlists."); return; }
    while (q != NULL)
    {
        WaitNode *n = q->front;
        while (n != NULL)
        {
            fprintf(fp, "%s|%s|%s\n", n->studentID, n->courseCode, n->section);
            n = n->nxt;
        }
        q = q->nxt;
    }
    fclose(fp);
}

void loadHistory()
{
    FILE *fp = fopen("data/history.txt", "r");
    char sid[21], action[21], code[21], section[21];
    HistoryNode *head = NULL, *tail = NULL;
    if (fp == NULL) return;
    while (fscanf(fp, "%20[^|]|%20[^|]|%20[^|]|%20[^\n]\n",
                  sid, action, code, section) == 4)
    {
        HistoryNode *n = malloc(sizeof(HistoryNode));
        if (n == NULL) break;
        strcpy(n->studentID, sid);
        strcpy(n->action, action);
        strcpy(n->courseCode, code);
        strcpy(n->section, section);
        n->nxt = NULL;
        if (head == NULL) head = tail = n;
        else { tail->nxt = n; tail = n; }
    }
    fclose(fp);
    while (head != NULL)
    {
        HistoryNode *next = head->nxt;
        head->nxt = historyTop;
        historyTop = head;
        head = next;
    }
}

void saveHistory()
{
    FILE *fp = fopen("data/history.txt", "w");
    HistoryNode *rev = NULL, *t = historyTop, *n;
    if (fp == NULL) { printError("Unable to save history."); return; }
    while (t != NULL) { n = t->nxt; t->nxt = rev; rev = t; t = n; }
    t = rev;
    while (t != NULL)
    {
        fprintf(fp, "%s|%s|%s|%s\n", t->studentID, t->action, t->courseCode, t->section);
        t = t->nxt;
    }
    t = rev;
    rev = NULL;
    while (t != NULL) { n = t->nxt; t->nxt = rev; rev = t; t = n; }
    historyTop = rev;
    fclose(fp);
}

void loadRegistrationRequests()
{
    FILE *fp = fopen("data/registration_requests.txt", "r");
    RegistrationRequest *r;
    if (fp == NULL) return;
    while (1)
    {
        r = malloc(sizeof(RegistrationRequest));
        if (r == NULL) { fclose(fp); return; }
        if (fscanf(fp, "%20[^|]|%20[^|]|%20[^|]|%100[^|]|%d|%20[^|]|%20[^|]|%20[^|]|%20[^\n]\n",
                   r->requestID, r->studentID, r->courseCode, r->courseTitle, &r->semester,
                   r->preferredSection, r->advisorSuggestedSection, r->studentResponse, r->status) != 9)
        { free(r); break; }
        if (strcmp(r->advisorSuggestedSection, "-") == 0) r->advisorSuggestedSection[0] = '\0';
        if (strcmp(r->studentResponse, "-") == 0) r->studentResponse[0] = '\0';
        r->nxt = NULL;
        if (registrationRequestHead == NULL) registrationRequestHead = r;
        else
        {
            RegistrationRequest *t = registrationRequestHead;
            while (t->nxt != NULL) t = t->nxt;
            t->nxt = r;
        }
    }
    fclose(fp);
}

void saveRegistrationRequests()
{
    FILE *fp = fopen("data/registration_requests.txt", "w");
    RegistrationRequest *t = registrationRequestHead;
    if (fp == NULL) { printError("Unable to save registration requests."); return; }
    while (t != NULL)
    {
        fprintf(fp, "%s|%s|%s|%s|%d|%s|%s|%s|%s\n",
                t->requestID, t->studentID, t->courseCode, t->courseTitle, t->semester,
                t->preferredSection,
                t->advisorSuggestedSection[0] == '\0' ? "-" : t->advisorSuggestedSection,
                t->studentResponse[0] == '\0' ? "-" : t->studentResponse,
                t->status);
        t = t->nxt;
    }
    fclose(fp);
}

static void free_waitqueue(void *node)
{
    WaitQueue *q = (WaitQueue *)node;
    WaitNode *n = q->front;
    while (n != NULL)
    {
        WaitNode *next = n->nxt;
        free(n);
        n = next;
    }
    free(q);
}

void freeRegistrations()
{
    list_free_all((void **)&registrationHead, free, offsetof(Registration, nxt));
}

void freeWaitlists()
{
    list_free_all((void **)&waitQueueHead, free_waitqueue, offsetof(WaitQueue, nxt));
}

void freeHistory()
{
    list_free_all((void **)&historyTop, free, offsetof(HistoryNode, nxt));
}

void freeRegistrationRequests()
{
    list_free_all((void **)&registrationRequestHead, free, offsetof(RegistrationRequest, nxt));
}

int countCourseWaitlist(const char *courseCode)
{
    WaitQueue *q = waitQueueHead;
    int count = 0;
    while (q != NULL)
    {
        if (strcmp(q->courseCode, courseCode) == 0)
        {
            WaitNode *n = q->front;
            while (n != NULL) { count++; n = n->nxt; }
        }
        q = q->nxt;
    }
    return count;
}

static Registration *createRegistration(const char *studentID, const char *courseCode,
                                        const char *section, const char *status)
{
    Registration *r = malloc(sizeof(Registration));
    if (r == NULL) { printError("Memory allocation failed."); return NULL; }
    strcpy(r->studentID, studentID);
    strcpy(r->courseCode, courseCode);
    strcpy(r->section, section);
    strcpy(r->status, status);
    appendRegistration(r);
    return r;
}

static int match_registration_ptr(const void *node, const void *key)
{
    return node == key;
}

static void removeRegistrationRecord(Registration *target)
{
    list_delete((void **)&registrationHead, match_registration_ptr, target, free, offsetof(Registration, nxt));
}

void registerCourseForStudent(const char *studentID)
{
    char code[21], err[256];
    Student *s = findStudentByID(studentID);
    Section *sec;
    Registration *registration;
    if (s == NULL) { printError("Student not found."); return; }
    readToken("Enter Course Code: ", code, 20);
    if (!validateRegistrationEligibility(studentID, code, NULL, 1, 0, err, sizeof(err)))
    {
        printError(err);
        return;
    }
    sec = findSection(s->batch, s->section);
    if (sec == NULL) { printError("Home section not found for your batch."); return; }
    if (countCourseSectionRegistrations(code, s->section) >= sec->capacity)
    {
        registration = createRegistration(studentID, code, s->section, "WAITING");
        if (registration == NULL) return;
        if (!enqueueWait(code, s->section, studentID))
        {
            removeRegistrationRecord(registration);
            return;
        }
        saveWaitlists();
        pushHistory(studentID, "WAIT", code, s->section);
        printInfo("Section full. Added to waiting list.");
    }
    else
    {
        if (createRegistration(studentID, code, s->section, "REGISTERED") == NULL) return;
        pushHistory(studentID, "REGISTER", code, s->section);
        printSuccess("Course registered.");
    }
    saveRegistrations();
    saveHistory();
}

void submitRegistrationRequest(const char *studentID)
{
    char code[21], pref[21], err[256];
    Student *s = findStudentByID(studentID);
    Course *c;
    RegistrationRequest *r;
    Section *sec;
    if (s == NULL) { printError("Student not found."); return; }
    if (!studentHasAdvisor(studentID))
    {
        printError("No advisor assigned to you. Ask an admin to assign one first.");
        return;
    }
    if (!s->feeCleared)
    {
        printError("Registration fee not cleared for this semester. Please clear your fee with the admin before submitting a registration request.");
        return;
    }
    if (s->section[0] == '\0')
    {
        printError("No home section allocated. Submit a section request first.");
        return;
    }
    viewAvailableCoursesForSemester(studentID);
    readToken("Enter Course Code: ", code, 20);
    c = findCourse(code);
    if (c == NULL) { printError("Course not found."); return; }
    if (!isCourseEligibleForSemester(code, s->currentSemester))
    {
        printError("Course is not offered in your current semester.");
        return;
    }
    if (!hasPrerequisitesSatisfied(studentID, code))
    {
        printError("You must satisfy the prerequisite course(s) before requesting this course.");
        return;
    }
    if (isStudentRegistered(studentID, code))
    {
        printError("Already registered or waiting for this course.");
        return;
    }
    if (hasPendingRegistrationRequest(studentID, code))
    {
        printError("You already have a pending registration request for this course.");
        return;
    }
    if (countRegisteredCredits(studentID) + countPendingCredits(studentID) + c->credits > 18.0f)
    {
        printError("Credit limit exceeded (max 18).");
        return;
    }
    ui_info("Sections for Batch %d (Course %s)", s->batch, code);
    viewAvailableSectionsForStudent(studentID);
    readToken("Enter preferred section: ", pref, 20);
    sec = findSection(s->batch, pref);
    if (sec == NULL) { printError("Section not found for your batch."); return; }
    if (!validateRegistrationEligibility(studentID, code, pref, 1, 1, err, sizeof(err)))
    {
        printError(err);
        return;
    }
    r = malloc(sizeof(RegistrationRequest));
    if (r == NULL) { printError("Memory allocation failed."); return; }
    snprintf(r->requestID, sizeof(r->requestID), "RR%04d", nextRegistrationRequestSeq());
    strcpy(r->studentID, studentID);
    strcpy(r->courseCode, code);
    snprintf(r->courseTitle, sizeof(r->courseTitle), "%s", c->name);
    r->semester = s->currentSemester;
    strcpy(r->preferredSection, pref);
    r->advisorSuggestedSection[0] = '\0';
    r->studentResponse[0] = '\0';
    strcpy(r->status, "PENDING");
    list_append((void **)&registrationRequestHead, r, offsetof(RegistrationRequest, nxt));
    saveRegistrationRequests();
    pushHistory(studentID, "REG_REQ", code, pref);
    saveHistory();
    printSuccess("Registration request submitted. Waiting for advisor approval.");
}

void viewRegistrationRequestStatus(const char *studentID)
{
    RegistrationRequest *r = registrationRequestHead;
    int found = 0;

    ui_card_begin("Registration Requests");
    ui_card_linef("%s%-8s %-9s %-18s %-3s %-7s %-7s %-6s %s%s",
                  ui_c(C_BOLD), "ReqID", "Course", "Title", "Sem", "Pref",
                  "AdvSug", "Resp", "Status", ui_c(C_RESET));
    ui_card_divider();
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0)
        {
            ui_card_linef("%-8s %-9s %-18.18s %-3d %-7s %-7s %-6s %s",
                          r->requestID, r->courseCode, r->courseTitle, r->semester,
                          r->preferredSection,
                          r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                          r->studentResponse[0] == '\0' ? "-" : r->studentResponse,
                          ui_status_badge(r->status));
            found = 1;
        }
        r = r->nxt;
    }
    if (!found)
        ui_card_linef("%sNo registration requests found.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void respondToAdvisorSuggestion(const char *studentID)
{
    RegistrationRequest *r = registrationRequestHead;
    int found = 0;

    ui_card_begin("Advisor Section Suggestions");
    ui_card_linef("%s%-10s %-10s %-26s %-10s %s%s",
                  ui_c(C_BOLD), "ReqID", "Course", "Title", "Preferred", "Suggested", ui_c(C_RESET));
    ui_card_divider();
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 &&
            strcmp(r->status, "SUGGESTED") == 0 &&
            r->studentResponse[0] == '\0')
        {
            ui_card_linef("%-10s %-10s %-26.26s %-10s %s",
                          r->requestID, r->courseCode, r->courseTitle,
                          r->preferredSection,
                          ui_status_badge(r->advisorSuggestedSection));
            found = 1;
        }
        r = r->nxt;
    }
    if (!found)
        ui_card_linef("%sNo advisor suggestion is pending your response.%s",
                      ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
    if (!found)
        return;
    {
        char reqID[21];
        readToken("Enter Request ID to respond: ", reqID, 20);
        r = findRegistrationRequestByID(reqID);
        if (r == NULL) { printError("Request not found."); return; }
        if (strcmp(r->studentID, studentID) != 0) { printError("This request is not yours."); return; }
        if (strcmp(r->status, "SUGGESTED") != 0) { printError("Request is not awaiting a suggestion response."); return; }
        if (r->studentResponse[0] != '\0') { printError("You have already responded to this suggestion."); return; }
    }
    if (confirmYesNo("Accept the advisor's suggested section? (Y/N): "))
    {
        strcpy(r->studentResponse, "ACCEPTED");
        pushHistory(studentID, "REG_SUG_ACC", r->courseCode, r->advisorSuggestedSection);
        saveRegistrationRequests();
        saveHistory();
        printSuccess("Suggestion accepted. Advisor will complete the registration.");
    }
    else
    {
        strcpy(r->studentResponse, "REJECTED");
        strcpy(r->status, "PENDING");
        r->advisorSuggestedSection[0] = '\0';
        pushHistory(studentID, "REG_SUG_REJ", r->courseCode, r->preferredSection);
        saveRegistrationRequests();
        saveHistory();
        printInfo("Suggestion rejected. Your request is pending with the advisor again.");
    }
}

static int isStudentForAdvisor(const char *studentID, const char *advisorID)
{
    Student *s = findStudentByID(studentID);
    return s != NULL && strcmp(s->advisorID, advisorID) == 0;
}

static int isRequestForAdvisor(const RegistrationRequest *r, const char *advisorID)
{
    return isStudentForAdvisor(r->studentID, advisorID);
}

void manageRegistrationRequestsForAdvisor(const char *advisorID)
{
    static const MenuItem request_items[] = {
        {1, "View Active Requests", NULL},
        {2, "Approve Request", NULL},
        {3, "Suggest Alternative Section", NULL},
        {4, "Complete Registration (after student accepts)", NULL},
        {5, "Reject Request", NULL},
        {0, "Back", NULL},
    };
    int choice;

    while (1)
    {
        choice = ui_menu_single("Advisor Registration Requests", request_items, 6);
        if (choice == 0) return;

        if (choice == 1)
        {
            RegistrationRequest *r = registrationRequestHead;
            int found = 0;
            ui_card_begin("Active Registration Requests");
            ui_card_linef("%s%-8s %-10s %-8s %-17s %-3s %-6s %-7s %s%s",
                          ui_c(C_BOLD), "ReqID", "Student", "Course", "Title", "Sem",
                          "Pref", "AdvSug", "Status", ui_c(C_RESET));
            ui_card_divider();
            while (r != NULL)
            {
                if ((strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0) &&
                    isRequestForAdvisor(r, advisorID))
                {
                    ui_card_linef("%-8s %-10s %-8s %-17.17s %-3d %-6s %-7s %s",
                                  r->requestID, r->studentID, r->courseCode,
                                  r->courseTitle, r->semester,
                                  r->preferredSection,
                                  r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                                  ui_status_badge(r->status));
                    found = 1;
                }
                r = r->nxt;
            }
            if (!found)
                ui_card_linef("%sNo active registration requests for your assigned students.%s",
                              ui_c(C_GRAY), ui_c(C_RESET));
            ui_card_end();
        }
        else if (choice == 2)
        {
            char reqID[21], err[256];
            RegistrationRequest *r;
            Student *s;
            Section *sec;
            readToken("Enter Request ID: ", reqID, 20);
            r = findRegistrationRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); continue; }
            if (!isRequestForAdvisor(r, advisorID)) { printError("Student is not assigned to you."); continue; }
            if (strcmp(r->status, "PENDING") != 0) { printError("Request is not pending."); continue; }
            if (!validateRegistrationEligibility(r->studentID, r->courseCode, r->preferredSection, 0, 0, err, sizeof(err)))
            {
                printError(err);
                continue;
            }
            if (!validatePendingRequestCreditLimit(r, err, sizeof(err)))
            {
                printError(err);
                continue;
            }
            s = findStudentByID(r->studentID);
            if (s == NULL) { printError("Student not found."); continue; }
            sec = findSection(s->batch, r->preferredSection);
            if (sec == NULL) { printError("Preferred section not found."); continue; }
            if (countCourseSectionRegistrations(r->courseCode, r->preferredSection) >= sec->capacity)
            {
                printError("Preferred section is full. Use option 3 to suggest an alternative section.");
                continue;
            }
            if (createRegistration(r->studentID, r->courseCode, r->preferredSection, "REGISTERED") == NULL)
                continue;
            strcpy(r->status, "COMPLETED");
            pushHistory(r->studentID, "REG_APPROVE", r->courseCode, r->preferredSection);
            saveRegistrations();
            saveRegistrationRequests();
            saveHistory();
            printSuccess("Registration approved and completed.");
        }
        else if (choice == 3)
        {
            char reqID[21], alt[21];
            RegistrationRequest *r;
            Student *s;
            Section *sec;
            readToken("Enter Request ID: ", reqID, 20);
            r = findRegistrationRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); continue; }
            if (!isRequestForAdvisor(r, advisorID)) { printError("Student is not assigned to you."); continue; }
            if (strcmp(r->status, "PENDING") != 0) { printError("Request is not pending."); continue; }
            s = findStudentByID(r->studentID);
            if (s == NULL) { printError("Student not found."); continue; }
            readToken("Enter alternative section: ", alt, 20);
            if (strcmp(alt, r->preferredSection) == 0)
            {
                printError("Alternative section must differ from preferred section.");
                continue;
            }
            sec = findSection(s->batch, alt);
            if (sec == NULL) { printError("Alternative section not found for student's batch."); continue; }
            if (countCourseSectionRegistrations(r->courseCode, alt) >= sec->capacity)
            {
                printError("Alternative section is full.");
                continue;
            }
            snprintf(r->advisorSuggestedSection, sizeof(r->advisorSuggestedSection), "%s", alt);
            strcpy(r->status, "SUGGESTED");
            r->studentResponse[0] = '\0';
            pushHistory(r->studentID, "REG_SUGGEST", r->courseCode, alt);
            saveRegistrationRequests();
            saveHistory();
            printSuccess("Alternative section suggested. Waiting for student response.");
        }
        else if (choice == 4)
        {
            char reqID[21], err[256];
            RegistrationRequest *r;
            Student *s;
            Section *sec;
            readToken("Enter Request ID: ", reqID, 20);
            r = findRegistrationRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); continue; }
            if (!isRequestForAdvisor(r, advisorID)) { printError("Student is not assigned to you."); continue; }
            if (strcmp(r->status, "SUGGESTED") != 0) { printError("Request is not awaiting completion."); continue; }
            if (strcmp(r->studentResponse, "ACCEPTED") != 0) { printError("Student has not accepted the suggestion."); continue; }
            if (!validateRegistrationEligibility(r->studentID, r->courseCode, r->advisorSuggestedSection, 0, 0, err, sizeof(err)))
            {
                printError(err);
                continue;
            }
            if (!validatePendingRequestCreditLimit(r, err, sizeof(err)))
            {
                printError(err);
                continue;
            }
            s = findStudentByID(r->studentID);
            if (s == NULL) { printError("Student not found."); continue; }
            sec = findSection(s->batch, r->advisorSuggestedSection);
            if (sec == NULL) { printError("Suggested section not found."); continue; }
            if (countCourseSectionRegistrations(r->courseCode, r->advisorSuggestedSection) >= sec->capacity)
            {
                printError("Suggested section is now full. Suggest another section.");
                continue;
            }
            if (createRegistration(r->studentID, r->courseCode, r->advisorSuggestedSection, "REGISTERED") == NULL)
                continue;
            strcpy(r->status, "COMPLETED");
            pushHistory(r->studentID, "REG_COMPLETED", r->courseCode, r->advisorSuggestedSection);
            saveRegistrations();
            saveRegistrationRequests();
            saveHistory();
            printSuccess("Registration completed in suggested section.");
        }
        else if (choice == 5)
        {
            char reqID[21];
            RegistrationRequest *r;
            readToken("Enter Request ID: ", reqID, 20);
            r = findRegistrationRequestByID(reqID);
            if (r == NULL) { printError("Request not found."); continue; }
            if (!isRequestForAdvisor(r, advisorID)) { printError("Student is not assigned to you."); continue; }
            if (strcmp(r->status, "PENDING") != 0 && strcmp(r->status, "SUGGESTED") != 0)
            { printError("Request is not active."); continue; }
            strcpy(r->status, "REJECTED");
            pushHistory(r->studentID, "REG_REJECT", r->courseCode, r->preferredSection);
            saveRegistrationRequests();
            saveHistory();
            printSuccess("Registration request rejected.");
        }
        else printError("Invalid choice.");
    }
}

void dropCourseForStudent(const char *studentID)
{
    char code[21];
    Registration *r = registrationHead;
    int wasRegistered = 0;
    readToken("Enter Course Code to drop: ", code, 20);
    while (r != NULL && !(strcmp(r->studentID, studentID) == 0 && strcmp(r->courseCode, code) == 0 &&
           (strcmp(r->status, "REGISTERED") == 0 || strcmp(r->status, "WAITING") == 0)))
    {
        r = r->nxt;
    }
    if (r == NULL) { printError("Active registration not found."); return; }

    wasRegistered = (strcmp(r->status, "REGISTERED") == 0);
    if (strcmp(r->status, "WAITING") == 0)
    {
        WaitQueue *q = waitQueueHead;
        while (q != NULL && !(strcmp(q->courseCode, r->courseCode) == 0 && strcmp(q->section, r->section) == 0))
            q = q->nxt;
        if (q != NULL)
        {
            WaitNode *wn = q->front, *wp = NULL;
            while (wn != NULL && strcmp(wn->studentID, studentID) != 0)
            {
                wp = wn;
                wn = wn->nxt;
            }
            if (wn != NULL)
            {
                if (wp != NULL) wp->nxt = wn->nxt; else q->front = wn->nxt;
                if (q->rear == wn) q->rear = wp;
                free(wn);
                saveWaitlists();
            }
        }
    }

    {
        char savedCode[21], savedSection[21];
        strcpy(savedCode, r->courseCode);
        strcpy(savedSection, r->section);
        strcpy(r->status, "DROPPED");
        pushHistory(studentID, "DROP", savedCode, savedSection);

        if (wasRegistered)
        {
            char nextID[21];
            if (dequeueWait(savedCode, savedSection, nextID))
            {
                Registration *wr = registrationHead;
                while (wr != NULL)
                {
                    if (strcmp(wr->studentID, nextID) == 0 && strcmp(wr->courseCode, savedCode) == 0 &&
                        strcmp(wr->section, savedSection) == 0 && strcmp(wr->status, "WAITING") == 0)
                    {
                        strcpy(wr->status, "REGISTERED");
                        break;
                    }
                    wr = wr->nxt;
                }
                saveRegistrations();
                saveWaitlists();
                pushHistory(nextID, "PROMOTED", savedCode, savedSection);
                saveHistory();
                ui_info("Waitlisted student %s promoted to REGISTERED.", nextID);
            }
        }
    }
    saveRegistrations();
    saveHistory();
    printSuccess("Course dropped.");
}

void viewRegisteredCoursesForStudent(const char *studentID)
{
    Registration *r = registrationHead;
    int count = 0;

    ui_card_begin("Registered Courses");
    ui_card_linef("%s%-10s %-28s %-10s %s%s",
                  ui_c(C_BOLD), "Code", "Course", "Section", "Status", ui_c(C_RESET));
    ui_card_divider();
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0)
        {
            Course *course = findCourse(r->courseCode);
            ui_card_linef("%-10s %-28.28s %-10s %s",
                          r->courseCode,
                          course == NULL ? "Unknown course" : course->name,
                          r->section, ui_status_badge(r->status));
            count++;
        }
        r = r->nxt;
    }
    if (count == 0)
        ui_card_linef("%sNo registration records.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void viewTotalCreditsForStudent(const char *studentID)
{
    float registered = countRegisteredCredits(studentID);
    float pending = countPendingCredits(studentID);
    float total = registered + pending;
    const char *warn = (total > 18.0f) ? "Over credit limit!" : NULL;

    ui_card_begin("Credit Summary");
    ui_card_linef("%-24s : %.1f cr", "Registered / Waitlisted", registered);
    ui_card_linef("%-24s : %.1f cr", "Pending / Suggested", pending);
    ui_card_linef("%-24s : %.1f / 18.0 cr", "Total Committed", total);
    ui_card_end();
    ui_print_meter_line("Credits: ", total, 18.0f, 18, "cr", warn);
}

void viewWaitingListStatusForStudent(const char *studentID)
{
    Registration *r = registrationHead;
    int found = 0;

    ui_card_begin("Waiting List Status");
    ui_card_linef("%s%-10s %-28s %-10s %-6s %s%s",
                  ui_c(C_BOLD), "Code", "Course", "Section", "Pos", "Status", ui_c(C_RESET));
    ui_card_divider();
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 && strcmp(r->status, "WAITING") == 0)
        {
            Course *course = findCourse(r->courseCode);
            ui_card_linef("%-10s %-28.28s %-10s %-6d %s",
                          r->courseCode,
                          course == NULL ? "Unknown course" : course->name,
                          r->section,
                          waitlistPosition(r->courseCode, r->section, studentID),
                          ui_status_badge(r->status));
            found = 1;
        }
        r = r->nxt;
    }
    if (!found)
        ui_card_linef("%sNo waiting list entries.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void viewRegistrationHistoryForStudent(const char *studentID)
{
    HistoryNode *h = historyTop;
    int found = 0;

    ui_card_begin("Registration History");
    ui_card_linef("%s%-14s %-10s %-10s%s",
                  ui_c(C_BOLD), "Action", "Course", "Section", ui_c(C_RESET));
    ui_card_divider();
    while (h != NULL)
    {
        if (strcmp(h->studentID, studentID) == 0)
        {
            ui_card_linef("%-14s %-10s %-10s", h->action, h->courseCode, h->section);
            found = 1;
        }
        h = h->nxt;
    }
    if (!found)
        ui_card_linef("%sNo history records.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void viewStudentRegistrationForAdvisor(const char *advisorID)
{
    char studentID[21];
    Student *s;
    readToken("Enter Student ID: ", studentID, 20);
    s = findStudentByID(studentID);
    if (s == NULL) { printError("Student not found."); return; }
    if (strcmp(s->advisorID, advisorID) != 0)
    {
        printError("You can only view registration for your assigned students.");
        return;
    }
    viewRegisteredCoursesForStudent(studentID);
}

void manageRegistrationForAdvisor(const char *advisorID)
{
    static const MenuItem registration_items[] = {
        {1, "View Assigned Students' Registrations", NULL},
        {2, "Register Student to Course (Override)", NULL},
        {3, "Drop Student from Course", NULL},
        {4, "View Assigned Students' Waitlists", NULL},
        {5, "View All Registration Requests", NULL},
        {0, "Back", NULL},
    };
    int c;
    char studentID[21];

    while (1)
    {
        c = ui_menu_single("Manage Registration", registration_items, 6);
        if (c == 1)
        {
            Registration *r = registrationHead;
            int found = 0;
            ui_card_begin("Assigned Students' Registrations");
            ui_card_linef("%s%-12s %-10s %-28s %-10s %s%s",
                          ui_c(C_BOLD), "Student", "Code", "Course", "Section",
                          "Status", ui_c(C_RESET));
            ui_card_divider();
            while (r != NULL)
            {
                if (isStudentForAdvisor(r->studentID, advisorID))
                {
                    Course *course = findCourse(r->courseCode);
                    ui_card_linef("%-12s %-10s %-28.28s %-10s %s",
                                  r->studentID, r->courseCode,
                                  course == NULL ? "Unknown course" : course->name,
                                  r->section, ui_status_badge(r->status));
                    found = 1;
                }
                r = r->nxt;
            }
            if (!found)
                ui_card_linef("%sNo registrations for your assigned students.%s",
                              ui_c(C_GRAY), ui_c(C_RESET));
            ui_card_end();
        }
        else if (c == 2)
        {
            readToken("Enter Student ID: ", studentID, 20);
            if (!studentExists(studentID)) { printError("Student not found."); continue; }
            if (!isStudentForAdvisor(studentID, advisorID)) { printError("Student is not assigned to you."); continue; }
            registerCourseForStudent(studentID);
        }
        else if (c == 3)
        {
            readToken("Enter Student ID: ", studentID, 20);
            if (!studentExists(studentID)) { printError("Student not found."); continue; }
            if (!isStudentForAdvisor(studentID, advisorID)) { printError("Student is not assigned to you."); continue; }
            dropCourseForStudent(studentID);
        }
        else if (c == 4)
        {
            WaitQueue *q = waitQueueHead;
            int found = 0;
            ui_card_begin("Assigned Students' Waitlists");
            ui_card_linef("%s%-10s %-10s %-6s %-12s%s",
                          ui_c(C_BOLD), "Course", "Section", "Pos", "Student", ui_c(C_RESET));
            ui_card_divider();
            while (q != NULL)
            {
                WaitNode *n = q->front;
                int pos = 1;
                while (n != NULL)
                {
                    if (isStudentForAdvisor(n->studentID, advisorID))
                    {
                        ui_card_linef("%-10s %-10s %-6d %-12s",
                                      q->courseCode, q->section, pos, n->studentID);
                        found = 1;
                    }
                    pos++;
                    n = n->nxt;
                }
                q = q->nxt;
            }
            if (!found)
                ui_card_linef("%sNo waitlists for your assigned students.%s",
                              ui_c(C_GRAY), ui_c(C_RESET));
            ui_card_end();
        }
        else if (c == 5)
        {
            RegistrationRequest *r = registrationRequestHead;
            int count = 0;
            ui_card_begin("All Registration Requests");
            ui_card_linef("%s%-8s %-12s %-8s %-8s %-8s %-8s%s",
                          ui_c(C_BOLD), "ReqID", "Student", "Course", "Pref",
                          "Sug", "Resp", "Status", ui_c(C_RESET));
            ui_card_divider();
            while (r != NULL)
            {
                if (isRequestForAdvisor(r, advisorID))
                {
                    ui_card_linef("%-8s %-12s %-8s %-8s %-8s %-8s %s",
                                  r->requestID, r->studentID, r->courseCode,
                                  r->preferredSection,
                                  r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                                  r->studentResponse[0] == '\0' ? "-" : r->studentResponse,
                                  ui_status_badge(r->status));
                    count++;
                }
                r = r->nxt;
            }
            if (count == 0)
                ui_card_linef("%sNo registration requests for your assigned students.%s",
                              ui_c(C_GRAY), ui_c(C_RESET));
            ui_card_divider();
            ui_card_linef("Total requests: %d", count);
            ui_card_end();
        }
        else if (c == 0) return;
        else printError("Invalid choice.");
    }
}
