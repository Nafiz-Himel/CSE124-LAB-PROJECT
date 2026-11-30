#include "../include/registration.h"
#include "../include/types.h"
#include "../include/course.h"
#include "../include/dept_batch_section.h"
#include "../include/section.h"
#include "../include/utils.h"

Registration *registrationHead = NULL;
WaitQueue *waitQueueHead = NULL;
HistoryNode *historyTop = NULL;
RegistrationRequest *registrationRequestHead = NULL;

static Student *findStudentRecord(const char *studentID)
{
    Student *s = studentHead;
    while (s != NULL && strcmp(s->studentID, studentID) != 0) s = s->nxt;
    return s;
}

static void appendRegistration(Registration *r)
{
    r->nxt = NULL;
    if (registrationHead == NULL) registrationHead = r;
    else
    {
        Registration *t = registrationHead;
        while (t->nxt != NULL) t = t->nxt;
        t->nxt = r;
    }
}

static WaitQueue *getOrCreateQueue(const char *courseCode, const char *section)
{
    WaitQueue *q = waitQueueHead;
    while (q != NULL)
    {
        if (strcmp(q->courseCode, courseCode) == 0 && strcmp(q->section, section) == 0) return q;
        q = q->nxt;
    }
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
    RegistrationRequest *r = registrationRequestHead;
    while (r != NULL)
    {
        if (strcmp(r->requestID, requestID) == 0) return r;
        r = r->nxt;
    }
    return NULL;
}

static int hasPendingRegistrationRequest(const char *studentID, const char *courseCode)
{
    RegistrationRequest *r = registrationRequestHead;
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 && strcmp(r->courseCode, courseCode) == 0 &&
            (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0)) return 1;
        r = r->nxt;
    }
    return 0;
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
    Student *s = findStudentRecord(studentID);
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
    Student *s = findStudentRecord(studentID);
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
    Student *s = findStudentRecord(studentID);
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
    Student *s = findStudentRecord(studentID);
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

void freeRegistrations()
{
    Registration *t;
    while (registrationHead != NULL) { t = registrationHead; registrationHead = registrationHead->nxt; free(t); }
}

void freeWaitlists()
{
    WaitQueue *q;
    while (waitQueueHead != NULL)
    {
        q = waitQueueHead;
        waitQueueHead = waitQueueHead->nxt;
        while (q->front != NULL)
        {
            WaitNode *n = q->front;
            q->front = n->nxt;
            free(n);
        }
        free(q);
    }
}

void freeHistory()
{
    HistoryNode *t;
    while (historyTop != NULL) { t = historyTop; historyTop = historyTop->nxt; free(t); }
}

void freeRegistrationRequests()
{
    RegistrationRequest *t;
    while (registrationRequestHead != NULL)
    {
        t = registrationRequestHead;
        registrationRequestHead = registrationRequestHead->nxt;
        free(t);
    }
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

static void removeRegistrationRecord(Registration *target)
{
    Registration *r = registrationHead;
    Registration *previous = NULL;
    while (r != NULL && r != target)
    {
        previous = r;
        r = r->nxt;
    }
    if (r == NULL) return;
    if (previous == NULL) registrationHead = r->nxt;
    else previous->nxt = r->nxt;
    free(r);
}

void registerCourseForStudent(const char *studentID)
{
    char code[21], err[256];
    Student *s = findStudentRecord(studentID);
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
    Student *s = findStudentRecord(studentID);
    Course *c;
    RegistrationRequest *r;
    Section *sec;
    if (s == NULL) { printError("Student not found."); return; }
    if (!studentHasAdvisor(studentID))
    {
        printError("No advisor assigned to you. Ask an admin to assign one first.");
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
    printf("\n--- Sections for Batch %d (Course %s) ---\n", s->batch, code);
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
    r->nxt = NULL;
    if (registrationRequestHead == NULL) registrationRequestHead = r;
    else
    {
        RegistrationRequest *t = registrationRequestHead;
        while (t->nxt != NULL) t = t->nxt;
        t->nxt = r;
    }
    saveRegistrationRequests();
    pushHistory(studentID, "REG_REQ", code, pref);
    saveHistory();
    printSuccess("Registration request submitted. Waiting for advisor approval.");
}

void viewRegistrationRequestStatus(const char *studentID)
{
    RegistrationRequest *r = registrationRequestHead;
    int found = 0;
    printf("\n--- Registration Requests ---\n");
    printf("%-10s %-10s %-32s %-8s %-8s %-12s %-10s %s\n",
           "ReqID", "Course", "Title", "Sem", "Pref", "AdvSug", "Response", "Status");
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0)
        {
            printf("%-10s %-10s %-32.32s %-8d %-8s %-12s %-10s %s\n",
                   r->requestID, r->courseCode, r->courseTitle, r->semester,
                   r->preferredSection,
                   r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                   r->studentResponse[0] == '\0' ? "-" : r->studentResponse,
                   r->status);
            found = 1;
        }
        r = r->nxt;
    }
    if (!found) printInfo("No registration requests found.");
}

