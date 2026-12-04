# Student Course Registration System

CSE124 - Data Structure Lab project. A console-based course registration system written in C for CSE department students, with role-specific portals for admins, advisors, and students.

This file documents the complete codebase in [`student-course-registration-system/`](student-course-registration-system/). All commands below are run from that directory unless stated otherwise.

## Contents

- [Overview](#overview)
- [Repository layout](#repository-layout)
- [Quick start](#quick-start)
- [Roles and features](#roles-and-features)
- [Business rules](#business-rules)
- [Data structures](#data-structures)
- [System Design](#system-design)
- [Data files](#data-files)
- [Demo accounts](#demo-accounts)
- [Reports and exports](#reports-and-exports)
- [Tests](#tests)
- [Troubleshooting](#troubleshooting)

## Overview

The system models an academic registration workflow:

- Admins maintain students, advisors, batches, sections, courses, prerequisites, grades, and fees.
- Advisors handle registration and section requests for students assigned to them.
- Students submit section and course requests, respond to advisor suggestions, track waitlists, and view academic reports.

Everything is persisted in plain TXT files under `data/`. Reports are written to `reports/`. The application has no database dependency.

## Repository layout

```text
student-course-registration-system/
├── bin/                       # Compiled executables (app.exe, test runner)
├── build/                     # Reserved for intermediate build output
├── data/                      # TXT persistence layer (the "database")
├── docs/
│   ├── project-proposal.pdf
│   ├── system-design.pdf      # 5-page A4 landscape design diagrams
│   └── SMOKE_TEST.md          # Manual end-to-end checklist
├── include/                   # Headers and shared type definitions
│   ├── course.h               # Course and Prerequisite types/API
│   ├── dept_batch_section.h   # Batch, Section types/API; SECTION_CAPACITY
│   ├── grades.h               # GradeRecord type, GPA/CGPA API
│   ├── list.h                 # Generic singly linked-list helpers
│   ├── payment.h              # Payment type, fee-clearance API
│   ├── registration.h         # Registration, WaitQueue, History, RegistrationRequest types/API
│   ├── reports.h              # Report generation/export API
│   ├── section.h              # SectionRequest type and request workflow API
│   ├── types.h                # Admin, Student, Advisor types and shared globals
│   ├── ui.h                   # Console UI primitives, menus, colors, badges
│   └── utils.h                # Validated input helpers
├── reports/                   # Generated reports and named exports
├── src/                       # Implementation files (one per module)
├── tests/
│   └── registration_rules_test.c
├── Makefile
└── (app executables at project root: registration_system.exe, etc.)
```

### Source modules

| File | Responsibility |
|---|---|
| `src/main.c` | Program entry, role-based login, loading/saving account data, admin panel, advisor panel, student panel, student/advisor CRUD, advisor assignment, student ID rename cascade |
| `src/utils.c` | Validated input helpers (`readToken`, `readLine`, `readInt`, `readIntRange`, `readFloat`, confirmations) |
| `src/ui.c` | Screen clearing, banners, menus, cards, tables, meters, status badges, colors |
| `src/list.c` | Reusable singly linked-list append/find/count/free operations |
| `src/dept_batch_section.c` | Batch and section management, capacity checks, section lookup |
| `src/course.c` | Course and prerequisite management, 12-semester offering map, prerequisite checks |
| `src/registration.c` | Registrations, waitlists, history, registration requests, eligibility validation, advisor registration actions |
| `src/section.c` | Section preferences, section change requests, advisor approval/rejection/alternative offers |
| `src/grades.c` | Grade attempts, SGPA/CGPA calculation, grade-dependent eligibility helpers |
| `src/payment.c` | Semester fee records, payment recording, manual fee-clearance flag |
| `src/reports.c` | Admin, advisor, and student reports plus report export |

## Quick start

Requirements: GCC (MinGW on Windows) and optional GNU Make.

```bash
cd student-course-registration-system
make
./bin/app.exe
```

Equivalent direct build (all implementation files are required for linking):

```bash
gcc -Wall -Wextra -Iinclude src/main.c src/utils.c src/reports.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c src/payment.c src/list.c src/ui.c -o bin/app.exe
```

Other Make targets:

```bash
make test    # build and run registration rule tests
make run     # build and launch the application
make clean   # remove bin/app.exe and bin/registration_rules_test.exe
```

Run the program from `student-course-registration-system/` so that relative paths such as `data/students.txt` and `reports/last_report.txt` resolve correctly.

## Roles and features

### Admin

- Add, view, search, update, and delete students and advisors.
- Update student fields in a fixed order: Student ID, Name, Batch, Section, Current Semester, Email, Phone, Advisor ID, Fee Status.
- Change a student ID: the new ID is validated, duplicates are rejected, and references are updated in registrations, waitlists, history, registration requests, section requests, grades, and payments.
- Assign students to advisors, view assigned students, advisor workload, and unassigned students.
- Manage batches and sections (sections are created with a default capacity of 40).
- Manage courses and prerequisites.
- Record/update letter grades and view student results.
- Record or manually set fee clearance, and view payment history.
- Generate and export all system reports.

### Advisor

- View profile and assigned students (including fee badges).
- Search an assigned student and view that student's registration.
- Manage registration requests: view active requests, approve, suggest an alternative section, complete registration after student acceptance, or reject.
- Override registration/drop for assigned students.
- Manage section requests: view pending requests, approve, reject, or offer an alternative section.
- View and export reports scoped to assigned students.

Advisor actions are scoped: requests belonging to students assigned to another advisor are rejected.

### Student

- View profile, advisor, batch/section information, and available sections.
- Submit a section preference, check request status, respond to alternative offers, request a section change, and check change status.
- Browse courses offered in the current semester, search courses, view details, and view prerequisite chains.
- Submit a registration request, check its status, and respond to an advisor's suggested section.
- Drop courses and view registrations, credit summary/meter, waitlist status, and registration history.
- View semester SGPA and cumulative CGPA through the academic report.
- View fee and payment status.

## Business rules

### Registration

- A student can request only courses offered in their current semester (1-12).
- Prerequisites must be satisfied by a REGISTERED course, a legacy `COMPLETED` record, or a passing grade.
- A student cannot request a course already registered, waitlisted, or pending approval.
- Registered credits plus pending/suggested credits plus the new course must not exceed **18.0**.
- Capacity is **section-wise**, not course-wide: each section holds up to 40 students. An advisor override registration for a full section goes to that course-section's FIFO waitlist; a student-submitted request for a full section is rejected so the advisor can suggest an alternative section. A drop promotes the next waitlisted student.
- Students need an assigned advisor before submitting registration requests.
- Student-submitted registration requests require `feeCleared = 1`.
- Advisor override registration is an administrative action and is not fee-gated.

### Sections and fees

- A student with `feeCleared = 0` cannot obtain or change a section.
- The fee gate is enforced when:
  - a student submits a section preference or requests a section change,
  - a student accepts an alternative-section offer,
  - an advisor approves a section request,
  - an admin assigns a non-empty section in Update Student.
- A section can always be cleared with `-`, regardless of fee status.
- A student who already has a section keeps it when a later semester's fee is not cleared; the rule blocks new allocation/change, not historical data.
- New students start with no section when their fee is not cleared.

### Advisors

- An advisor can be assigned or changed only when `feeCleared = 1`; clearing an advisor with `-` is always allowed.
- An advisor assigned at semester 1 is marked `advisorFixed = 1`. The dedicated assignment screen will not reassign a fixed advisor after semester 1.
- Later uncleared fees do not remove or replace an existing advisor.

### Grades

- SGPA is calculated per semester using credit-weighted grade points.
- CGPA uses the highest recorded attempt per course; failed grades contribute zero points but their credits remain in the denominator.
- Letter grade scale: `A+` 4.00, `A` 3.75, `A-` 3.50, `B+` 3.25, `B` 3.00, `B-` 2.75, `C+` 2.50, `C` 2.25, `D` 2.00, `F` 0.00.

### Common status values

| Area | Values |
|---|---|
| Registration | `REGISTERED`, `WAITING`, `DROPPED` |
| Registration request | `PENDING`, `SUGGESTED`, `COMPLETED`, `REJECTED` |
| Registration request response | `ACCEPTED`, `REJECTED` |
| Section request | `PENDING`, `ALT_OFFERED`, `APPROVED`, `REJECTED` |
| Payment | `PENDING`, `PARTIAL`, `PAID` |
| Fee display | `CLEARED`, `NOT CLEARED` (derived from `Student.feeCleared`) |

`make test` exercises eligibility rules including prerequisite state, semester offering, credit limits, section capacity, and GPA/CGPA calculation.

## Data structures

- **Singly linked list** - admins, students, advisors, batches, sections, courses, prerequisites, registrations, registration requests, section requests, grades, payments.
- **Queue (FIFO)** - one waitlist queue per course + section combination.
- **Stack (LIFO)** - registration and section action history.
- No hash table, BST, or directed graph is used.

Shared linked-list utilities live in `src/list.c`; entity-specific operations live in their respective modules.

## System Design

The system has a thin console presentation layer, a set of domain modules, shared list/input/UI services, and a plain-text persistence layer. All mutable state is loaded into memory at startup and written back to `data/*.txt` after each mutating operation.

```mermaid
flowchart TD
    subgraph Portals["Role Portals"]
        A["Administrator"]
        B["Advisor"]
        S["Student"]
    end
    subgraph Domain["Application / Domain Modules"]
        R["registration.c"]
        SC["section.c"]
        PM["payment.c"]
        GR["grades.c"]
        CO["course.c"]
        DB["dept_batch_section.c"]
        RP["reports.c"]
    end
    subgraph Shared["Shared Services"]
        LS["list.c"]
        UT["utils.c"]
        UI["ui.c"]
        TY["types.h"]
    end
    subgraph Persist["Persistence"]
        TXT[("data/*.txt")]
        REP[("reports/*.txt")]
    end
    Portals --> Domain --> Shared --> Persist
```

Core entity relationships:

```mermaid
erDiagram
    ADVISOR  ||--o{ STUDENT      : advises
    BATCH    ||--o{ STUDENT      : groups
    BATCH    ||--o{ SECTION      : contains
    SECTION  |o--o{ STUDENT      : assigned
    STUDENT  ||--o{ REGISTRATION : submits
    COURSE   ||--o{ REGISTRATION : receives
    STUDENT  ||--o{ GRADE        : earns
    COURSE   ||--o{ GRADE        : graded_in
    STUDENT  ||--o{ PAYMENT      : pays
    COURSE   ||--o{ PREREQUISITE : requires
```

The full 5-page A4 landscape set (system architecture, module dependencies, role interaction, fee-gated registration/section flow, and data model) is in [`docs/system-design.pdf`](student-course-registration-system/docs/system-design.pdf).

## Data files

All files are pipe-delimited. `-` represents an empty optional value (for example, no section, no advisor, no suggested section, or no alternative section).

| File | Format |
|---|---|
| `data/admins.txt` | `adminID|name|email|password` |
| `data/students.txt` | `studentID|name|batch|section|currentSemester|email|phone|advisorID|advisorFixed|feeCleared|password` |
| `data/advisors.txt` | `advisorID|name|email|phone|password` |
| `data/batches.txt` | `batchYear` |
| `data/sections.txt` | `batchYear|sectionName|capacity` |
| `data/courses.txt` | `code|name|credits|semester` |
| `data/prerequisites.txt` | `courseCode|prereqCode` |
| `data/registrations.txt` | `studentID|courseCode|section|status` |
| `data/waitlists.txt` | `studentID|courseCode|section` (file order is queue order) |
| `data/history.txt` | `studentID|action|courseCode|section` (file is chronological; loaded into a stack) |
| `data/registration_requests.txt` | `requestID|studentID|courseCode|courseTitle|semester|preferredSection|advisorSuggestedSection|studentResponse|status` |
| `data/section_requests.txt` | `requestID|studentID|batch|preferredSection|alternativeSection|status` |
| `data/grades.txt` | `studentID|courseCode|semester|attempt|letterGrade` |
| `data/payments.txt` | `studentID|semester|amount|paidAmount|status|dueDate|paidDate` |

Notes:

- `advisorFixed` and `feeCleared` are `1` or `0`.
- `payments.txt` is created on the first payment record; it is absent in a fresh checkout.
- Mutating operations rewrite the affected TXT files. Back up `data/` before destructive tests.
- The seeded database currently contains 143 students (IDs `261-15-001` through `261-15-143`).

## Demo accounts

| Role | ID | Password |
|---|---|---|
| Admin | `A001` | `admin001` |
| Advisor | `ADV001` | `advisor001` |
| Student | `261-15-001` | `student001` |

These are demo credentials stored in plain text in `data/`; do not reuse them for real accounts.

## Reports and exports

Admin reports (`View & Export Reports`):

1. System Summary
2. All Students
3. Students by Batch/Section
4. Advisor Workload
5. Unassigned Students
6. Advisor Detail
7. Course/Registration Summary
8. Section & Request Summary
9. Registration History
10. Student Academic Report
11. Export Last Report

Advisor reports:

1. Assigned Student Academic Report
2. Assigned Students' Academic Summary
3. Registration & Section Request Report
4. Export Last Report

Students can generate their own academic report from the student portal. Each generated report overwrites `reports/last_report.txt`; exporting asks for a name and copies that file to `reports/<name>.txt`.

## Tests

```bash
make test
```

`tests/registration_rules_test.c` runs focused assertions against `validateRegistrationEligibility` and the GPA helpers without touching the live `data/` files. `docs/SMOKE_TEST.md` contains the manual end-to-end checklist for all three roles.

## Troubleshooting

- **Run from the project directory.** Commands such as `./bin/app.exe` assume the working directory contains `data/`, `reports/`, and `reports/last_report.txt`.
- **`Permission denied` while linking `bin/app.exe`.** Close any running `app.exe` instance, then rebuild.
- **Windows runtime launch restrictions.** Some systems block executables launched by policy; compiling with GCC still works.
- **Missing `data/payments.txt`.** Expected until the first payment is recorded.
- **Data drift after a running app saves.** Close the app before editing TXT files directly, or your changes may be overwritten by the app's in-memory state.
- **Student deletion** removes the student record, registrations, registration/section requests, and grades, and promotes waitlisted students where applicable. History entries remain as an audit trail.
