#include "../include/course.h"
#include "../include/types.h"
#include "../include/registration.h"
#include "../include/grades.h"
#include "../include/list.h"
#include "../include/utils.h"
#include "../include/ui.h"

Course *courseHead = NULL;
Prerequisite *prereqHead = NULL;

static int match_course_code(const void *node, const void *key)
{
    return strcmp(((const Course *)node)->code, (const char *)key) == 0;
}

static int match_prereq_pair(const void *node, const void *key)
{
    const Prerequisite *p = (const Prerequisite *)node;
    const char **k = (const char **)key;
    return strcmp(p->courseCode, k[0]) == 0 && strcmp(p->prereqCode, k[1]) == 0;
}

Course *findCourse(const char *code)
{
    return list_find(courseHead, match_course_code, code, offsetof(Course, nxt));
}

int isCourseEligibleForSemester(const char *courseCode, int semester)
{
    Course *c = findCourse(courseCode);
    return c != NULL && c->semester == semester;
}

int prereqExists(const char *courseCode, const char *prereqCode)
{
    const char *key[2] = { courseCode, prereqCode };
    return list_find(prereqHead, match_prereq_pair, key, offsetof(Prerequisite, nxt)) != NULL;
}

int hasPrerequisitesSatisfied(const char *studentID, const char *courseCode)
{
    Prerequisite *p = prereqHead;
    while (p)
    {
        if (strcmp(p->courseCode, courseCode) == 0)
        {
            Registration *r = registrationHead;
            int ok = 0;
            int completed = 0;
            while (r)
            {
                if (strcmp(r->studentID, studentID) == 0 &&
                    strcmp(r->courseCode, p->prereqCode) == 0)
                {
                    if (strcmp(r->status, "REGISTERED") == 0)
                    {
                        ok = 1;
                        break;
                    }
                    if (strcmp(r->status, "COMPLETED") == 0) completed = 1;
                }
                r = r->nxt;
            }
            if (!ok)
            {
                if (hasGradeRecordForCourse(studentID, p->prereqCode))
                    ok = hasPassingGrade(studentID, p->prereqCode);
                else
                    ok = completed;
            }
            if (!ok) return 0;
        }
        p = p->nxt;
    }
    return 1;
}

void loadCourses()
{
    FILE *fp = fopen("data/courses.txt", "r");
    Course *c;
    if (!fp) return;
    while (1)
    {
        c = malloc(sizeof(Course));
        if (!c) { fclose(fp); return; }
        if (fscanf(fp, "%20[^|]|%100[^|]|%f|%d\n", c->code, c->name, &c->credits, &c->semester) != 4)
        { free(c); break; }
        list_append((void **)&courseHead, c, offsetof(Course, nxt));
    }
    fclose(fp);
}

void saveCourses()
{
    FILE *fp = fopen("data/courses.txt", "w");
    Course *t = courseHead;
    if (!fp) { printError("Unable to save courses."); return; }
    while (t) { fprintf(fp, "%s|%s|%.1f|%d\n", t->code, t->name, t->credits, t->semester); t = t->nxt; }
    fclose(fp);
}

void loadPrerequisites()
{
    FILE *fp = fopen("data/prerequisites.txt", "r");
    Prerequisite *p;
    if (!fp) return;
    while (1)
    {
        p = malloc(sizeof(Prerequisite));
        if (!p) { fclose(fp); return; }
        if (fscanf(fp, "%20[^|]|%20[^\n]\n", p->courseCode, p->prereqCode) != 2) { free(p); break; }
        list_append((void **)&prereqHead, p, offsetof(Prerequisite, nxt));
    }
    fclose(fp);
}

void savePrerequisites()
{
    FILE *fp = fopen("data/prerequisites.txt", "w");
    Prerequisite *t = prereqHead;
    if (!fp) { printError("Unable to save prerequisites."); return; }
    while (t) { fprintf(fp, "%s|%s\n", t->courseCode, t->prereqCode); t = t->nxt; }
    fclose(fp);
}