void respondToAdvisorSuggestion(const char *studentID)
{
    RegistrationRequest *r = registrationRequestHead;
    int found = 0;
    printf("\n--- Advisor Section Suggestions ---\n");
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 &&
            strcmp(r->status, "SUGGESTED") == 0 &&
            r->studentResponse[0] == '\0')
        {
            printf("ReqID: %s | Course: %s (%s) | Preferred: %s | Suggested: %s\n",
                   r->requestID, r->courseCode, r->courseTitle,
                   r->preferredSection, r->advisorSuggestedSection);
            found = 1;
        }
        r = r->nxt;
    }
    if (!found)
    {
        printInfo("No advisor suggestion is pending your response.");
        return;
    }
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
    Student *s = findStudentRecord(studentID);
    return s != NULL && strcmp(s->advisorID, advisorID) == 0;
}

static int isRequestForAdvisor(const RegistrationRequest *r, const char *advisorID)
{
    return isStudentForAdvisor(r->studentID, advisorID);
}

void manageRegistrationRequestsForAdvisor(const char *advisorID)
{
    int choice;
    while (1)
    {
        printf("\n--- Advisor Registration Requests ---\n");
        printf("1. View Active Requests\n");
        printf("2. Approve Request\n");
        printf("3. Suggest Alternative Section\n");
        printf("4. Complete Registration (after student accepts)\n");
        printf("5. Reject Request\n");
        printf("0. Back\n");
        choice = readInt("Enter choice: ");
        if (choice == 0) return;

        if (choice == 1)
        {
            RegistrationRequest *r = registrationRequestHead;
            int found = 0;
            printf("%-10s %-12s %-10s %-32s %-8s %-8s %-12s %s\n",
                   "ReqID", "Student", "Course", "Title", "Sem", "Pref", "AdvSug", "Status");
            while (r != NULL)
            {
                if ((strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "SUGGESTED") == 0) &&
                    isRequestForAdvisor(r, advisorID))
                {
                    printf("%-10s %-12s %-10s %-32.32s %-8d %-8s %-12s %s\n",
                           r->requestID, r->studentID, r->courseCode, r->courseTitle, r->semester,
                           r->preferredSection,
                           r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                           r->status);
                    found = 1;
                }
                r = r->nxt;
            }
            if (!found) printInfo("No active registration requests for your assigned students.");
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
            s = findStudentRecord(r->studentID);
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
            s = findStudentRecord(r->studentID);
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
            s = findStudentRecord(r->studentID);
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

void viewAllRegistrationRequests()
{
    RegistrationRequest *r = registrationRequestHead;
    int count = 0;
    printf("\n--- All Registration Requests ---\n");
    while (r != NULL)
    {
        printf("%s | %s | %s | %s | %s | %s | %s\n",
               r->requestID, r->studentID, r->courseCode, r->preferredSection,
               r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
               r->studentResponse[0] == '\0' ? "-" : r->studentResponse, r->status);
        count++;
        r = r->nxt;
    }
    if (count == 0) printInfo("No registration requests.");
    else printf("Total requests: %d\n", count);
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
                printf("\n[INFO] Waitlisted student %s promoted to REGISTERED.\n", nextID);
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
    printf("\n--- Registered Courses ---\n");
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0)
        {
            printf("%s | %s | %s\n", r->courseCode, r->section, r->status);
            count++;
        }
        r = r->nxt;
    }
    if (count == 0) printf("No registration records.\n");
}

