#include "../include/reports.h"
#include "../include/types.h"
#include "../include/dept_batch_section.h"
#include "../include/course.h"
#include "../include/registration.h"
#include "../include/section.h"
#include "../include/grades.h"
#include "../include/utils.h"
#include "../include/ui.h"
#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

static char g_report_buffer[131072];
static size_t g_report_length = 0;
static char g_report_title[128];

static void report_buffer_reset(const char *title)
{
    g_report_length = 0;
    g_report_buffer[0] = '\0';
    snprintf(g_report_title, sizeof(g_report_title), "%s", title ? title : "Report");
}

static void report_buffer_append(const char *text)
{
    size_t len;
    if (text == NULL)
        return;
    len = strlen(text);
    if (g_report_length + len + 1 >= sizeof(g_report_buffer))
        len = sizeof(g_report_buffer) - g_report_length - 1;
    if (len > 0)
    {
        memcpy(g_report_buffer + g_report_length, text, len);
        g_report_length += len;
        g_report_buffer[g_report_length] = '\0';
    }
}

static void report_display_buffer(void)
{
    const char *p = g_report_buffer;
    char line[128];

    ui_card_begin(g_report_title);
    while (*p != '\0')
    {
        const char *nl = strchr(p, '\n');
        size_t len = (nl != NULL) ? (size_t)(nl - p) : strlen(p);
        size_t offset = 0;

        if (len == 0)
            ui_card_line("");
        while (offset < len)
        {
            size_t chunk = len - offset;
            if (chunk > 76)
                chunk = 76;
            memcpy(line, p + offset, chunk);
            line[chunk] = '\0';
            ui_card_line(line);
            offset += chunk;
        }
        if (nl == NULL)
            break;
        p = nl + 1;
    }
    ui_card_end();
}

void exportReport(const char *name)
{
    char filename[256];
    FILE *src;
    FILE *dst;
    int ch;
    if (name == NULL || name[0] == '\0')
    {
        printError("Invalid export name.");
        return;
    }
    snprintf(filename, sizeof(filename), "reports/%s.txt", name);
    ensureReportsDir();
    src = fopen("reports/last_report.txt", "r");
    if (src == NULL)
    {
        printError("No report generated yet.");
        return;
    }
    dst = fopen(filename, "w");
    if (dst == NULL)
    {
        printError("Unable to export report.");
        fclose(src);
        return;
    }
    while ((ch = fgetc(src)) != EOF)
        fputc(ch, dst);
    fclose(src);
    fclose(dst);
    ui_success("Report exported to %s", filename);
}

FILE *openReport(const char *title)
{
    FILE *fp;
    MKDIR("reports");
    fp = fopen("reports/last_report.txt", "w");
    if (fp == NULL)
    {
        printError("Unable to create report file.");
        return NULL;
    }
    report_buffer_reset(title);
    fprintf(fp, "========== %s ==========\n", title);
    return fp;
}

void closeReport(FILE *fp)
{
    if (fp != NULL)
        fclose(fp);
    if (g_report_buffer[0] != '\0')
        report_display_buffer();
    g_report_length = 0;
    g_report_buffer[0] = '\0';
}

void out(FILE *fp, const char *text)
{
    if (text == NULL)
        return;
    if (fp)
        fprintf(fp, "%s", text);
    report_buffer_append(text);
}

