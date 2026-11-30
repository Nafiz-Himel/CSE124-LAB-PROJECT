#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../include/grades.h"
#include "../include/course.h"
#include "../include/registration.h"
#include "../include/types.h"
#include "../include/utils.h"

GradeRecord *gradeHead = NULL;

static int normalizeLetterGrade(const char *grade, char normalized[4])
{
    size_t i;
    size_t length = strlen(grade);
    if (length < 1 || length > 2) return 0;
    for (i = 0; i < length; i++)
        normalized[i] = (char)toupper((unsigned char)grade[i]);
    normalized[length] = '\0';
    return strcmp(normalized, "A+") == 0 || strcmp(normalized, "A") == 0 ||
           strcmp(normalized, "A-") == 0 || strcmp(normalized, "B+") == 0 ||
           strcmp(normalized, "B") == 0 || strcmp(normalized, "B-") == 0 ||
           strcmp(normalized, "C+") == 0 || strcmp(normalized, "C") == 0 ||
           strcmp(normalized, "D") == 0 || strcmp(normalized, "F") == 0;
}

float gradePointFromLetter(const char *letterGrade)
{
    char normalized[4];
    if (letterGrade == NULL || !normalizeLetterGrade(letterGrade, normalized)) return -1.0f;
    if (strcmp(normalized, "A+") == 0) return 4.00f;
    if (strcmp(normalized, "A") == 0) return 3.75f;
    if (strcmp(normalized, "A-") == 0) return 3.50f;
    if (strcmp(normalized, "B+") == 0) return 3.25f;
    if (strcmp(normalized, "B") == 0) return 3.00f;
    if (strcmp(normalized, "B-") == 0) return 2.75f;
    if (strcmp(normalized, "C+") == 0) return 2.50f;
    if (strcmp(normalized, "C") == 0) return 2.25f;
    if (strcmp(normalized, "D") == 0) return 2.00f;
    if (strcmp(normalized, "F") == 0) return 0.00f;
    return -1.0f;
}

static GradeRecord *findAttempt(const char *studentID, const char *courseCode, int attempt)
{
    GradeRecord *record = gradeHead;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0 &&
            record->attempt == attempt)
            return record;
        record = record->nxt;
    }
    return NULL;
}

static int nextAttemptNumber(const char *studentID, const char *courseCode)
{
    GradeRecord *record = gradeHead;
    int maximum = 0;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0 &&
            record->attempt > maximum)
            maximum = record->attempt;
        record = record->nxt;
    }
    return maximum + 1;
}

static void appendGradeRecord(GradeRecord *record)
{
    GradeRecord *tail;
    record->nxt = NULL;
    if (gradeHead == NULL)
    {
        gradeHead = record;
        return;
    }
    tail = gradeHead;
    while (tail->nxt != NULL) tail = tail->nxt;
    tail->nxt = record;
}

static void unlinkGradeRecord(GradeRecord *target)
{
    GradeRecord *record = gradeHead;
    GradeRecord *previous = NULL;
    while (record != NULL && record != target)
    {
        previous = record;
        record = record->nxt;
    }
    if (record == NULL) return;
    if (previous == NULL) gradeHead = record->nxt;
    else previous->nxt = record->nxt;
    free(record);
}

int hasGradeRecordForCourse(const char *studentID, const char *courseCode)
{
    GradeRecord *record = gradeHead;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0)
            return 1;
        record = record->nxt;
    }
    return 0;
}

int hasPassingGrade(const char *studentID, const char *courseCode)
{
    GradeRecord *record = gradeHead;
    float bestGradePoint = -1.0f;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0)
        {
            float gradePoint = gradePointFromLetter(record->letterGrade);
            if (gradePoint > bestGradePoint) bestGradePoint = gradePoint;
        }
        record = record->nxt;
    }
    return bestGradePoint >= 2.00f;
}

int hasGradesForStudent(const char *studentID)
{
    GradeRecord *record = gradeHead;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0) return 1;
        record = record->nxt;
    }
    return 0;
}

int hasGradesForCourse(const char *courseCode)
{
    GradeRecord *record = gradeHead;
    while (record != NULL)
    {
        if (strcmp(record->courseCode, courseCode) == 0) return 1;
        record = record->nxt;
    }
    return 0;
}