void viewTotalCreditsForStudent(const char *studentID)
{
    float registered = countRegisteredCredits(studentID);
    float pending = countPendingCredits(studentID);
    printf("\nRegistered/waitlisted credits: %.1f\n", registered);
    printf("Pending/suggested request credits: %.1f\n", pending);
    printf("Total committed credits: %.1f / 18\n", registered + pending);
}

void viewWaitingListStatusForStudent(const char *studentID)
{
    Registration *r = registrationHead;
    int found = 0;
    printf("\n--- Waiting List Status ---\n");
    while (r != NULL)
    {
        if (strcmp(r->studentID, studentID) == 0 && strcmp(r->status, "WAITING") == 0)
        {
            printf("%s | %s | WAITING\n", r->courseCode, r->section);
            found = 1;
        }
        r = r->nxt;
    }
    if (!found) printInfo("No waiting list entries.");
}

void viewRegistrationHistoryForStudent(const char *studentID)
{
    HistoryNode *h = historyTop;
    int found = 0;
    printf("\n--- Registration History ---\n");
    while (h != NULL)
    {
        if (strcmp(h->studentID, studentID) == 0)
        {
            printf("%s | %s | %s\n", h->action, h->courseCode, h->section);
            found = 1;
        }
        h = h->nxt;
    }
    if (!found) printInfo("No history records.");
}

void viewStudentRegistrationForAdvisor(const char *advisorID)
{
    char studentID[21];
    Student *s;
    readToken("Enter Student ID: ", studentID, 20);
    s = findStudentRecord(studentID);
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
    int c;
    char studentID[21];
    while (1)
    {
        printf("\n--- Manage Registration ---\n");
        printf("1. View Assigned Students' Registrations\n2. Register Student to Course (Override)\n");
        printf("3. Drop Student from Course\n4. View Assigned Students' Waitlists\n5. View All Registration Requests\n0. Back\n");
        c = readInt("Choice: ");
        if (c == 1)
        {
            Registration *r = registrationHead;
            int found = 0;
            while (r != NULL)
            {
                if (isStudentForAdvisor(r->studentID, advisorID))
                {
                    printf("%s | %s | %s | %s\n", r->studentID, r->courseCode, r->section, r->status);
                    found = 1;
                }
                r = r->nxt;
            }
            if (!found) printInfo("No registrations for your assigned students.");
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
            while (q != NULL)
            {
                WaitNode *n = q->front;
                int pos = 1;
                int queueFound = 0;
                while (n != NULL)
                {
                    if (isStudentForAdvisor(n->studentID, advisorID))
                    {
                        if (!queueFound)
                        {
                            printf("\n%s | %s:\n", q->courseCode, q->section);
                            queueFound = 1;
                        }
                        printf("  %d. %s\n", pos++, n->studentID);
                        found = 1;
                    }
                    n = n->nxt;
                }
                q = q->nxt;
            }
            if (!found) printInfo("No waitlists for your assigned students.");
        }
        else if (c == 5)
        {
            RegistrationRequest *r = registrationRequestHead;
            int count = 0;
            while (r != NULL)
            {
                if (isRequestForAdvisor(r, advisorID))
                {
                    printf("%s | %s | %s | %s | %s | %s | %s\n", r->requestID, r->studentID,
                           r->courseCode, r->preferredSection, r->status,
                           r->advisorSuggestedSection[0] == '\0' ? "-" : r->advisorSuggestedSection,
                           r->studentResponse[0] == '\0' ? "-" : r->studentResponse);
                    count++;
                }
                r = r->nxt;
            }
            if (count == 0) printInfo("No registration requests for your assigned students.");
            else printf("Total requests: %d\n", count);
        }
        else if (c == 0) return;
        else printError("Invalid choice.");
    }
}