void reportSystemSummary()
{
    FILE *fp = openReport("SYSTEM SUMMARY REPORT");
    char buf[512];
    int adminCount = 0, studentCount = 0, advisorCount = 0;
    int assigned = 0, unassigned = 0;
    Admin *a = adminHead;
    Student *s = studentHead;
    Advisor *ad = advisorHead;
    if (!fp)
        return;
    while (a)
    {
        adminCount++;
        a = a->nxt;
    }
    while (s)
    {
        studentCount++;
        if (s->advisorID[0] == '\0')
            unassigned++;
        else
            assigned++;
        s = s->nxt;
    }
    while (ad)
    {
        advisorCount++;
        ad = ad->nxt;
    }

    snprintf(buf, sizeof(buf), "Total Admins: %d\n", adminCount);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Total Students: %d\n", studentCount);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Total Advisors: %d\n", advisorCount);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Assigned Students: %d\n", assigned);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Unassigned Students: %d\n", unassigned);
    out(fp, buf);
    if (advisorCount > 0)
    {
        snprintf(buf, sizeof(buf), "Average Students/Advisor: %.2f\n", (float)assigned / advisorCount);
        out(fp, buf);
    }

    out(fp, "------------------------------------------------------------\n");
    out(fp, "Advisor Workload Snapshot:\n");
    ad = advisorHead;
    while (ad)
    {
        int count = 0;
        s = studentHead;
        while (s)
        {
            if (strcmp(s->advisorID, ad->advisorID) == 0)
                count++;
            s = s->nxt;
        }
        snprintf(buf, sizeof(buf), "%s | %s | Students: %d\n", ad->advisorID, ad->name, count);
        out(fp, buf);
        ad = ad->nxt;
    }
    closeReport(fp);
}

void reportAllStudents()
{
    FILE *fp = openReport("ALL STUDENTS REPORT");
    char buf[512];
    Student *s = studentHead;
    int count = 0;
    if (!fp)
        return;
    snprintf(buf, sizeof(buf), "%-12s %-20s %-6s %-8s %-5s %-10s\n", "ID", "Name", "Batch", "Section", "Sem", "Advisor");
    out(fp, buf);
    out(fp, "------------------------------------------------------------\n");
    while (s)
    {
        snprintf(buf, sizeof(buf), "%-12s %-20.20s %-6d %-8s %-5d %-10s\n",
                 s->studentID, s->name, s->batch, s->section, s->currentSemester,
                 s->advisorID[0] == '\0' ? "-" : s->advisorID);
        out(fp, buf);
        count++;
        s = s->nxt;
    }
    snprintf(buf, sizeof(buf), "Total Students: %d\n", count);
    out(fp, buf);
    closeReport(fp);
}

void reportStudentsByBatchSection()
{
    int batch;
    char section[21];
    char buf[512];
    Student *s;
    int count = 0;
    FILE *fp;
    batch = readInt("Enter Batch (0 for ALL): ");
    readToken("Enter Section (ALL for any): ", section, 20);
    fp = openReport("STUDENTS BY BATCH/SECTION REPORT");
    if (!fp)
        return;
    snprintf(buf, sizeof(buf), "Filter Batch: %d, Section: %s\n", batch, section);
    out(fp, buf);
    out(fp, "------------------------------------------------------------\n");
    s = studentHead;
    while (s)
    {
        int batchOk = (batch == 0 || s->batch == batch);
        int sectionOk = (strcmp(section, "ALL") == 0 || strcmp(s->section, section) == 0);
        if (batchOk && sectionOk)
        {
            snprintf(buf, sizeof(buf), "%-12s %-20.20s %-6d %-8s Sem:%d\n", s->studentID, s->name, s->batch, s->section, s->currentSemester);
            out(fp, buf);
            count++;
        }
        s = s->nxt;
    }
    snprintf(buf, sizeof(buf), "Total: %d\n", count);
    out(fp, buf);
    closeReport(fp);
}

void reportAdvisorWorkload()
{
    FILE *fp = openReport("ADVISOR WORKLOAD REPORT");
    char buf[512];
    Advisor *ad = advisorHead;
    int totalAdvisors = 0, totalAssigned = 0, maxLoad = -1, minLoad = -1;
    if (!fp)
        return;
    while (ad)
    {
        Student *s = studentHead;
        int count = 0;
        while (s)
        {
            if (strcmp(s->advisorID, ad->advisorID) == 0)
                count++;
            s = s->nxt;
        }
        snprintf(buf, sizeof(buf), "%-10s %-20.20s Assigned: %d\n", ad->advisorID, ad->name, count);
        out(fp, buf);
        if (minLoad == -1 || count < minLoad)
            minLoad = count;
        if (count > maxLoad)
            maxLoad = count;
        totalAdvisors++;
        totalAssigned += count;
        ad = ad->nxt;
    }
    if (totalAdvisors == 0)
    {
        out(fp, "No advisors found.\n");
        closeReport(fp);
        return;
    }
    snprintf(buf, sizeof(buf), "Total Advisors: %d\n", totalAdvisors);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Total Assigned: %d\n", totalAssigned);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Average Load: %.2f\n", (float)totalAssigned / totalAdvisors);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Min Load: %d, Max Load: %d\n", minLoad, maxLoad);
    out(fp, buf);
    closeReport(fp);
}

