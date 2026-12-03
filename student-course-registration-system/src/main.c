#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "../include/reports.h"
#include "../include/dept_batch_section.h"
#include "../include/course.h"
#include "../include/registration.h"
#include "../include/section.h"
#include "../include/grades.h"
#include "../include/payment.h"
#include "../include/list.h"
#include "../include/ui.h"
#include "../include/utils.h"
#include "../include/types.h"

// Function Prototypes
void loadAdmins();
void loadStudents();
void loadAdvisors();
void loadPayments(void);
void savePayments(void);
void freePayments(void);

void login(int role);

void adminPanel();
void addStudent();
void updateStudent();
void deleteStudent();
void saveStudents();
void addAdvisor();
void viewAllAdvisors();
void searchAdvisor();
void updateAdvisor();
void deleteAdvisor();
void saveAdvisors();
void assignStudentToAdvisor();
void viewAdvisorStudents();
void viewAdvisorWorkload();
void viewUnassignedStudents();
void adminManagePayments(void);

void advisorPanel(char advisorID[]);
void viewMyAssignedStudents(char advisorID[]);

void studentPanel(char studentID[]);
Student *findStudentByID(const char *studentID);
Advisor *findAdvisorByID(const char *advisorID);
int studentExists(const char *studentID);
int advisorExists(const char *advisorID);
int studentHasAdvisor(const char *studentID);

void viewAllStudents();
void searchStudent();

void displayStudentDetails(Student *student);
void displayAdvisorDetails(Advisor *advisor);

void freeAdmins();
void freeStudents();
void freeAdvisors();



Admin *adminHead = NULL;
Student *studentHead = NULL;
Advisor *advisorHead = NULL;

static int match_student_id(const void *node, const void *key)
{
    return strcmp(((const Student *)node)->studentID, (const char *)key) == 0;
}

static int match_advisor_id(const void *node, const void *key)
{
    return strcmp(((const Advisor *)node)->advisorID, (const char *)key) == 0;
}


int main()
{
    ui_init();
    ensureDataDir();
    ensureReportsDir();
    loadAdmins();
    loadStudents();
    loadAdvisors();
    loadPayments();
    loadBatches();
    loadSections();
    loadCourses();
    loadPrerequisites();
    loadRegistrations();
    loadWaitlists();
    loadHistory();
    loadRegistrationRequests();
    loadSectionRequests();
    loadGrades();
    int choice;

    while (1)
    {
        int adminCount = list_count(adminHead, offsetof(Admin, nxt));
        int advCount = list_count(advisorHead, offsetof(Advisor, nxt));
        int stuCount = list_count(studentHead, offsetof(Student, nxt));
        int crsCount = list_count(courseHead, offsetof(Course, nxt));
        int batCount = list_count(batchHead, offsetof(Batch, nxt));

        ui_clear();
        ui_banner("DIU COURSE REGISTRATION SYSTEM",
                  "CSE Department Portal - Console TUI",
                  "CSE124 Data Lab", "[READY]");

        ui_card_begin("System Data Loaded");
        ui_card_linef("%s+%s Admins: %-3d  Advisors: %-3d  Students: %-4d  Courses: %-3d  Batches: %-3d",
                      ui_c(C_BOLD C_GREEN), ui_c(C_RESET),
                      adminCount, advCount, stuCount, crsCount, batCount);
        ui_card_end();

        static const MenuItem main_items[] = {
            {1, "Admin Login", NULL},
            {2, "Advisor Login", NULL},
            {3, "Student Login", NULL},
            {0, "Exit System", NULL},
        };

        choice = ui_menu_compact_pair("MAIN MENU", main_items, 4);

        switch (choice)
        {
        case 1:
            login(ADMIN);
            break;
        case 2:
            login(ADVISOR);
            break;
        case 3:
            login(STUDENT);
            break;
        case 0:
            ui_clear();
            ui_banner("DIU COURSE REGISTRATION SYSTEM", "Session Closed", "CSE124 Data Lab", "[EXIT]");
            ui_success("Thank you for using DIU Course Registration System!");
            freeAdmins();
            freeStudents();
            freeAdvisors();
            freePayments();
            freeBatches();
            freeSections();
            freeCourses();
            freePrerequisites();
            freeRegistrations();
            freeWaitlists();
            freeHistory();
            freeRegistrationRequests();
            freeSectionRequests();
            freeGrades();
            return 0;

        default:
            ui_error("Invalid choice!");
            ui_pause();
        }
    }

    return 0;
}


//Load Persistent Records from Text Files into Singly Linked Lists (Admin, Student, Advisor)
void loadAdmins()
{
    FILE *fp = fopen("data/admins.txt", "r");

    if (fp == NULL)
        return;

    while (1)
    {
        Admin *newAdmin = malloc(sizeof(Admin));

        if (newAdmin == NULL)
        {
            fclose(fp);
            return;
        }

        int result = fscanf(fp, "%50[^|]|%100[^|]|%100[^|]|%100[^\n]\n",
                            newAdmin->adminID,
                            newAdmin->name,
                            newAdmin->email,
                            newAdmin->password);

        if (result != 4)
        {
            free(newAdmin);
            break;
        }

        list_append((void **)&adminHead, newAdmin, offsetof(Admin, nxt));
    }

    fclose(fp);
}

void loadStudents()
{
    FILE *fp = fopen("data/students.txt", "r");

    if (fp == NULL)
        return;

    Student *newStudent;
    while (1)
    {
        newStudent = malloc(sizeof(Student));
        if (newStudent == NULL)
        {
            fclose(fp);
            return;
        }
        newStudent->feeCleared = 0;
        int result = fscanf(fp, "%20[^|]|%100[^|]|%d|%20[^|]|%d|%100[^|]|%20[^|]|%50[^|]|%d|%d|%100[^\n]\n",
                            newStudent->studentID,
                            newStudent->name,
                            &newStudent->batch,
                            newStudent->section,
                            &newStudent->currentSemester,
                            newStudent->email,
                            newStudent->phone,
                            newStudent->advisorID,
                            &newStudent->advisorFixed,
                            &newStudent->feeCleared,
                            newStudent->password);

        if (result != 11)
        {
            free(newStudent);
            break;
        }
        if (strcmp(newStudent->advisorID, "-") == 0)
        {
            newStudent->advisorID[0] = '\0';
        }
        if (strcmp(newStudent->section, "-") == 0)
        {
            newStudent->section[0] = '\0';
        }
        list_append((void **)&studentHead, newStudent, offsetof(Student, nxt));
    }
    fclose(fp);
}