void loadGrades(void)
{
    FILE *fp = fopen("data/grades.txt", "r");
    char line[128];
    int lineNumber = 0;
    if (fp == NULL) return;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char studentID[21], courseCode[21], letterGrade[4], normalized[4];
        int semester, attempt;
        GradeRecord *record;
        lineNumber++;
        if (sscanf(line, "%20[^|]|%20[^|]|%d|%d|%3[^\r\n]",
                   studentID, courseCode, &semester, &attempt, letterGrade) != 5)
        {
            printf("\n[ERROR] Invalid grade record at data/grades.txt:%d.\n", lineNumber);
            continue;
        }
        if (findStudentByID(studentID) == NULL || findCourse(courseCode) == NULL ||
            semester < 1 || semester > 12 || attempt < 1 ||
            !normalizeLetterGrade(letterGrade, normalized) ||
            findAttempt(studentID, courseCode, attempt) != NULL)
        {
            printf("\n[ERROR] Ignoring invalid grade record at data/grades.txt:%d.\n", lineNumber);
            continue;
        }
        record = malloc(sizeof(GradeRecord));
        if (record == NULL)
        {
            printError("Memory allocation failed while loading grades.");
            fclose(fp);
            return;
        }
        strcpy(record->studentID, studentID);
        strcpy(record->courseCode, courseCode);
        record->semester = semester;
        record->attempt = attempt;
        strcpy(record->letterGrade, normalized);
        appendGradeRecord(record);
    }
    if (ferror(fp)) printError("Unable to read data/grades.txt.");
    fclose(fp);
}

int saveGrades(void)
{
    FILE *fp = fopen("data/grades.txt", "w");
    GradeRecord *record = gradeHead;
    if (fp == NULL)
    {
        printError("Unable to save grades.");
        return 0;
    }
    while (record != NULL)
    {
        if (fprintf(fp, "%s|%s|%d|%d|%s\n", record->studentID, record->courseCode,
                    record->semester, record->attempt, record->letterGrade) < 0)
        {
            printError("Unable to save grades.");
            fclose(fp);
            return 0;
        }
        record = record->nxt;
    }
    if (fclose(fp) != 0)
    {
        printError("Unable to finish saving grades.");
        return 0;
    }
    return 1;
}

void freeGrades(void)
{
    GradeRecord *record;
    while (gradeHead != NULL)
    {
        record = gradeHead;
        gradeHead = gradeHead->nxt;
        free(record);
    }
}

void deleteGradesForStudent(const char *studentID)
{
    GradeRecord *record = gradeHead;
    GradeRecord *previous = NULL;
    int changed = 0;
    while (record != NULL)
    {
        GradeRecord *next = record->nxt;
        if (strcmp(record->studentID, studentID) == 0)
        {
            if (previous == NULL) gradeHead = next;
            else previous->nxt = next;
            free(record);
            changed = 1;
        }
        else previous = record;
        record = next;
    }
    if (changed) saveGrades();
}

static GradeRecord *bestAttempt(const char *studentID, const char *courseCode, int semester)
{
    GradeRecord *record = gradeHead;
    GradeRecord *best = NULL;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0 &&
            (semester == 0 || record->semester == semester) &&
            (best == NULL || gradePointFromLetter(record->letterGrade) >
                             gradePointFromLetter(best->letterGrade)))
            best = record;
        record = record->nxt;
    }
    return best;
}

static int calculateGPA(const char *studentID, int semester,
                        float *gpaOut, float *creditsOut, int *courseCountOut)
{
    GradeRecord *record = gradeHead;
    float weightedPoints = 0.0f;
    float credits = 0.0f;
    int courseCount = 0;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            (semester == 0 || record->semester == semester) &&
            bestAttempt(studentID, record->courseCode, semester) == record)
        {
            Course *course = findCourse(record->courseCode);
            if (course == NULL)
            {
                printError("A grade record references a missing course.");
                return 0;
            }
            weightedPoints += gradePointFromLetter(record->letterGrade) * course->credits;
            credits += course->credits;
            courseCount++;
        }
        record = record->nxt;
    }
    *gpaOut = credits > 0.0f ? weightedPoints / credits : 0.0f;
    *creditsOut = credits;
    *courseCountOut = courseCount;
    return credits > 0.0f;
}