void reportUnassignedStudents()
{
    FILE *fp = openReport("UNASSIGNED STUDENTS REPORT");
    char buf[512];
    Student *s = studentHead;
    int count = 0;
    if (!fp)
        return;
    while (s)
    {
        if (s->advisorID[0] == '\0')
        {
            snprintf(buf, sizeof(buf), "%-12s %-20.20s %-6d\n", s->studentID, s->name, s->batch);
            out(fp, buf);
            count++;
        }
        s = s->nxt;
    }
    snprintf(buf, sizeof(buf), "Total Unassigned: %d\n", count);
    out(fp, buf);
    closeReport(fp);
}

void reportAdvisorDetail()
{
    char advisorID[51];
    char buf[512];
    Advisor *ad = advisorHead;
    Student *s;
    int count = 0;
    FILE *fp;
    readToken("Enter Advisor ID: ", advisorID, 50);
    while (ad && strcmp(ad->advisorID, advisorID) != 0)
        ad = ad->nxt;
    fp = openReport("ADVISOR DETAIL REPORT");
    if (!fp)
        return;
    if (!ad)
    {
        out(fp, "Advisor not found.\n");
        closeReport(fp);
        return;
    }
    snprintf(buf, sizeof(buf), "Advisor: %s (%s)\n", ad->advisorID, ad->name);
    out(fp, buf);
    out(fp, "------------------------------------------------------------\n");
    s = studentHead;
    while (s)
    {
        if (strcmp(s->advisorID, advisorID) == 0)
        {
            snprintf(buf, sizeof(buf), "%-12s %-20.20s %-6d %-8s Sem:%d\n", s->studentID, s->name, s->batch, s->section, s->currentSemester);
            out(fp, buf);
            count++;
        }
        s = s->nxt;
    }
    snprintf(buf, sizeof(buf), "Total Assigned Students: %d\n", count);
    out(fp, buf);
    closeReport(fp);
}

void reportCourseRegistrationSummary()
{
    FILE *fp = openReport("COURSE & REGISTRATION REPORT");
    char buf[512];
    Course *c = courseHead;
    Registration *r = registrationHead;
    int courseCount = 0, regCount = 0, waitCount = 0, dropCount = 0;
    if (!fp)
        return;
    if (c == NULL && r == NULL)
    {
        out(fp, "No course/registration data found.\n");
        closeReport(fp);
        return;
    }
    out(fp, "Courses:\n");
    while (c != NULL)
    {
        int enrolled = 0, waiting = 0;
        Section *sec = sectionHead;
        r = registrationHead;
        while (r != NULL)
        {
            if (strcmp(r->courseCode, c->code) == 0)
            {
                if (strcmp(r->status, "REGISTERED") == 0)
                    enrolled++;
                else if (strcmp(r->status, "WAITING") == 0)
                    waiting++;
            }
            r = r->nxt;
        }
        snprintf(buf, sizeof(buf), "%-10s %-20.20s Cr:%.1f Sem:%d Reg:%d Wait:%d\n",
                 c->code, c->name, c->credits, c->semester, enrolled, waiting);
        out(fp, buf);
        while (sec != NULL)
        {
            int secReg = countCourseSectionRegistrations(c->code, sec->sectionName);
            int secWait = countCourseSectionWaitlist(c->code, sec->sectionName);
            if (secReg > 0 || secWait > 0)
            {
                snprintf(buf, sizeof(buf), "  %d|%s Cap:%d Reg:%d Wait:%d\n",
                         sec->batchYear, sec->sectionName, sec->capacity, secReg, secWait);
                out(fp, buf);
            }
            sec = sec->nxt;
        }
        courseCount++;
        c = c->nxt;
    }
    r = registrationHead;
    while (r != NULL)
    {
        regCount++;
        if (strcmp(r->status, "WAITING") == 0)
            waitCount++;
        if (strcmp(r->status, "DROPPED") == 0)
            dropCount++;
        r = r->nxt;
    }
    snprintf(buf, sizeof(buf), "Total Courses: %d\n", courseCount);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Total Registration Records: %d\n", regCount);
    out(fp, buf);
    snprintf(buf, sizeof(buf), "Waiting Records: %d | Dropped Records: %d\n", waitCount, dropCount);
    out(fp, buf);
    closeReport(fp);
}

