# Student Course Registration System

CSE124 - Data Structure Lab project: a console-based course registration system in C for CSE department students only.

## Implemented Modules
- Role-based login (Admin/Student/Advisor)
- Batch / Section management (LL, TXT persistence, fixed 40-student section capacity)
- Course & prerequisite management (LL, explicit 12-semester offering map)
- Registration request workflow (students see and request current-semester courses only, with prerequisite and credit validation; advisor actions are scoped to assigned students)
- Registration management (advisor override register/drop, scoped registrations/waitlists/requests)
- Registration, waitlist, and history (LL + Queue FIFO + Stack LIFO, keyed by course + section)
- Section request workflow (submit requires an advisor; advisor approve/reject/alternative and change request, scoped to assigned students)
- Student results (admin records/updates letter-grade attempts; students view semester SGPA and cumulative CGPA)
- Role-specific reports (admins can view any student's academic report; advisors can view/export assigned-student academic summaries, registrations, waitlists, and section offers; students can view only their own academic report)
- Reports and export (`reports/last_report.txt`, named export)

## Rules
- A student can request only courses offered in their current semester.
- Registered/waitlisted + pending/suggested request credits must not exceed 18.0 per semester.
- Prerequisites must be satisfied by a REGISTERED course or a passing grade (legacy COMPLETED records without grades remain valid).
- SGPA is calculated per semester using credit-weighted course grades; CGPA uses the highest recorded attempt per course, with failed grades contributing zero points and retaining the course credits in the denominator.
- Letter-grade scale: A+ 4.00, A 3.75, A- 3.50, B+ 3.25, B 3.00, B- 2.75, C+ 2.50, C 2.25, D 2.00, F 0.00.
- Course capacity is section-wise: each batch section has capacity 40; no course-wide capacity exists.
- Admin sets/promotes a student's current semester and assigns students to advisors.
- Advisors manage registration and section requests only for students assigned to them.
- Student academic reports include grade attempts, semester SGPA, overall CGPA, current registrations, and request statuses.
- A student must have an assigned advisor before submitting registration or section requests.

## Data Structures
- **Singly Linked List**: admins, students, advisors, batches, sections, courses, prerequisites, registrations, registration requests, section requests
- **Queue (FIFO)**: per-course-per-section waitlist
- **Stack (LIFO)**: registration/section action history

No Hash Table, BST, or Directed Graph used.

## Build & Run
```powershell
gcc -Wall -Wextra -Iinclude src/main.c src/utils.c src/reports.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c -o bin/app.exe
./bin/app.exe
```
Or (requires GNU make on PATH):
```powershell
make
./bin/app.exe
```
Run focused eligibility tests with `make test`.
Run from `student-course-registration-system` so relative `data/` and `reports/` paths resolve.

## Data Files
- `data/admins.txt`, `data/students.txt`, `data/advisors.txt`
- `data/batches.txt`, `data/sections.txt`
- `data/courses.txt`, `data/prerequisites.txt`
- `data/registrations.txt`, `data/waitlists.txt`, `data/history.txt`
- `data/registration_requests.txt`, `data/section_requests.txt`
- `data/grades.txt` (`studentID|courseCode|semester|attempt|letterGrade`)

Demo TXT files are maintained directly in `data/`; no external generator is required. Back up `data/` before destructive tests.

## Notes
- Input uses validated helpers in `src/utils.c`.
- Mutating operations save to TXT files.
- Runtime executable launch may be blocked on systems with Device Guard policy; compilation is supported via GCC.
