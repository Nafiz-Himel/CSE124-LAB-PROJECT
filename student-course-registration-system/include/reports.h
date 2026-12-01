#ifndef REPORTS_H
#define REPORTS_H

void viewReports();
void exportReport(const char *name);
void reportStudentAcademicRecord(void);
int viewAdvisorStudentAcademicReport(const char *advisorID);
void viewAdvisorReports(const char *advisorID);
void viewStudentAcademicReport(const char *studentID);

#endif