void reportSectionSummary()
{
    FILE *fp = openReport("SECTION & REQUEST REPORT");
    char buf[512];
    Section *s = sectionHead;
    SectionRequest *r = sectionRequestHead;
    int secCount = 0, reqCount = 0, pending = 0;
    if (!fp)
        return;
    out(fp, "Sections:\n");
    while (s != NULL)
    {
        int filled = countStudentsInSection(s->batchYear, s->sectionName);
        snprintf(buf, sizeof(buf), "%d | %s | Cap:%d | Filled:%d\n", s->batchYear, s->sectionName, s->capacity, filled);
        out(fp, buf);
        secCount++;
        s = s->nxt;
    }
    out(fp, "Section Requests:\n");
    while (r != NULL)
    {
        snprintf(buf, sizeof(buf), "%s | %s | Pref:%s | Alt:%s | %s\n", r->requestID, r->studentID, r->preferredSection, r->alternativeSection[0] == '\0' ? "-" : r->alternativeSection, r->status);
        out(fp, buf);
        reqCount++;
        if (strcmp(r->status, "PENDING") == 0 || strcmp(r->status, "ALT_OFFERED") == 0)
            pending++;
        r = r->nxt;
    }
    snprintf(buf, sizeof(buf), "Total Sections: %d | Total Requests: %d | Pending: %d\n", secCount, reqCount, pending);
    out(fp, buf);
    closeReport(fp);
}

void reportRegistrationHistory()
{
    FILE *fp = openReport("REGISTRATION HISTORY REPORT");
    char buf[512];
    HistoryNode *h = historyTop;
    int count = 0;
    if (!fp)
        return;
    while (h != NULL)
    {
        snprintf(buf, sizeof(buf), "%s | %s | %s | %s\n", h->studentID, h->action, h->courseCode, h->section);
        out(fp, buf);
        count++;
        h = h->nxt;
    }
    if (count == 0)
        out(fp, "No history records found.\n");
    else
    {
        snprintf(buf, sizeof(buf), "Total History Records: %d\n", count);
        out(fp, buf);
    }
    closeReport(fp);
}

