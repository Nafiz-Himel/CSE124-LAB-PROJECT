#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../include/course.h"
#include "../include/dept_batch_section.h"
#include "../include/registration.h"
#include "../include/section.h"
#include "../include/types.h"

Admin *adminHead = NULL;
Student *studentHead = NULL;
Advisor *advisorHead = NULL;

static Student student;
static Advisor advisor;
static Section section;
static Course prerequisiteCourse;
static Course targetCourse;
static Course pendingCourse;
static Course suggestedCourse;
static Course nextSemesterCourse;
static Prerequisite prerequisite;
static Registration prerequisiteRegistration;
static Registration nextSemesterRegistration;
static Registration otherStudentRegistration;
static RegistrationRequest pendingRequest;
static RegistrationRequest suggestedRequest;
static RegistrationRequest nextSemesterRequest;

Student *findStudentByID(const char *studentID)
{
    return studentHead != NULL && strcmp(studentHead->studentID, studentID) == 0
               ? studentHead
               : NULL;
}

Advisor *findAdvisorByID(const char *advisorID)
{
    return advisorHead != NULL && strcmp(advisorHead->advisorID, advisorID) == 0
               ? advisorHead
               : NULL;
}

int studentExists(const char *studentID)
{
    return findStudentByID(studentID) != NULL;
}

int advisorExists(const char *advisorID)
{
    return findAdvisorByID(advisorID) != NULL;
}

int studentHasAdvisor(const char *studentID)
{
    Student *s = findStudentByID(studentID);
    return s != NULL && advisorExists(s->advisorID);
}

void saveStudents(void)
{
}

static void setCourse(Course *course, const char *code, float credits, int semester)
{
    strcpy(course->code, code);
    strcpy(course->name, code);
    course->credits = credits;
    course->semester = semester;
}

int main(void)
{
    char error[128];

    strcpy(student.studentID, "S001");
    strcpy(student.section, "71_A");
    strcpy(student.advisorID, "ADV001");
    student.batch = 71;
    student.currentSemester = 1;
    studentHead = &student;

    strcpy(advisor.advisorID, "ADV001");
    advisorHead = &advisor;

    section.batchYear = 71;
    strcpy(section.sectionName, "71_A");
    section.capacity = 40;
    sectionHead = &section;

    setCourse(&prerequisiteCourse, "PRE101", 3.0f, 1);
    setCourse(&targetCourse, "TGT101", 3.0f, 1);
    setCourse(&pendingCourse, "PND101", 12.0f, 1);
    setCourse(&suggestedCourse, "SUG101", 0.5f, 1);
    setCourse(&nextSemesterCourse, "OLD201", 9.0f, 2);
    prerequisiteCourse.nxt = &targetCourse;
    targetCourse.nxt = &pendingCourse;
    pendingCourse.nxt = &suggestedCourse;
    suggestedCourse.nxt = &nextSemesterCourse;
    courseHead = &prerequisiteCourse;

    strcpy(prerequisite.courseCode, "TGT101");
    strcpy(prerequisite.prereqCode, "PRE101");
    prereqHead = &prerequisite;

    strcpy(prerequisiteRegistration.studentID, "S001");
    strcpy(prerequisiteRegistration.courseCode, "PRE101");
    strcpy(prerequisiteRegistration.section, "71_A");
    strcpy(prerequisiteRegistration.status, "REGISTERED");
    registrationHead = &prerequisiteRegistration;

    assert(validateRegistrationEligibility("S001", "TGT101", "71_A", 0, 0,
                                           error, sizeof(error)));

    strcpy(prerequisiteRegistration.status, "WAITING");
    assert(!validateRegistrationEligibility("S001", "TGT101", "71_A", 0, 0,
                                            error, sizeof(error)));
    assert(countRegisteredCredits("S001") == 3.0f);
    strcpy(prerequisiteRegistration.status, "COMPLETED");
    assert(validateRegistrationEligibility("S001", "TGT101", "71_A", 0, 0,
                                           error, sizeof(error)));

    student.currentSemester = 2;
    assert(!validateRegistrationEligibility("S001", "TGT101", "71_A", 0, 0,
                                            error, sizeof(error)));
    student.currentSemester = 1;

    strcpy(prerequisiteRegistration.status, "REGISTERED");
    strcpy(pendingRequest.studentID, "S001");
    strcpy(pendingRequest.courseCode, "PND101");
    strcpy(pendingRequest.status, "PENDING");
    pendingRequest.semester = 1;
    strcpy(suggestedRequest.studentID, "S001");
    strcpy(suggestedRequest.courseCode, "SUG101");
    strcpy(suggestedRequest.status, "SUGGESTED");
    suggestedRequest.semester = 1;
    strcpy(nextSemesterRequest.studentID, "S001");
    strcpy(nextSemesterRequest.courseCode, "OLD201");
    strcpy(nextSemesterRequest.status, "PENDING");
    nextSemesterRequest.semester = 2;
    strcpy(nextSemesterRegistration.studentID, "S001");
    strcpy(nextSemesterRegistration.courseCode, "OLD201");
    strcpy(nextSemesterRegistration.section, "71_A");
    strcpy(nextSemesterRegistration.status, "REGISTERED");
    prerequisiteRegistration.nxt = &nextSemesterRegistration;
    pendingRequest.nxt = &suggestedRequest;
    suggestedRequest.nxt = &nextSemesterRequest;
    registrationRequestHead = &pendingRequest;

    assert(countRegisteredCredits("S001") == 3.0f);
    assert(countPendingCredits("S001") == 12.5f);
    assert(!validateRegistrationEligibility("S001", "TGT101", "71_A", 1, 0,
                                            error, sizeof(error)));
    strcpy(suggestedRequest.status, "REJECTED");
    assert(validateRegistrationEligibility("S001", "TGT101", "71_A", 1, 0,
                                           error, sizeof(error)));

    strcpy(otherStudentRegistration.studentID, "S002");
    strcpy(otherStudentRegistration.courseCode, "TGT101");
    strcpy(otherStudentRegistration.section, "71_A");
    strcpy(otherStudentRegistration.status, "REGISTERED");
    nextSemesterRegistration.nxt = &otherStudentRegistration;
    section.capacity = 1;
    assert(!validateRegistrationEligibility("S001", "TGT101", "71_A", 0, 1,
                                            error, sizeof(error)));

    puts("Registration rule tests passed.");
    return 0;
}