int calculateSemesterGPA(const char *studentID, int semester,
                         float *gpaOut, float *creditsOut, int *courseCountOut)
{
    if (semester < 1 || semester > 12) return 0;
    return calculateGPA(studentID, semester, gpaOut, creditsOut, courseCountOut);
}

int calculateCumulativeGPA(const char *studentID,
                           float *gpaOut, float *creditsOut, int *courseCountOut)
{
    return calculateGPA(studentID, 0, gpaOut, creditsOut, courseCountOut);
}

static void readLetterGrade(char gradeOut[4])
{
    char input[16];
    char normalized[4];
    while (1)
    {
        readToken("Enter letter grade (A+, A, A-, B+, B, B-, C+, C, D, F): ", input, 15);
        if (normalizeLetterGrade(input, normalized))
        {
            strcpy(gradeOut, normalized);
            return;
        }
        printError("Invalid letter grade.");
    }
}

static Registration *findActiveCourseRegistration(const char *studentID, const char *courseCode)
{
    Registration *registration = registrationHead;
    Registration *match = NULL;
    while (registration != NULL)
    {
        if (strcmp(registration->studentID, studentID) == 0 &&
            strcmp(registration->courseCode, courseCode) == 0 &&
            strcmp(registration->status, "REGISTERED") == 0)
            match = registration;
        registration = registration->nxt;
    }
    return match;
}

static void listRegisteredCourses(const char *studentID)
{
    Registration *registration = registrationHead;
    int found = 0;
    printf("\n--- Currently Registered Courses ---\n");
    while (registration != NULL)
    {
        if (strcmp(registration->studentID, studentID) == 0 &&
            strcmp(registration->status, "REGISTERED") == 0)
        {
            Course *course = findCourse(registration->courseCode);
            printf("%s | %s | Semester %d\n", registration->courseCode,
                   course == NULL ? "Unknown course" : course->name,
                   course == NULL ? 0 : course->semester);
            found = 1;
        }
        registration = registration->nxt;
    }
    if (!found) printInfo("This student has no registered courses awaiting a result.");
}

static void recordStudentGrade(void)
{
    char studentID[21], courseCode[21], grade[4];
    Student *student;
    Course *course;
    Registration *registration;
    GradeRecord *record;
    int semester;

    readToken("Enter Student ID: ", studentID, 20);
    student = findStudentByID(studentID);
    if (student == NULL) { printError("Student not found."); return; }
    listRegisteredCourses(studentID);
    readToken("Enter Course Code: ", courseCode, 20);
    course = findCourse(courseCode);
    if (course == NULL) { printError("Course not found."); return; }
    registration = findActiveCourseRegistration(studentID, courseCode);
    if (registration == NULL)
    {
        printError("A grade can only be recorded for a currently registered course.");
        return;
    }
    semester = readIntRange("Enter result semester (1-12): ", 1, 12);
    readLetterGrade(grade);

    record = malloc(sizeof(GradeRecord));
    if (record == NULL) { printError("Memory allocation failed."); return; }
    strcpy(record->studentID, studentID);
    strcpy(record->courseCode, courseCode);
    record->semester = semester;
    record->attempt = nextAttemptNumber(studentID, courseCode);
    strcpy(record->letterGrade, grade);
    appendGradeRecord(record);
    if (!saveGrades())
    {
        unlinkGradeRecord(record);
        return;
    }

    strcpy(registration->status, gradePointFromLetter(grade) >= 2.00f ? "COMPLETED" : "FAILED");
    saveRegistrations();
    printSuccess("Grade recorded.");
    printf("Attempt %d | Semester %d | %s: %s (%.2f points)\n",
           record->attempt, semester, courseCode, grade, gradePointFromLetter(grade));
}

static void listGradeAttempts(const char *studentID, const char *courseCode)
{
    GradeRecord *record = gradeHead;
    int found = 0;
    printf("\n--- Grade Attempts for %s ---\n", courseCode);
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0 &&
            strcmp(record->courseCode, courseCode) == 0)
        {
            printf("Attempt %d | Semester %d | %s (%.2f points)\n",
                   record->attempt, record->semester, record->letterGrade,
                   gradePointFromLetter(record->letterGrade));
            found = 1;
        }
        record = record->nxt;
    }
    if (!found) printInfo("No grade attempts found for this course.");
}