static void writeStudentAcademicReport(FILE *fp, const Student *student)
{
    char buf[512];
    GradeRecord *grade = gradeHead;
    Registration *registration = registrationHead;
    RegistrationRequest *request = registrationRequestHead;
    SectionRequest *sectionRequest = sectionRequestHead;
    int found;
    int semester;

    snprintf(buf, sizeof(buf), "\nStudent: %s | %s\nBatch: %d | Section: %s | Current Semester: %d\n",
             student->studentID, student->name, student->batch,
             student->section[0] == '\0' ? "-" : student->section,
             student->currentSemester);
    out(fp, buf);

    out(fp, "\nCourse Results:\n");
    out(fp, "Code       Course                            Sem  Try  Grade Points Credits\n");
    found = 0;
    while (grade != NULL)
    {
        if (strcmp(grade->studentID, student->studentID) == 0)
        {
            Course *course = findCourse(grade->courseCode);
            if (course == NULL)
            {
                out(fp, "A grade record references a missing course.\n");
                grade = grade->nxt;
                continue;
            }
            snprintf(buf, sizeof(buf), "%-10s %-34.34s %-4d %-4d %-5s %-6.2f %-6.1f\n",
                     grade->courseCode, course->name, grade->semester, grade->attempt,
                     grade->letterGrade, gradePointFromLetter(grade->letterGrade),
                     course->credits);
            out(fp, buf);
            found = 1;
        }
        grade = grade->nxt;
    }
    if (!found)
        out(fp, "No grade records found.\n");

    out(fp, "\nSemester GPA:\n");
    out(fp, "Semester Courses Credits SGPA\n");
    found = 0;
    for (semester = 1; semester <= 12; semester++)
    {
        float gpa, credits;
        int courseCount;
        if (calculateSemesterGPA(student->studentID, semester, &gpa, &credits, &courseCount))
        {
            snprintf(buf, sizeof(buf), "%-8d %-7d %-7.1f %.2f\n",
                     semester, courseCount, credits, gpa);
            out(fp, buf);
            found = 1;
        }
    }
    if (!found)
        out(fp, "No semester GPA available.\n");
    else
    {
        float cgpa, credits;
        int courseCount;
        if (calculateCumulativeGPA(student->studentID, &cgpa, &credits, &courseCount))
        {
            snprintf(buf, sizeof(buf), "Overall CGPA: %.2f (%d courses, %.1f credits)\n",
                     cgpa, courseCount, credits);
            out(fp, buf);
        }
    }

    out(fp, "\nCurrent Registrations:\n");
    out(fp, "Code       Course                              Section    Credits Status\n");
    found = 0;
    while (registration != NULL)
    {
        if (strcmp(registration->studentID, student->studentID) == 0 &&
            (strcmp(registration->status, "REGISTERED") == 0 ||
             strcmp(registration->status, "WAITING") == 0))
        {
            Course *course = findCourse(registration->courseCode);
            snprintf(buf, sizeof(buf), "%-10s %-35.35s %-10s %-7.1f %s\n",
                     registration->courseCode,
                     course == NULL ? "Unknown course" : course->name,
                     registration->section,
                     course == NULL ? 0.0f : course->credits,
                     registration->status);
            out(fp, buf);
            found = 1;
        }
        registration = registration->nxt;
    }
    if (!found)
        out(fp, "No active registrations or waitlists.\n");

    out(fp, "\nRegistration Requests:\n");
    found = 0;
    while (request != NULL)
    {
        if (strcmp(request->studentID, student->studentID) == 0)
        {
            snprintf(buf, sizeof(buf), "%s | %s | Semester %d | %s\n",
                     request->requestID, request->courseCode, request->semester,
                     request->status);
            out(fp, buf);
            found = 1;
        }
        request = request->nxt;
    }
    if (!found)
        out(fp, "No registration requests.\n");

    out(fp, "\nSection Requests:\n");
    found = 0;
    while (sectionRequest != NULL)
    {
        if (strcmp(sectionRequest->studentID, student->studentID) == 0)
        {
            snprintf(buf, sizeof(buf), "%s | Preferred: %s | Alternative: %s | %s\n",
                     sectionRequest->requestID, sectionRequest->preferredSection,
                     sectionRequest->alternativeSection[0] == '\0' ? "-" : sectionRequest->alternativeSection,
                     sectionRequest->status);
            out(fp, buf);
            found = 1;
        }
        sectionRequest = sectionRequest->nxt;
    }
    if (!found)
        out(fp, "No section requests.\n");
}

void reportStudentAcademicRecord(void)
{
    char studentID[21];
    Student *student;
    FILE *fp;

    readToken("Enter Student ID: ", studentID, 20);
    student = findStudentByID(studentID);
    if (student == NULL)
    {
        printError("Student not found.");
        return;
    }
    fp = openReport("STUDENT ACADEMIC REPORT");
    if (fp == NULL)
        return;
    writeStudentAcademicReport(fp, student);
    closeReport(fp);
}

int viewAdvisorStudentAcademicReport(const char *advisorID)
{
    char studentID[21];
    Student *student;
    FILE *fp;

    readToken("Enter assigned Student ID: ", studentID, 20);
    student = findStudentByID(studentID);
    if (student == NULL)
    {
        printError("Student not found.");
        return 0;
    }
    if (strcmp(student->advisorID, advisorID) != 0)
    {
        printError("You can only view reports for your assigned students.");
        return 0;
    }
    fp = openReport("ASSIGNED STUDENT ACADEMIC REPORT");
    if (fp == NULL)
        return 0;
    writeStudentAcademicReport(fp, student);
    closeReport(fp);
    return 1;
}