void loadAdvisors()
{
    FILE *fp = fopen("data/advisors.txt", "r");

    if (fp == NULL)
        return;

    while (1)
    {
        Advisor *newAdvisor = malloc(sizeof(Advisor));

        if (newAdvisor == NULL)
        {
            fclose(fp);
            return;
        }

        int result = fscanf(fp, "%50[^|]|%100[^|]|%100[^|]|%20[^|]|%100[^\n]\n",
                            newAdvisor->advisorID,
                            newAdvisor->name,
                            newAdvisor->email,
                            newAdvisor->phone,
                            newAdvisor->password);

        if (result != 5)
        {
            free(newAdvisor);
            break;
        }

        list_append((void **)&advisorHead, newAdvisor, offsetof(Advisor, nxt));
    }
    fclose(fp);
}



void login(int role)
{
    char inputID[101];
    char inputPassword[101];
    const char *roleName;
    const char *roleTag;
    if (role == ADMIN)
    {
        roleName = "ADMIN LOGIN";
        roleTag = "Role: ADMIN";
    }
    else if (role == ADVISOR)
    {
        roleName = "ADVISOR LOGIN";
        roleTag = "Role: ADVISOR";
    }
    else if (role == STUDENT)
    {
        roleName = "STUDENT LOGIN";
        roleTag = "Role: STUDENT";
    }
    else
    {
        ui_error("Invalid role!");
        ui_pause();
        return;
    }

    ui_clear();
    ui_banner(roleName, "Enter your DIU credentials to access your portal", "Main > Login", roleTag);

    ui_card_begin("Authentication");
    ui_card_linef("%sEnter your ID and password below.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();

    readToken("Enter ID: ", inputID, 100);
    readToken("Enter Password: ", inputPassword, 100);

    if (role == ADMIN)
    {
        Admin *temp = adminHead;
        int found = 0;

        while (temp != NULL)
        {
            if (!strcmp(inputID, temp->adminID) && !strcmp(inputPassword, temp->password))
            {
                found = 1;
                break;
            }
            temp = temp->nxt;
        }
        if (found)
        {
            ui_success("Welcome, %s! Login successful.", temp->name);
            adminPanel();
        }
        else
        {
            ui_error("Invalid ID or Password for Admin login.");
            ui_pause();
        }
    }
    else if (role == ADVISOR)
    {
        Advisor *temp = advisorHead;
        int found = 0;

        while (temp != NULL)
        {
            if (!strcmp(inputID, temp->advisorID) && !strcmp(inputPassword, temp->password))
            {
                found = 1;
                break;
            }
            temp = temp->nxt;
        }
        if (found)
        {
            ui_success("Welcome, %s! Login successful.", temp->name);
            advisorPanel(inputID);
        }
        else
        {
            ui_error("Invalid ID or Password for Advisor login.");
            ui_pause();
        }
    }
    else if (role == STUDENT)
    {
        Student *temp = studentHead;
        int found = 0;

        while (temp != NULL)
        {
            if (!strcmp(inputID, temp->studentID) && !strcmp(inputPassword, temp->password))
            {
                found = 1;
                break;
            }
            temp = temp->nxt;
        }
        if (found)
        {
            ui_success("Welcome, %s! Login successful.", temp->name);
            studentPanel(inputID);
        }
        else
        {
            ui_error("Invalid ID or Password for Student login.");
            ui_pause();
        }
    }
}


// ADMIN FUNCTIONS
void adminPanel()
{
    int choice;

    while (1)
    {
        int stuCount = list_count(studentHead, offsetof(Student, nxt));
        int advCount = list_count(advisorHead, offsetof(Advisor, nxt));
        char stats[64];
        snprintf(stats, sizeof(stats), "%d Students | %d Advisors", stuCount, advCount);

        ui_clear();
        ui_banner("ADMIN PORTAL", "System Administrator - CSE Department", "ADMIN: Active", stats);

        static const MenuItem admin_left[] = {
            {1, "Add Student", NULL},
            {2, "View All Students", NULL},
            {3, "Search Student", NULL},
            {4, "Update Student", NULL},
            {5, "Delete Student", NULL},
            {6, "Add Advisor", NULL},
            {7, "View All Advisors", NULL},
            {8, "Search Advisor", NULL},
            {9, "Update Advisor", NULL},
            {10, "Delete Advisor", NULL},
        };
        static const MenuItem admin_right[] = {
            {11, "Assign Student to Advisor", NULL},
            {12, "Advisor's Assigned Students", NULL},
            {13, "View Advisor Workload", NULL},
            {14, "View Unassigned Students", NULL},
            {15, "Manage Batches", NULL},
            {16, "Manage Sections", NULL},
            {17, "Manage Courses & Prereqs", NULL},
            {18, "Manage Student Grades", NULL},
            {19, "Manage Fees / Payments", NULL},
            {20, "View & Export Reports", NULL},
            {0, "Logout", NULL},
        };

        choice = ui_menu_grid("Students & Advisors", admin_left, 10, 5,
                              "Academics, Grades & Reports", admin_right, 11, 10);

        switch (choice)
        {
        case 1:
            addStudent();
            ui_pause();
            break;

        case 2:
            viewAllStudents();
            ui_pause();
            break;

        case 3:
            searchStudent();
            ui_pause();
            break;

        case 4:
            updateStudent();
            break;

        case 5:
            deleteStudent();
            ui_pause();
            break;

        case 6:
            addAdvisor();
            ui_pause();
            break;

        case 7:
            viewAllAdvisors();
            ui_pause();
            break;

        case 8:
            searchAdvisor();
            ui_pause();
            break;

        case 9:
            updateAdvisor();
            break;

        case 10:
            deleteAdvisor();
            ui_pause();
            break;

        case 11:
            assignStudentToAdvisor();
            ui_pause();
            break;

        case 12:
            viewAdvisorStudents();
            ui_pause();
            break;

        case 13:
            viewAdvisorWorkload();
            ui_pause();
            break;

        case 14:
            viewUnassignedStudents();
            ui_pause();
            break;

        case 15:
            manageBatches();
            break;

        case 16:
            manageSections();
            break;

        case 17:
            manageCourses();
            break;

        case 18:
            manageStudentGrades();
            break;

        case 19:
            adminManagePayments();
            break;

        case 20:
            viewReports();
            break;

        case 0:
            ui_success("Logging out from Admin Panel...");
            return;

        default:
            ui_error("Invalid choice! Please try again.");
            ui_pause();
        }
    }
}

void addStudent()
{
    char newStudentID[21];
    Student *newStudent;
    ui_card_begin("Add New Student");
    ui_card_linef("%sEnter student details below.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
    readToken("Enter Student ID: ", newStudentID, 20);
    if (studentExists(newStudentID)) { printError("This Student ID already exists."); return; }
    newStudent = malloc(sizeof(Student));
    if (newStudent == NULL) { printError("Memory allocation failed!"); return; }
    strcpy(newStudent->studentID, newStudentID);
    readLine("Enter Student Name: ", newStudent->name, sizeof(newStudent->name));
    newStudent->batch = readInt("Enter Batch: ");
    if (findBatch(newStudent->batch) == NULL) { printError("Batch not found."); free(newStudent); return; }
    newStudent->feeCleared = readIntRange("Fee Status (0 = NOT CLEARED, 1 = CLEARED): ", 0, 1);
    newStudent->section[0] = '\0';
    if (newStudent->feeCleared)
    {
        readToken("Enter Section (or - for none): ", newStudent->section, 20);
        if (strcmp(newStudent->section, "-") == 0) newStudent->section[0] = '\0';
        if (newStudent->section[0] != '\0')
        {
            Section *sec = findSection(newStudent->batch, newStudent->section);
            if (sec == NULL) { printError("Section not found for batch."); free(newStudent); return; }
            if (countStudentsInSection(newStudent->batch, newStudent->section) >= sec->capacity)
            { printError("Section is full."); free(newStudent); return; }
        }
    }
    else
    {
        printInfo("Fee is not cleared; the student will start without a section.");
    }
    newStudent->currentSemester = readIntRange("Enter Current Semester (1-12): ", 1, 12);
    readToken("Enter Email: ", newStudent->email, 100);
    readToken("Enter Phone: ", newStudent->phone, 20);
    newStudent->advisorID[0] = '\0';
    newStudent->advisorFixed = 0;
    readToken("Enter Password: ", newStudent->password, 100);
    list_append((void **)&studentHead, newStudent, offsetof(Student, nxt));
    saveStudents();
    printSuccess("Student added successfully!");
}

static void reassignStudentIDReferences(const char *oldID, const char *newID)
{
    Registration *reg = registrationHead;
    while (reg != NULL)
    {
        if (strcmp(reg->studentID, oldID) == 0)
            strcpy(reg->studentID, newID);
        reg = reg->nxt;
    }

    WaitQueue *q = waitQueueHead;
    while (q != NULL)
    {
        WaitNode *wn = q->front;
        while (wn != NULL)
        {
            if (strcmp(wn->studentID, oldID) == 0)
                strcpy(wn->studentID, newID);
            wn = wn->nxt;
        }
        q = q->nxt;
    }

    HistoryNode *h = historyTop;
    while (h != NULL)
    {
        if (strcmp(h->studentID, oldID) == 0)
            strcpy(h->studentID, newID);
        h = h->nxt;
    }

    RegistrationRequest *rr = registrationRequestHead;
    while (rr != NULL)
    {
        if (strcmp(rr->studentID, oldID) == 0)
            strcpy(rr->studentID, newID);
        rr = rr->nxt;
    }

    SectionRequest *sr = sectionRequestHead;
    while (sr != NULL)
    {
        if (strcmp(sr->studentID, oldID) == 0)
            strcpy(sr->studentID, newID);
        sr = sr->nxt;
    }

    GradeRecord *g = gradeHead;
    while (g != NULL)
    {
        if (strcmp(g->studentID, oldID) == 0)
            strcpy(g->studentID, newID);
        g = g->nxt;
    }

    Payment *p = paymentHead;
    while (p != NULL)
    {
        if (strcmp(p->studentID, oldID) == 0)
            strcpy(p->studentID, newID);
        p = p->nxt;
    }
}

void updateStudent()
{
    if (studentHead == NULL)
    {
        printInfo("No students available to update.");
        ui_pause();
        return;
    }

    char searchID[21];
    ui_card_begin("Update Student");
    ui_card_linef("%sLookup student by ID to edit profile fields.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
    readToken("Enter Student ID: ", searchID, 20);

    Student *temp = findStudentByID(searchID);
    if (temp == NULL)
    {
        ui_error("No student found with ID: %s", searchID);
        ui_pause();
        return;
    }

    int choice;
    while (1)
    {
        ui_clear();
        ui_banner("UPDATE STUDENT", temp->name, temp->studentID, "Admin > Students");
        displayStudentDetails(temp);

        static const MenuItem update_stu_items[] = {
            {1, "Update Student ID", NULL},
            {2, "Update Name", NULL},
            {3, "Update Batch", NULL},
            {4, "Update Section", NULL},
            {5, "Update Current Semester", NULL},
            {6, "Update Email", NULL},
            {7, "Update Phone", NULL},
            {8, "Update Advisor ID", NULL},
            {9, "Update Fee Status", NULL},
            {0, "Save & Finish", NULL},
        };

        choice = ui_menu_single("Update Fields", update_stu_items, 10);

        switch (choice)
        {
        case 1:
        {
            char newID[21];
            readToken("Enter New Student ID: ", newID, 20);
            if (newID[0] == '\0')
            {
                printError("Student ID cannot be empty.");
                ui_pause();
                break;
            }
            if (strcmp(newID, temp->studentID) == 0)
            {
                printInfo("Student ID unchanged.");
                ui_pause();
                break;
            }
            if (studentExists(newID))
            {
                printError("This Student ID already exists.");
                ui_pause();
                break;
            }
            {
                char oldID[21];
                strcpy(oldID, temp->studentID);
                strcpy(temp->studentID, newID);
                reassignStudentIDReferences(oldID, newID);
                saveStudents();
                saveRegistrations();
                saveWaitlists();
                saveHistory();
                saveRegistrationRequests();
                saveSectionRequests();
                saveGrades();
                savePayments();
            }
            printSuccess("Student ID updated successfully!");
            ui_pause();
            break;
        }

        case 2:
            readLine("Enter New Name: ", temp->name, sizeof(temp->name));
            printSuccess("Name updated successfully!");
            break;

        case 3:
        {
            int batch = readInt("Enter New Batch: ");
            if (findBatch(batch) == NULL) { printError("Batch not found."); ui_pause(); break; }
            temp->batch = batch;
            temp->section[0] = '\0';
            printSuccess("Batch updated. Section cleared; reassign as needed.");
            ui_pause();
            break;
        }

        case 4:
        {
            char secName[21];
            readToken("Enter New Section (- to clear): ", secName, 20);
            if (strcmp(secName, "-") == 0) { temp->section[0] = '\0'; printSuccess("Section cleared."); ui_pause(); break; }
            if (!temp->feeCleared)
            {
                printError("Fee is not cleared. Clear the fee before assigning a section.");
                ui_pause();
                break;
            }
            {
                Section *sec = findSection(temp->batch, secName);
                if (sec == NULL) { printError("Section not found for batch."); ui_pause(); break; }
                if (strcmp(temp->section, secName) != 0 &&
                    countStudentsInSection(temp->batch, secName) >= sec->capacity)
                { printError("Section is full."); ui_pause(); break; }
                strcpy(temp->section, secName);
            }
            printSuccess("Section updated successfully!");
            ui_pause();
            break;
        }

        case 5:
            temp->currentSemester = readIntRange("Enter New Current Semester (1-12): ", 1, 12);
            printSuccess("Current semester updated successfully!");
            break;

        case 6:
            readToken("Enter New Email: ", temp->email, 100);
            printSuccess("Email updated successfully!");
            break;

        case 7:
            readToken("Enter New Phone: ", temp->phone, 20);
            printSuccess("Phone updated successfully!");
            break;

        case 8:
        {
            char newAdvisorID[51];
            readToken("Enter New Advisor ID (- to clear): ", newAdvisorID, 50);
            if (strcmp(newAdvisorID, "-") == 0)
            {
                temp->advisorID[0] = '\0';
                temp->advisorFixed = 0;
                printSuccess("Advisor cleared.");
                ui_pause();
                break;
            }
            if (!temp->feeCleared)
            {
                printError("Fee is not cleared. Clear the fee before assigning an advisor.");
                ui_pause();
                break;
            }
            if (findAdvisorByID(newAdvisorID) == NULL)
            {
                printError("Advisor not found.");
                ui_pause();
                break;
            }
            strcpy(temp->advisorID, newAdvisorID);
            if (temp->currentSemester == 1 || temp->advisorFixed)
                temp->advisorFixed = 1;
            printSuccess("Advisor ID updated successfully!");
            ui_pause();
            break;
        }

        case 9:
            temp->feeCleared = readIntRange("Enter New Fee Status (0 = NOT CLEARED, 1 = CLEARED): ", 0, 1);
            printSuccess("Fee status updated successfully!");
            break;

        case 0:
            saveStudents();
            printSuccess("Student changes saved.");
            ui_pause();
            return;

        default:
            printError("Invalid choice! Please try again.");
            ui_pause();
        }
    }
}

void deleteStudent()
{
    if (studentHead == NULL)
    {
        printInfo("No students available to delete.");
        return;
    }

    char searchID[21];
    ui_card_begin("Delete Student");
    ui_card_linef("%sThis will remove the student and associated registrations/grades.%s",
                  ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();
    readToken("Enter Student ID: ", searchID, 20);

    Student *temp = studentHead;
    Student *prev = NULL;

    while (temp != NULL)
    {
        if (!strcmp(temp->studentID, searchID))
            break;
        prev = temp;
        temp = temp->nxt;
    }

    if (temp == NULL)
    {
        ui_error("No student found with ID: %s", searchID);
        return;
    }

    displayStudentDetails(temp);

    if (confirmYesNo("Are you sure you want to delete this student? (Y/N): "))
    {
        Registration *r = registrationHead, *rp = NULL, *rn;
        while (r != NULL)
        {
            rn = r->nxt;
            if (strcmp(r->studentID, searchID) == 0)
            {
                char code[21], section[21];
                int wasRegistered = (strcmp(r->status, "REGISTERED") == 0);
                strcpy(code, r->courseCode);
                strcpy(section, r->section);
                if (strcmp(r->status, "WAITING") == 0)
                {
                    WaitQueue *q = waitQueueHead;
                    while (q != NULL && !(strcmp(q->courseCode, r->courseCode) == 0 &&
                                          strcmp(q->section, r->section) == 0)) q = q->nxt;
                    if (q != NULL)
                    {
                        WaitNode *wn = q->front, *wp = NULL;
                        while (wn != NULL)
                        {
                            if (strcmp(wn->studentID, searchID) == 0)
                            {
                                if (wp != NULL) wp->nxt = wn->nxt; else q->front = wn->nxt;
                                if (q->rear == wn) q->rear = wp;
                                free(wn);
                                break;
                            }
                            wp = wn;
                            wn = wn->nxt;
                        }
                    }
                }
                if (rp != NULL) rp->nxt = rn; else registrationHead = rn;
                pushHistory(searchID, "DROP", code, section);
                free(r);
                if (wasRegistered)
                {
                    char nextID[21];
                    if (dequeueWait(code, section, nextID))
                    {
                        Registration *wr = registrationHead;
                        while (wr != NULL)
                        {
                            if (strcmp(wr->studentID, nextID) == 0 && strcmp(wr->courseCode, code) == 0 &&
                                strcmp(wr->section, section) == 0 && strcmp(wr->status, "WAITING") == 0)
                            {
                                strcpy(wr->status, "REGISTERED");
                                pushHistory(nextID, "PROMOTED", code, section);
                                break;
                            }
                            wr = wr->nxt;
                        }
                    }
                }
            }
            else rp = r;
            r = rn;
        }
        saveHistory();
        {
            RegistrationRequest *rr = registrationRequestHead, *rpReq = NULL, *rnReq;
            while (rr != NULL)
            {
                rnReq = rr->nxt;
                if (strcmp(rr->studentID, searchID) == 0)
                {
                    if (rpReq != NULL) rpReq->nxt = rnReq; else registrationRequestHead = rnReq;
                    free(rr);
                }
                else rpReq = rr;
                rr = rnReq;
            }
        }
        {
            SectionRequest *sr = sectionRequestHead, *sp = NULL, *sn;
            while (sr != NULL)
            {
                sn = sr->nxt;
                if (strcmp(sr->studentID, searchID) == 0) { if (sp) sp->nxt = sn; else sectionRequestHead = sn; free(sr); }
                else sp = sr;
                sr = sn;
            }
        }
        deleteGradesForStudent(searchID);
        saveRegistrations(); saveWaitlists(); saveRegistrationRequests(); saveSectionRequests();
        if (prev == NULL) studentHead = temp->nxt; else prev->nxt = temp->nxt;
        free(temp);
        printSuccess("Student deleted successfully!");
        saveStudents();
    }
    else
    {
        printInfo("Student deletion cancelled.");
    }
}

void saveStudents()
{
    FILE *fp = fopen("data/students.txt", "w");

    if (fp == NULL)
    {
        printError("Unable to open student file!");
        return;
    }

    Student *temp = studentHead;
    while (temp != NULL)
    {
        fprintf(fp, "%s|%s|%d|%s|%d|%s|%s|%s|%d|%d|%s\n",
                temp->studentID,
                temp->name,
                temp->batch,
                (temp->section[0] == '\0') ? "-" : temp->section,
                temp->currentSemester,
                temp->email,
                temp->phone,
                (temp->advisorID[0] == '\0') ? "-" : temp->advisorID,
                temp->advisorFixed,
                temp->feeCleared,
                temp->password);

        temp = temp->nxt;
    }

    fclose(fp);
}


void addAdvisor()
{
    char newAdvisorID[51];
    ui_card_begin("Add New Advisor");
    ui_card_linef("%sEnter advisor details below.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();

    readToken("Enter Advisor ID: ", newAdvisorID, 50);

    if (findAdvisorByID(newAdvisorID))
    {
        printError("This Advisor ID already exists!");
        return;
    }

    Advisor *newAdvisor = malloc(sizeof(Advisor));

    if (newAdvisor == NULL)
    {
        printError("Memory allocation failed!");
        return;
    }

    strcpy(newAdvisor->advisorID, newAdvisorID);

    readLine("Enter Advisor Name: ", newAdvisor->name, sizeof(newAdvisor->name));
    readToken("Enter Email: ", newAdvisor->email, 100);
    readToken("Enter Phone: ", newAdvisor->phone, 20);
    readToken("Enter Password: ", newAdvisor->password, 100);

    list_append((void **)&advisorHead, newAdvisor, offsetof(Advisor, nxt));

    saveAdvisors();
    printSuccess("Advisor added successfully!");
}

void viewAllAdvisors()
{
    if (advisorHead == NULL)
    {
        printInfo("No advisors found in the system.");
        return;
    }

    int count = 0;
    Advisor *temp = advisorHead;
    ui_card_begin("All Advisors");
    ui_card_linef("%s%-10s %-24s %-25s %-12s%s",
                  ui_c(C_BOLD), "ID", "Name", "Email", "Phone", ui_c(C_RESET));
    ui_card_divider();
    while (temp != NULL)
    {
        ui_card_linef("%-10s %-24.24s %-25.25s %-12s",
                      temp->advisorID, temp->name, temp->email, temp->phone);
        temp = temp->nxt;
        count++;
    }
    ui_card_divider();
    ui_card_linef("Total advisors in the system: %d", count);
    ui_card_end();
}

void searchAdvisor()
{
    if (advisorHead == NULL)
    {
        printInfo("No advisors available to search.");
        return;
    }

    char searchID[51];
    readToken("Enter Advisor ID: ", searchID, 50);

    Advisor *temp = findAdvisorByID(searchID);
    if (temp != NULL)
    {
        printSuccess("Advisor found!");
        displayAdvisorDetails(temp);
        return;
    }
    ui_error("No advisor found with ID: %s", searchID);
}

void updateAdvisor()
{
    if (advisorHead == NULL)
    {
        printInfo("No advisors available to update.");
        ui_pause();
        return;
    }

    char searchID[51];
    readToken("Enter Advisor ID: ", searchID, 50);

    Advisor *temp = findAdvisorByID(searchID);
    if (temp == NULL)
    {
        ui_error("No advisor found with ID: %s", searchID);
        ui_pause();
        return;
    }

    int choice;
    while (1)
    {
        ui_clear();
        ui_banner("UPDATE ADVISOR", temp->name, temp->advisorID, "Admin > Advisors");
        displayAdvisorDetails(temp);

        static const MenuItem update_adv_items[] = {
            {1, "Update Name", NULL},
            {2, "Update Email", NULL},
            {3, "Update Phone", NULL},
            {4, "Update Password", NULL},
            {0, "Save & Finish", NULL},
        };

        choice = ui_menu_single("Update Advisor Fields", update_adv_items, 5);

        switch (choice)
        {
        case 1:
            readLine("Enter New Name: ", temp->name, sizeof(temp->name));
            printSuccess("Name updated successfully!");
            break;

        case 2:
            readToken("Enter New Email: ", temp->email, 100);
            printSuccess("Email updated successfully!");
            break;

        case 3:
            readToken("Enter New Phone: ", temp->phone, 20);
            printSuccess("Phone updated successfully!");
            break;

        case 4:
            readToken("Enter New Password: ", temp->password, 100);
            printSuccess("Password updated successfully!");
            break;

        case 0:
            saveAdvisors();
            printSuccess("Advisor changes saved.");
            ui_pause();
            return;

        default:
            printError("Invalid choice! Please try again.");
            ui_pause();
        }
    }
}

void deleteAdvisor()
{
    if (advisorHead == NULL)
    {
        printInfo("No advisors available to delete.");
        return;
    }

    char searchID[51];
    readToken("Enter Advisor ID: ", searchID, 50);

    Advisor *temp = advisorHead;
    Advisor *prev = NULL;
    while (temp != NULL)
    {
        if (!strcmp(temp->advisorID, searchID))
            break;
        prev = temp;
        temp = temp->nxt;
    }

    if (temp == NULL)
    {
        ui_error("No advisor found with ID: %s", searchID);
        return;
    }

    displayAdvisorDetails(temp);

    Student *studentTemp = studentHead;
    while (studentTemp != NULL)
    {
        if (!strcmp(studentTemp->advisorID, searchID))
        {
            printError("Cannot delete this advisor! Assigned students exist.");
            printInfo("Please reassign those students before deleting the advisor.");
            return;
        }
        studentTemp = studentTemp->nxt;
    }

    if (confirmYesNo("Are you sure you want to delete this advisor? (Y/N): "))
    {
        Student *st = studentHead;
        while (st != NULL)
        {
            if (strcmp(st->advisorID, searchID) == 0) st->advisorID[0] = '\0';
            st = st->nxt;
        }
        saveStudents();
        if (prev == NULL) advisorHead = temp->nxt; else prev->nxt = temp->nxt;
        free(temp);
        saveAdvisors();
        printSuccess("Advisor deleted successfully!");
    }
    else
    {
        printInfo("Advisor deletion cancelled.");
    }
}

void saveAdvisors()
{
    FILE *fp = fopen("data/advisors.txt", "w");

    if (fp == NULL)
    {
        printError("Unable to open advisor file!");
        return;
    }

    Advisor *temp = advisorHead;
    while (temp != NULL)
    {
        fprintf(fp, "%s|%s|%s|%s|%s\n",
                temp->advisorID,
                temp->name,
                temp->email,
                temp->phone,
                temp->password);

        temp = temp->nxt;
    }

    fclose(fp);
}


void assignStudentToAdvisor()
{
    if (studentHead == NULL)
    {
        printError("No students available!");
        return;
    }
    if (advisorHead == NULL)
    {
        printError("No advisors available!");
        return;
    }

    char searchStudentID[21];
    char searchAdvisorID[51];
    ui_card_begin("Assign Student to Advisor");
    ui_card_linef("%sSelect student and advisor by ID.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_end();

    readToken("Enter Student ID: ", searchStudentID, 20);
    Student *studentTemp = findStudentByID(searchStudentID);
    if (studentTemp == NULL)
    {
        printError("Student not found!");
        return;
    }
    displayStudentDetails(studentTemp);

    if (!studentTemp->feeCleared)
    {
        ui_error("Fee is not cleared for %s.", studentTemp->studentID);
        printInfo("Clear the fee before assigning an advisor.");
        return;
    }

    readToken("Enter Advisor ID: ", searchAdvisorID, 50);
    Advisor *advisorTemp = findAdvisorByID(searchAdvisorID);
    if (advisorTemp == NULL)
    {
        printError("Advisor not found!");
        return;
    }
    displayAdvisorDetails(advisorTemp);

    if (studentTemp->advisorID[0] != '\0')
    {
        ui_info("Current Advisor ID: %s", studentTemp->advisorID);
        if (studentTemp->advisorFixed && studentTemp->currentSemester > 1)
        {
            printInfo("Advisor was fixed at 1st semester and cannot be changed now.");
            return;
        }
        if (!confirmYesNo("Do you want to change the assigned advisor? (Y/N): "))
        {
            printInfo("Advisor reassignment cancelled.");
            return;
        }
    }

    strcpy(studentTemp->advisorID, advisorTemp->advisorID);
    if (studentTemp->currentSemester == 1 || studentTemp->advisorFixed)
        studentTemp->advisorFixed = 1;

    saveStudents();
    ui_success("Advisor %s assigned to student %s.", studentTemp->advisorID, studentTemp->studentID);
}

void viewAdvisorStudents()
{
    if (advisorHead == NULL)
    {
        printError("No advisors available!");
        return;
    }

    char searchID[51];
    readToken("Enter Advisor ID: ", searchID, 50);

    Advisor *advisorTemp = findAdvisorByID(searchID);
    if (advisorTemp == NULL)
    {
        printError("Advisor not found!");
        return;
    }
    displayAdvisorDetails(advisorTemp);

    Student *studentTemp = studentHead;
    int count = 0;

    ui_card_begin("Assigned Students");
    ui_card_linef("%s%-12s %-24s %-6s %-8s %-4s %-10s%s",
                  ui_c(C_BOLD), "Student ID", "Name", "Batch", "Section", "Sem", "Fee", ui_c(C_RESET));
    ui_card_divider();

    while (studentTemp != NULL)
    {
        if (!strcmp(studentTemp->advisorID, searchID))
        {
            ui_card_linef("%-12s %-24.24s %-6d %-8s %-4d %s",
                          studentTemp->studentID, studentTemp->name,
                          studentTemp->batch,
                          studentTemp->section[0] == '\0' ? "-" : studentTemp->section,
                          studentTemp->currentSemester,
                          ui_status_badge(studentTemp->feeCleared ? "CLEARED" : "NOT CLEARED"));
            count++;
        }
        studentTemp = studentTemp->nxt;
    }
    if (count == 0)
        ui_card_linef("%sNo students are currently assigned to this advisor.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_divider();
    ui_card_linef("Total assigned students: %d", count);
    ui_card_end();
}

void viewAdvisorWorkload()
{
    if (advisorHead == NULL)
    {
        printError("No advisors available!");
        return;
    }

    Advisor *advisorTemp = advisorHead;
    int totalAdvisors = 0;
    int totalAssignedStudents = 0;

    ui_card_begin("Advisor Workload");
    ui_card_linef("%s%-12s %-32s %-18s%s",
                  ui_c(C_BOLD), "Advisor ID", "Name", "Assigned Students", ui_c(C_RESET));
    ui_card_divider();

    while (advisorTemp != NULL)
    {
        Student *studentTemp = studentHead;
        int studentCount = 0;

        while (studentTemp != NULL)
        {
            if (!strcmp(studentTemp->advisorID, advisorTemp->advisorID))
                studentCount++;
            studentTemp = studentTemp->nxt;
        }

        ui_card_linef("%-12s %-32.32s %d",
                      advisorTemp->advisorID, advisorTemp->name, studentCount);

        totalAdvisors++;
        totalAssignedStudents += studentCount;
        advisorTemp = advisorTemp->nxt;
    }

    int totalUnassignedStudents = 0;
    Student *studentTemp = studentHead;
    while (studentTemp != NULL)
    {
        if (studentTemp->advisorID[0] == '\0')
            totalUnassignedStudents++;
        studentTemp = studentTemp->nxt;
    }

    ui_card_divider();
    ui_card_linef("Advisors: %d   Assigned: %d   Unassigned: %d",
                  totalAdvisors, totalAssignedStudents, totalUnassignedStudents);
    ui_card_end();
}

void viewUnassignedStudents()
{
    if (studentHead == NULL)
    {
        printError("No students available!");
        return;
    }

    Student *studentTemp = studentHead;
    int count = 0;

    ui_card_begin("Unassigned Students");
    ui_card_linef("%s%-12s %-26s %-6s %-8s %-4s%s",
                  ui_c(C_BOLD), "Student ID", "Name", "Batch", "Section", "Sem", ui_c(C_RESET));
    ui_card_divider();

    while (studentTemp != NULL)
    {
        if (studentTemp->advisorID[0] == '\0')
        {
            ui_card_linef("%-12s %-26.26s %-6d %-8s %-4d",
                          studentTemp->studentID, studentTemp->name,
                          studentTemp->batch,
                          studentTemp->section[0] == '\0' ? "-" : studentTemp->section,
                          studentTemp->currentSemester);
            count++;
        }
        studentTemp = studentTemp->nxt;
    }
    if (count == 0)
        ui_card_linef("%sAll students have assigned advisors!%s", ui_c(C_GREEN), ui_c(C_RESET));
    ui_card_divider();
    ui_card_linef("Total unassigned students: %d", count);
    ui_card_end();
}


// ADVISOR FUNCTIONS
void advisorPanel(char advisorID[])
{
    int choice;

    while (1)
    {
        Advisor *adv = findAdvisorByID(advisorID);
        int assignedCount = 0;
        int pendingReg = 0;
        int pendingSec = 0;
        for (Student *st = studentHead; st != NULL; st = st->nxt)
        {
            if (strcmp(st->advisorID, advisorID) == 0)
                assignedCount++;
        }
        for (RegistrationRequest *rr = registrationRequestHead; rr != NULL; rr = rr->nxt)
        {
            if (strcmp(rr->status, "PENDING") == 0 || strcmp(rr->status, "SUGGESTED") == 0)
            {
                Student *st = findStudentByID(rr->studentID);
                if (st && strcmp(st->advisorID, advisorID) == 0)
                    pendingReg++;
            }
        }
        for (SectionRequest *sr = sectionRequestHead; sr != NULL; sr = sr->nxt)
        {
            if (strcmp(sr->status, "PENDING") == 0 || strcmp(sr->status, "ALT_OFFERED") == 0)
            {
                Student *st = findStudentByID(sr->studentID);
                if (st && strcmp(st->advisorID, advisorID) == 0)
                    pendingSec++;
            }
        }

        char right_top[80], right_bottom[64];
        snprintf(right_top, sizeof(right_top), "%s | %s",
                 advisorID, adv ? adv->name : "Advisor");
        snprintf(right_bottom, sizeof(right_bottom), "Assigned Students: %d", assignedCount);

        ui_clear();
        ui_banner("ADVISOR PORTAL", "Main > Advisor Dashboard", right_top, right_bottom);

        static const MenuItem advisor_items[] = {
            {1, "View My Profile", NULL},
            {2, "View My Assigned Students", NULL},
            {3, "Search Assigned Student", NULL},
            {4, "View Student Registration", NULL},
            {5, "Manage Registration Requests", NULL},
            {6, "Manage Registration (Override)", NULL},
            {7, "Manage Section Requests", NULL},
            {8, "View Reports", NULL},
            {0, "Logout", NULL},
        };

        if (pendingReg > 0 || pendingSec > 0)
            ui_info("Pending queue: %d Registration Request(s), %d Section Request(s)", pendingReg, pendingSec);

        choice = ui_menu_single("Advisor Actions", advisor_items, 9);

        switch (choice)
        {
        case 1:
        {
            Advisor *advisorTemp = findAdvisorByID(advisorID);
            if (advisorTemp != NULL)
                displayAdvisorDetails(advisorTemp);
            else
                ui_error("Advisor record not found!");
            ui_pause();
            break;
        }

        case 2:
            viewMyAssignedStudents(advisorID);
            ui_pause();
            break;

        case 3:
        {
            char searchID[21];
            readToken("Enter Student ID: ", searchID, 20);

            Student *studentTemp = findStudentByID(searchID);
            if (studentTemp != NULL && !strcmp(studentTemp->advisorID, advisorID))
            {
                ui_success("Student found!");
                displayStudentDetails(studentTemp);
            }
            else
            {
                ui_error("Student not found in your assigned student list!");
            }
            ui_pause();
            break;
        }

        case 4:
            viewStudentRegistrationForAdvisor(advisorID);
            ui_pause();
            break;

        case 5:
            manageRegistrationRequestsForAdvisor(advisorID);
            break;

        case 6:
            manageRegistrationForAdvisor(advisorID);
            break;

        case 7:
            manageSectionRequestsForAdvisor(advisorID);
            break;

        case 8:
            viewAdvisorReports(advisorID);
            break;

        case 0:
            ui_success("Logging out from Advisor Portal...");
            return;

        default:
            ui_error("Invalid choice! Try again.");
            ui_pause();
        }
    }
}

void viewMyAssignedStudents(char advisorID[])
{
    Advisor *advisorTemp = findAdvisorByID(advisorID);
    if (advisorTemp == NULL)
    {
        printError("Advisor not found!");
        return;
    }

    Student *studentTemp = studentHead;
    int count = 0;
    ui_card_begin("My Assigned Students");
    ui_card_linef("%s%-12s %-24s %-6s %-8s %-4s %-10s%s",
                  ui_c(C_BOLD), "Student ID", "Name", "Batch", "Section", "Sem", "Fee", ui_c(C_RESET));
    ui_card_divider();
    while (studentTemp != NULL)
    {
        if (!strcmp(studentTemp->advisorID, advisorID))
        {
            ui_card_linef("%-12s %-24.24s %-6d %-8s %-4d %s",
                          studentTemp->studentID, studentTemp->name,
                          studentTemp->batch,
                          studentTemp->section[0] == '\0' ? "-" : studentTemp->section,
                          studentTemp->currentSemester,
                          ui_status_badge(studentTemp->feeCleared ? "CLEARED" : "NOT CLEARED"));
            count++;
        }
        studentTemp = studentTemp->nxt;
    }
    if (count == 0)
        ui_card_linef("%sNo students are currently assigned to you.%s", ui_c(C_GRAY), ui_c(C_RESET));
    ui_card_divider();
    ui_card_linef("Total Assigned Students: %d", count);
    ui_card_end();
}



// STUDENT FUNCTION
void studentPanel(char studentID[])
{
    Student *temp = findStudentByID(studentID);
    if (temp == NULL)
    {
        ui_error("Student record not found!");
        ui_pause();
        return;
    }

    int choice;
    while (1)
    {
        temp = findStudentByID(studentID);
        if (temp == NULL)
            return;

        char sub[128], rtop[80], rbot[40];
        snprintf(sub, sizeof(sub), "Batch %d | Sec %s | Sem %d | Advisor: %s",
                 temp->batch,
                 temp->section[0] == '\0' ? "-" : temp->section,
                 temp->currentSemester,
                 temp->advisorID[0] == '\0' ? "-" : temp->advisorID);
        snprintf(rtop, sizeof(rtop), "%s | %s", temp->studentID, temp->name);
        snprintf(rbot, sizeof(rbot), "Fee: %s", temp->feeCleared ? "CLEARED" : "NOT CLEARED");

        float committedCredits = countRegisteredCredits(studentID) + countPendingCredits(studentID);

        ui_clear();
        ui_banner("STUDENT PORTAL", sub, rtop, rbot);
        ui_print_meter_line("Credits: ", committedCredits, 18.0f, 18, "cr",
                            !temp->feeCleared ? "Fee not cleared yet" : NULL);
        putchar('\n');

        static const MenuItem student_left[] = {
            {1, "My Profile", NULL},
            {2, "My Advisor", NULL},
            {3, "Batch & Section Info", NULL},
            {4, "Available Sections", NULL},
            {5, "Submit Section Preference", NULL},
            {6, "Section Request Status", NULL},
            {7, "Respond to Alt. Section", NULL},
            {8, "Request Section Change", NULL},
            {9, "Section Change Status", NULL},
            {10, "Available Courses (My Sem)", NULL},
            {11, "Search Course", NULL},
            {12, "View Course Details", NULL},
        };
        static const MenuItem student_right[] = {
            {13, "Submit Registration Request", NULL},
            {14, "Drop Course", NULL},
            {15, "My Registered Courses", NULL},
            {16, "Credit Summary & Meter", NULL},
            {17, "Waiting List Status", NULL},
            {18, "Registration History", NULL},
            {19, "Course Prerequisites", NULL},
            {20, "Registration Request Status", NULL},
            {21, "Respond to Advisor Suggestion", NULL},
            {22, "Academic Report (SGPA/CGPA)", NULL},
            {23, "Fee & Payment Status", NULL},
            {0, "Logout", NULL},
        };

        choice = ui_menu_grid("Profile & Sections", student_left, 12, 9,
                              "Courses & Registration", student_right, 12, 9);

        switch (choice)
        {
        case 1:
            displayStudentDetails(temp);
            ui_pause();
            break;

        case 2:
            if (temp->advisorID[0] == '\0')
            {
                ui_info("You do not have an assigned advisor yet.");
            }
            else
            {
                Advisor *advisorTemp = findAdvisorByID(temp->advisorID);
                if (advisorTemp != NULL)
                    displayAdvisorDetails(advisorTemp);
                else
                    ui_error("Your assigned advisor record was not found!");
            }
            ui_pause();
            break;

        case 3:
            ui_card_begin("Batch & Section Information");
            {
                char buf[32];
                snprintf(buf, sizeof(buf), "%d", temp->batch);
                ui_card_kv("Batch", buf);
                snprintf(buf, sizeof(buf), "%d", temp->currentSemester);
                ui_card_kv("Current Semester", buf);
                ui_card_kv("Section", temp->section[0] == '\0' ? "Not allocated yet" : temp->section);
            }
            ui_card_end();
            ui_pause();
            break;

        case 4:
            viewAvailableSectionsForStudent(studentID);
            ui_pause();
            break;

        case 5:
            submitSectionPreferences(studentID);
            ui_pause();
            break;

        case 6:
            viewSectionRequestStatus(studentID);
            ui_pause();
            break;

        case 7:
            respondToAlternativeSection(studentID);
            ui_pause();
            break;

        case 8:
            requestSectionChange(studentID);
            ui_pause();
            break;

        case 9:
            viewSectionChangeStatus(studentID);
            ui_pause();
            break;

        case 10:
            viewAvailableCoursesForSemester(studentID);
            ui_pause();
            break;

        case 11:
            searchCourse();
            ui_pause();
            break;

        case 12:
            viewCourseDetails();
            ui_pause();
            break;

        case 13:
            submitRegistrationRequest(studentID);
            ui_pause();
            break;

        case 14:
            dropCourseForStudent(studentID);
            ui_pause();
            break;

        case 15:
            viewRegisteredCoursesForStudent(studentID);
            ui_pause();
            break;

        case 16:
            viewTotalCreditsForStudent(studentID);
            ui_pause();
            break;

        case 17:
            viewWaitingListStatusForStudent(studentID);
            ui_pause();
            break;

        case 18:
            viewRegistrationHistoryForStudent(studentID);
            ui_pause();
            break;

        case 19:
            viewCoursePrerequisites();
            ui_pause();
            break;

        case 20:
            viewRegistrationRequestStatus(studentID);
            ui_pause();
            break;

        case 21:
            respondToAdvisorSuggestion(studentID);
            ui_pause();
            break;

        case 22:
            viewStudentAcademicReport(studentID);
            ui_pause();
            break;

        case 23:
            viewPaymentHistory(studentID);
            ui_pause();
            break;

        case 0:
            ui_success("Logging out from Student Panel...");
            return;

        default:
            ui_error("Invalid choice! Please try again.");
            ui_pause();
        }
    }
}


Student *findStudentByID(const char *studentID)
{
    return list_find(studentHead, match_student_id, studentID, offsetof(Student, nxt));
}

Advisor *findAdvisorByID(const char *advisorID)
{
    return list_find(advisorHead, match_advisor_id, advisorID, offsetof(Advisor, nxt));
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
    return s != NULL && s->advisorID[0] != '\0' && advisorExists(s->advisorID);
}

// COMMON FUNCTIONS (Admin & Advisor)
void viewAllStudents()
{
    if (studentHead == NULL)
    {
        printInfo("No students found in the system.");
        return;
    }

    int count = 0;
    Student *temp = studentHead;
    ui_card_begin("All Students");
    ui_card_linef("%s%-11s %-20s %-5s %-7s %-3s %-9s %-11s%s",
                  ui_c(C_BOLD), "ID", "Name", "Batch", "Section", "Sem", "Advisor", "Fee", ui_c(C_RESET));
    ui_card_divider();
    while (temp != NULL)
    {
        ui_card_linef("%-11s %-20.20s %-5d %-7s %-3d %-9s %s",
                      temp->studentID, temp->name, temp->batch,
                      temp->section[0] == '\0' ? "-" : temp->section,
                      temp->currentSemester,
                      temp->advisorID[0] == '\0' ? "-" : temp->advisorID,
                      ui_status_badge(temp->feeCleared ? "CLEARED" : "NOT CLEARED"));
        temp = temp->nxt;
        count++;
    }
    ui_card_divider();
    ui_card_linef("Total students in the system: %d", count);
    ui_card_end();
}

void searchStudent()
{
    if (studentHead == NULL)
    {
        printInfo("No students available to search.");
        return;
    }

    char searchID[21];
    readToken("Enter Student ID: ", searchID, 20);

    Student *temp = findStudentByID(searchID);
    if (temp != NULL)
    {
        printSuccess("Student found!");
        displayStudentDetails(temp);
        return;
    }
    ui_error("No student found with ID: %s", searchID);
}


// COMMON FUNCTIONS (Admin, Advisor & Student)
void displayStudentDetails(Student *student)
{
    char buf[64];
    ui_card_begin("Student Profile");
    ui_card_kv("Student ID", student->studentID);
    ui_card_kv("Name", student->name);
    snprintf(buf, sizeof(buf), "%d", student->batch);
    ui_card_kv("Batch", buf);
    ui_card_kv("Section", student->section[0] == '\0' ? "-" : student->section);
    snprintf(buf, sizeof(buf), "%d", student->currentSemester);
    ui_card_kv("Current Semester", buf);
    ui_card_kv("Email", student->email);
    ui_card_kv("Phone", student->phone);
    ui_card_kv("Advisor ID", student->advisorID[0] == '\0' ? "-" : student->advisorID);
    ui_card_kv_badge("Fee Status", student->feeCleared ? "CLEARED" : "NOT CLEARED");
    ui_card_end();
}

void displayAdvisorDetails(Advisor *advisor)
{
    ui_card_begin("Advisor Profile");
    ui_card_kv("Advisor ID", advisor->advisorID);
    ui_card_kv("Name", advisor->name);
    ui_card_kv("Email", advisor->email);
    ui_card_kv("Phone", advisor->phone);
    ui_card_end();
}



// Release Heap Memory of Admin, Student & Advisor (Singly) Linked Lists
void freeAdmins()
{
    list_free_all((void **)&adminHead, free, offsetof(Admin, nxt));
}

void freeStudents()
{
    list_free_all((void **)&studentHead, free, offsetof(Student, nxt));
}

void freeAdvisors()
{
    list_free_all((void **)&advisorHead, free, offsetof(Advisor, nxt));
}
