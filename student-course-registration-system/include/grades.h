#ifndef GRADES_H
#define GRADES_H

typedef struct GradeRecord
{
    char studentID[21];
    char courseCode[21];
    int semester;
    int attempt;
    char letterGrade[4];
    struct GradeRecord *nxt;
} GradeRecord;

extern GradeRecord *gradeHead;

void loadGrades(void);
int saveGrades(void);
void freeGrades(void);
void manageStudentGrades(void);
void viewStudentGPA(const char *studentID);
void deleteGradesForStudent(const char *studentID);

float gradePointFromLetter(const char *letterGrade);
int hasGradeRecordForCourse(const char *studentID, const char *courseCode);
int hasPassingGrade(const char *studentID, const char *courseCode);
int hasGradesForStudent(const char *studentID);
int hasGradesForCourse(const char *courseCode);
int calculateSemesterGPA(const char *studentID, int semester,
                         float *gpaOut, float *creditsOut, int *courseCountOut);
int calculateCumulativeGPA(const char *studentID,
                           float *gpaOut, float *creditsOut, int *courseCountOut);

#endif