static int viewAdvisorAssignedStudentSummary(const char *advisorID)
{
    FILE *fp = openReport("ASSIGNED STUDENTS' ACADEMIC SUMMARY");
    Student *student = studentHead;
    char buf[256];
    int count = 0;

    if (fp == NULL)
        return 0;
    out(fp, "Student ID   Name                 Sem  SGPA   CGPA\n");
    while (student != NULL)
    {
        if (strcmp(student->advisorID, advisorID) == 0)
        {
            float semesterGpa;
            float cumulativeGpa;
            float credits;
            int courseCount;
            char sgpaText[16];
            char cgpaText[16];
            int hasSemesterGpa = calculateSemesterGPA(
                student->studentID, student->currentSemester,
                &semesterGpa, &credits, &courseCount);
            int hasCumulativeGpa = calculateCumulativeGPA(
                student->studentID, &cumulativeGpa, &credits, &courseCount);

            if (hasSemesterGpa)
                snprintf(sgpaText, sizeof(sgpaText), "%.2f", semesterGpa);
            else
                strcpy(sgpaText, "N/A");
            if (hasCumulativeGpa)
                snprintf(cgpaText, sizeof(cgpaText), "%.2f", cumulativeGpa);
            else
                strcpy(cgpaText, "N/A");
            snprintf(buf, sizeof(buf), "%-12s %-20.20s %3d  %-6s %-6s\n",
                     student->studentID, student->name,
                     student->currentSemester, sgpaText, cgpaText);
            out(fp, buf);
            count++;
        }
        student = student->nxt;
    }
    if (count == 0)
        out(fp, "No assigned students found.\n");
    snprintf(buf, sizeof(buf), "Total Assigned Students: %d\n", count);
    out(fp, buf);
    closeReport(fp);
    return 1;
}

static int viewAdvisorRegistrationAndRequestReport(const char *advisorID)
{
    FILE *fp = openReport("ASSIGNED STUDENTS' REGISTRATION & REQUEST REPORT");
    Student *student = studentHead;
    char buf[512];
    int assignedCount = 0;

    if (fp == NULL)
        return 0;
    while (student != NULL)
    {
        if (strcmp(student->advisorID, advisorID) == 0)
        {
            Registration *registration = registrationHead;
            RegistrationRequest *registrationRequest = registrationRequestHead;
            SectionRequest *sectionRequest = sectionRequestHead;
            int foundRegistration = 0;
            int foundRegistrationRequest = 0;
            int foundSectionRequest = 0;

            snprintf(buf, sizeof(buf), "\nStudent: %s | %s\n",
                     student->studentID, student->name);
            out(fp, buf);
            out(fp, "Active Registrations and Waitlists:\n");
            while (registration != NULL)
            {
                if (strcmp(registration->studentID, student->studentID) == 0 &&
                    (strcmp(registration->status, "REGISTERED") == 0 ||
                     strcmp(registration->status, "WAITING") == 0))
                {
                    snprintf(buf, sizeof(buf), "  %s | Section: %s | Status: %s\n",
                             registration->courseCode, registration->section,
                             registration->status);
                    out(fp, buf);
                    foundRegistration = 1;
                }
                registration = registration->nxt;
            }
            if (!foundRegistration)
                out(fp, "  No active registrations or waitlists.\n");

            out(fp, "Registration Requests:\n");
            while (registrationRequest != NULL)
            {
                if (strcmp(registrationRequest->studentID, student->studentID) == 0)
                {
                    snprintf(buf, sizeof(buf), "  %s | %s | Semester %d | Status: %s\n",
                             registrationRequest->requestID,
                             registrationRequest->courseCode,
                             registrationRequest->semester,
                             registrationRequest->status);
                    out(fp, buf);
                    foundRegistrationRequest = 1;
                }
                registrationRequest = registrationRequest->nxt;
            }
            if (!foundRegistrationRequest)
                out(fp, "  No registration requests.\n");

            out(fp, "Section Requests and Offers:\n");
            while (sectionRequest != NULL)
            {
                if (strcmp(sectionRequest->studentID, student->studentID) == 0)
                {
                    snprintf(buf, sizeof(buf),
                             "  %s | Preferred: %s | Alternative: %s | Status: %s\n",
                             sectionRequest->requestID,
                             sectionRequest->preferredSection,
                             sectionRequest->alternativeSection[0] == '\0'
                                 ? "-"
                                 : sectionRequest->alternativeSection,
                             sectionRequest->status);
                    out(fp, buf);
                    foundSectionRequest = 1;
                }
                sectionRequest = sectionRequest->nxt;
            }
            if (!foundSectionRequest)
                out(fp, "  No section requests or offers.\n");

            assignedCount++;
        }
        student = student->nxt;
    }
    if (assignedCount == 0)
        out(fp, "No assigned students found.\n");
    closeReport(fp);
    return 1;
}