void freeCourses() { list_free_all((void **)&courseHead, free, offsetof(Course, nxt)); }
void freePrerequisites() { list_free_all((void **)&prereqHead, free, offsetof(Prerequisite, nxt)); }

void addCourse()
{
    Course *c;
    char code[21];
    readToken("Enter Course Code: ", code, 20);
    if (findCourse(code)) { printError("Course already exists."); return; }
    c = malloc(sizeof(Course));
    if (c == NULL) { printError("Memory allocation failed."); return; }
    strcpy(c->code, code);
    readLine("Enter Course Name: ", c->name, sizeof(c->name));
    c->credits = readFloatRange("Enter Credits: ", 0.5f, 30.0f);
    c->semester = readIntRange("Enter Semester (1-12): ", 1, 12);
    list_append((void **)&courseHead, c, offsetof(Course, nxt));
    saveCourses();
    printSuccess("Course added.");
}

void listCourses()
{
    Course *t = courseHead;
    int count = 0;
    if (!t) { printInfo("No courses found."); return; }
    ui_card_begin("Course Catalog");
    ui_card_linef("%s%-10s %-44s %-8s %-8s%s",
                  ui_c(C_BOLD), "Code", "Course Name", "Credits", "Semester", ui_c(C_RESET));
    ui_card_divider();
    while (t)
    {
        ui_card_linef("%-10s %-44.44s %-8.1f %-8d", t->code, t->name, t->credits, t->semester);
        count++;
        t = t->nxt;
    }
    ui_card_divider();
    ui_card_linef("Total courses: %d", count);
    ui_card_end();
}

void deleteCourse()
{
    char code[21];
    Course *t = courseHead, *p = NULL;
    Prerequisite *pr = prereqHead, *pp = NULL, *pn;
    readToken("Enter Course Code: ", code, 20);
    while (t != NULL && strcmp(t->code, code) != 0) { p = t; t = t->nxt; }
    if (t == NULL) { printError("Course not found."); return; }
    if (countCourseRegistrations(code) > 0 || countCourseWaitlist(code) > 0 ||
        hasGradesForCourse(code))
    {
        printError("Cannot delete course with registrations, waitlist, or grade history.");
        return;
    }
    if (!confirmYesNo("Are you sure you want to delete this course? (Y/N): ")) return;
    while (pr != NULL)
    {
        pn = pr->nxt;
        if (strcmp(pr->courseCode, code) == 0 || strcmp(pr->prereqCode, code) == 0)
        {
            if (pp != NULL) pp->nxt = pn; else prereqHead = pn;
            free(pr);
        }
        else pp = pr;
        pr = pn;
    }
    savePrerequisites();
    if (p != NULL) p->nxt = t->nxt; else courseHead = t->nxt;
    free(t);
    saveCourses();
    printSuccess("Course deleted.");
}

void addPrereq()
{
    char course[21], prereq[21];
    Prerequisite *p;
    readToken("Enter Course Code: ", course, 20);
    readToken("Enter Prerequisite Course Code: ", prereq, 20);
    if (findCourse(course) == NULL || findCourse(prereq) == NULL) { printError("Both courses must exist."); return; }
    if (strcmp(course, prereq) == 0) { printError("Course cannot be its own prerequisite."); return; }
    if (prereqExists(course, prereq)) { printError("Prerequisite already exists."); return; }
    p = malloc(sizeof(Prerequisite));
    if (p == NULL) { printError("Memory allocation failed."); return; }
    strcpy(p->courseCode, course);
    strcpy(p->prereqCode, prereq);
    list_append((void **)&prereqHead, p, offsetof(Prerequisite, nxt));
    savePrerequisites();
    printSuccess("Prerequisite added.");
}