static void updateStudentGrade(void)
{
    char studentID[21], courseCode[21], grade[4];
    GradeRecord *record;
    int attempt;

    readToken("Enter Student ID: ", studentID, 20);
    if (findStudentByID(studentID) == NULL) { printError("Student not found."); return; }
    readToken("Enter Course Code: ", courseCode, 20);
    if (findCourse(courseCode) == NULL) { printError("Course not found."); return; }
    if (!hasGradeRecordForCourse(studentID, courseCode))
    {
        printError("No grade attempts exist for this student and course.");
        return;
    }
    listGradeAttempts(studentID, courseCode);
    attempt = readIntRange("Enter attempt number to update: ", 1,
                           nextAttemptNumber(studentID, courseCode) - 1);
    record = findAttempt(studentID, courseCode, attempt);
    if (record == NULL) { printError("Grade attempt not found."); return; }
    readLetterGrade(grade);
    {
        char previousGrade[4];
        strcpy(previousGrade, record->letterGrade);
        strcpy(record->letterGrade, grade);
        if (!saveGrades())
        {
            strcpy(record->letterGrade, previousGrade);
            return;
        }
    }
    printSuccess("Grade attempt updated.");
}

static void viewStudentGradeAttempts(void)
{
    char studentID[21];
    GradeRecord *record;
    readToken("Enter Student ID: ", studentID, 20);
    if (findStudentByID(studentID) == NULL) { printError("Student not found."); return; }
    record = gradeHead;
    while (record != NULL)
    {
        if (strcmp(record->studentID, studentID) == 0)
        {
            Course *course = findCourse(record->courseCode);
            if (course == NULL)
            {
                printError("A grade record references a missing course.");
                return;
            }
            printf("%s | Semester %d | Attempt %d | %s | %s (%.2f)\n",
                   record->courseCode, record->semester, record->attempt,
                   course->name, record->letterGrade,
                   gradePointFromLetter(record->letterGrade));
        }
        record = record->nxt;
    }
    if (!hasGradesForStudent(studentID)) printInfo("No grade records found.");
}

void manageStudentGrades(void)
{
    int choice;
    while (1)
    {
        printf("\n--- Student Grades ---\n");
        printf("1. Record Grade for Registered Course\n");
        printf("2. Update Grade Attempt\n");
        printf("3. View Student Grade Attempts\n");
        printf("0. Back\n");
        choice = readInt("Choice: ");
        if (choice == 1) recordStudentGrade();
        else if (choice == 2) updateStudentGrade();
        else if (choice == 3) viewStudentGradeAttempts();
        else if (choice == 0) return;
        else printError("Invalid choice.");
    }
}

void viewStudentGPA(const char *studentID)
{
    int semester;
    int hasResults = 0;
    int totalCourseCount = 0;
    float gpa, credits, totalCredits = 0.0f;
    float cumulativeGPA;

    if (findStudentByID(studentID) == NULL) { printError("Student not found."); return; }
    printf("\n--- Semester Results ---\n");
    printf("%-12s %-10s %-10s %-8s\n", "Semester", "Courses", "Credits", "SGPA");
    for (semester = 1; semester <= 12; semester++)
    {
        int courseCount;
        if (calculateSemesterGPA(studentID, semester, &gpa, &credits, &courseCount))
        {
            printf("%-12d %-10d %-10.1f %-8.2f\n", semester, courseCount, credits, gpa);
            hasResults = 1;
        }
    }
    if (!hasResults)
    {
        printInfo("No grade results have been recorded.");
        return;
    }
    calculateCumulativeGPA(studentID, &cumulativeGPA, &totalCredits, &totalCourseCount);
    printf("\nOverall CGPA: %.2f (%d courses, %.1f credits)\n",
           cumulativeGPA, totalCourseCount, totalCredits);

    printf("\n--- Recorded Attempts ---\n");
    {
        GradeRecord *record = gradeHead;
        while (record != NULL)
        {
            if (strcmp(record->studentID, studentID) == 0)
            {
                Course *course = findCourse(record->courseCode);
                printf("%-10s %-10d %-8d %-6s %-8.2f %-8.1f\n",
                       record->courseCode, record->semester, record->attempt,
                       record->letterGrade, gradePointFromLetter(record->letterGrade),
                       course->credits);
            }
            record = record->nxt;
        }
    }
}