void viewAdvisorReports(const char *advisorID)
{
    static const MenuItem advisor_report_items[] = {
        {1, "Assigned Student Academic Report", NULL},
        {2, "Assigned Students' Academic Summary", NULL},
        {3, "Registration & Section Request Report", NULL},
        {4, "Export Last Report", NULL},
        {0, "Back", NULL},
    };
    int choice;
    int lastAdvisorReportAvailable = 0;

    while (1)
    {
        choice = ui_menu_single("Advisor Reports", advisor_report_items, 5);

        switch (choice)
        {
        case 1:
            lastAdvisorReportAvailable = viewAdvisorStudentAcademicReport(advisorID);
            break;
        case 2:
            lastAdvisorReportAvailable =
                viewAdvisorAssignedStudentSummary(advisorID);
            break;
        case 3:
            lastAdvisorReportAvailable =
                viewAdvisorRegistrationAndRequestReport(advisorID);
            break;
        case 4:
            if (!lastAdvisorReportAvailable)
            {
                printError("Generate an advisor report before exporting.");
                break;
            }
            {
                char name[101];
                readLine("Enter export file name (without .txt): ", name, sizeof(name));
                exportReport(name);
            }
            break;
        case 0:
            return;
        default:
            printError("Invalid choice!");
        }
    }
}

void viewStudentAcademicReport(const char *studentID)
{
    Student *student = findStudentByID(studentID);
    FILE *fp;
    if (student == NULL)
    {
        printError("Student not found.");
        return;
    }
    fp = openReport("MY ACADEMIC REPORT");
    if (fp == NULL)
        return;
    writeStudentAcademicReport(fp, student);
    closeReport(fp);
}

void viewReports()
{
    static const MenuItem report_items[] = {
        {1, "System Summary", NULL},
        {2, "All Students", NULL},
        {3, "Students by Batch/Section", NULL},
        {4, "Advisor Workload", NULL},
        {5, "Unassigned Students", NULL},
        {6, "Advisor Detail", NULL},
        {7, "Course/Registration Summary", NULL},
        {8, "Section & Request Summary", NULL},
        {9, "Registration History", NULL},
        {10, "Student Academic Report", NULL},
        {11, "Export Last Report", NULL},
        {0, "Back", NULL},
    };
    int choice;
    while (1)
    {
        choice = ui_menu_single("Reports", report_items, 12);

        switch (choice)
        {
        case 1:
            reportSystemSummary();
            break;
        case 2:
            reportAllStudents();
            break;
        case 3:
            reportStudentsByBatchSection();
            break;
        case 4:
            reportAdvisorWorkload();
            break;
        case 5:
            reportUnassignedStudents();
            break;
        case 6:
            reportAdvisorDetail();
            break;
        case 7:
            reportCourseRegistrationSummary();
            break;
        case 8:
            reportSectionSummary();
            break;
        case 9:
            reportRegistrationHistory();
            break;
        case 10:
            reportStudentAcademicRecord();
            break;
        case 11:
        {
            char name[101];
            readLine("Enter export file name (without .txt): ", name, sizeof(name));
            exportReport(name);
            break;
        }
        case 0:
            return;
        default:
            printError("Invalid choice!");
        }
    }
}