void listPrereqs()
{
    Prerequisite *p = prereqHead;
    int count = 0;
    if (p == NULL) { printInfo("No prerequisites found."); return; }
    ui_card_begin("Course Prerequisites");
    ui_card_linef("%s%-14s %-14s%s", ui_c(C_BOLD), "Course", "Requires", ui_c(C_RESET));
    ui_card_divider();
    while (p != NULL)
    {
        ui_card_linef("%-14s %-14s", p->courseCode, p->prereqCode);
        count++;
        p = p->nxt;
    }
    ui_card_divider();
    ui_card_linef("Total prerequisite rules: %d", count);
    ui_card_end();
}

void manageCourses()
{
    int c;
    static const MenuItem course_items[] = {
        {1, "Add Course", NULL},
        {2, "View All Courses", NULL},
        {3, "Delete Course", NULL},
        {4, "Add Prerequisite", NULL},
        {5, "View All Prerequisites", NULL},
        {0, "Back", NULL},
    };
    while (1)
    {
        ui_clear();
        ui_banner("MANAGE COURSES", "Admin > Courses & Prerequisites", "Semesters 1-12", "");
        c = ui_menu_single("Course Operations", course_items, 6);
        if (c == 1) { addCourse(); ui_pause(); }
        else if (c == 2) { listCourses(); ui_pause(); }
        else if (c == 3) { deleteCourse(); ui_pause(); }
        else if (c == 4) { addPrereq(); ui_pause(); }
        else if (c == 5) { listPrereqs(); ui_pause(); }
        else if (c == 0) return;
        else { printError("Invalid choice."); ui_pause(); }
    }
}

void searchCourse()
{
    char code[21];
    char buf[32];
    Course *c;
    readToken("Enter Course Code: ", code, 20);
    c = findCourse(code);
    if (c == NULL) { printError("Course not found."); return; }
    ui_card_begin("Course Details");
    ui_card_kv("Course Code", c->code);
    ui_card_kv("Course Name", c->name);
    snprintf(buf, sizeof(buf), "%.1f", c->credits);
    ui_card_kv("Credits", buf);
    snprintf(buf, sizeof(buf), "Semester %d", c->semester);
    ui_card_kv("Offered In", buf);
    ui_card_end();
}

void viewCourseDetails()
{
    searchCourse();
}

void viewCoursePrerequisites()
{
    char code[21];
    Prerequisite *p;
    int found = 0;
    readToken("Enter Course Code: ", code, 20);
    if (findCourse(code) == NULL) { printError("Course not found."); return; }
    ui_card_begin("Course Prerequisites");
    ui_card_linef("%sPrerequisites for %s:%s", ui_c(C_BOLD), code, ui_c(C_RESET));
    ui_card_divider();
    p = prereqHead;
    while (p != NULL)
    {
        if (strcmp(p->courseCode, code) == 0)
        {
            Course *pc = findCourse(p->prereqCode);
            ui_card_linef("  > %-10s %s", p->prereqCode, pc ? pc->name : "");
            found = 1;
        }
        p = p->nxt;
    }
    if (!found) ui_card_linef("%sNone required.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
}

void viewAvailableCoursesForSemester(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    Course *c;
    int count = 0;
    char title[64];
    if (s == NULL) { printError("Student not found."); return; }
    snprintf(title, sizeof(title), "Available Courses - Semester %d", s->currentSemester);
    ui_card_begin(title);
    ui_card_linef("%s%-10s %-40s %-8s %-12s%s",
                  ui_c(C_BOLD), "Code", "Title", "Credits", "Prereq Met", ui_c(C_RESET));
    ui_card_divider();
    c = courseHead;
    while (c != NULL)
    {
        if (c->semester == s->currentSemester)
        {
            int ok = hasPrerequisitesSatisfied(studentID, c->code);
            ui_card_linef("%-10s %-40.40s %-8.1f %s",
                          c->code, c->name, c->credits,
                          ui_status_badge(ok ? "YES" : "NO"));
            count++;
        }
        c = c->nxt;
    }
    if (count == 0)
        ui_card_linef("%sNo courses offered in your current semester.%s", ui_c(C_GRAY), ui_c(C_RESET));
    else
    {
        ui_card_divider();
        ui_card_linef("Total courses available: %d", count);
    }
    ui_card_end();
}
