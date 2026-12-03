# Smoke Test Checklist

Run all commands from `student-course-registration-system/`.

## Build

- Back up `data/` manually before destructive tests; demo TXT files are maintained directly.
- Build with GNU Make:
  - `make`
- Or build directly with all implementation files:
  - `gcc -Wall -Wextra -Iinclude src/main.c src/utils.c src/reports.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c src/payment.c src/list.c src/ui.c -o bin/app.exe`
- Run the automated registration-rule tests:
  - `make test`
- Confirm the build reports no warnings or errors.
- Launch with `./bin/app.exe`.

## Admin

- Login `A001` / `admin001`.
- Manage Batches/Sections: add, view, and delete; deletion is guarded by dependencies; new sections get capacity 40.
- Add Course/Prerequisite, view, and delete; deletion is guarded by registrations/waitlists; courses show semester 1-12, not capacity.
- Update Student: verify the menu order is Student ID, Name, Batch, Section, Current Semester, Email, Phone, Advisor ID, Fee Status.
- Update Student > Current Semester: change it and verify it appears in the profile and reports.
- Update Student > Section:
  - With fee NOT CLEARED, assigning a non-empty section is rejected.
  - Clearing the section with `-` still works.
  - With fee CLEARED, assigning a valid section works and a full section is rejected.
- Update Student > Student ID: rename a student, then confirm the new ID appears in `students.txt`, registrations, waitlists, history, registration requests, section requests, grades, and payments.
- Assign Student to Advisor:
  - With fee NOT CLEARED, assignment is rejected.
  - Clearing the advisor with `-` still works.
  - With fee CLEARED, assignment succeeds.
  - Reassigning a fixed advisor after semester 1 is rejected by the assignment screen.
- Manage Fees / Payments:
  - Record a partial payment and confirm status `PARTIAL` and `feeCleared = 0`.
  - Complete the remaining balance and confirm status `PAID` and `feeCleared = 1`.
  - Use Mark Fee Cleared / Uncleared (Manual) and confirm `students.txt` updates.
- Reports: generate summaries and export a named report; the course report shows per-section fill.
- Confirm the Reports menu has Course/Registration Summary at 7, Section & Request Summary at 8, Registration History at 9, Student Academic Report at 10, and Export Last Report at 11; Data Integrity is absent.
- Reports > Student Academic Report: view a student's grades, SGPA/CGPA, registrations, and request statuses.
- Manage Student Grades: record a result for a registered course, update an attempt, and verify grades persist in `data/grades.txt`.

## Student

- Login with a seeded student (`261-15-001` / `student001`).
- View profile with batch, section, current semester, advisor, and fee status.
- With fee NOT CLEARED (set by an admin):
  - Submit Section Preference is rejected.
  - Request Section Change is rejected.
  - Respond to Alt. Section acceptance is rejected.
  - Submit Registration Request is rejected.
  - The existing section and advisor are preserved.
- With fee CLEARED:
  - View available sections and submit a section preference; verify status `PENDING`.
  - Accept or reject an alternative offer and verify the resulting status and section.
  - Request a section change and verify it appears in Section Change Status.
- View available courses; confirm the list contains only the student's current-semester courses and shows prerequisite eligibility.
- Submit a registration request and view request status (`PENDING`).
- Respond to an advisor suggestion; verify `ACCEPTED` or `REJECTED` and the request status update.
- Try an ineligible-semester course and confirm rejection.
- Try a course with an unsatisfied prerequisite and confirm rejection; verify a REGISTERED or `COMPLETED` prerequisite satisfies the requirement.
- Try to exceed 18 credits with pending requests and confirm rejection.
- Drop a course; view credits, waitlist status, and registration history.
- View Academic Report; confirm it shows only the logged-in student's grades, SGPA/CGPA, registrations, and requests.
- View Fee & Payment Status; confirm the current-semester due, paid, balance, and clearance badge.
- Unassigned student: assign no advisor (or clear the advisor as admin), then confirm registration and section requests are rejected.

## Advisor

- Login with a seeded advisor (`ADV001` / `advisor001`).
- View assigned students and their registration (scoped).
- Search an assigned student; confirm a student assigned to another advisor is rejected.
- Manage Registration: view registrations/waitlists/requests for assigned students; override register/drop; reject a student assigned to another advisor.
- View pending registration requests (assigned students only).
- Approve a request; verify a REGISTERED record is created in the student's section.
- Suggest an alternative section; confirm the student can accept it, then use Complete Registration to finish the request.
- Approve one request while other requests remain pending/suggested; verify committed credits stay at or below 18 for that semester.
- Reject a request; verify status and history entry.
- Manage Section Requests: view pending requests, approve/reject/offer an alternative only for assigned students; reject another student's request ID.
- Set an assigned student's fee to NOT CLEARED, then try to approve that student's pending section request; confirm approval is blocked.
- View Reports > Assigned Student Academic Report; try an unassigned student ID and confirm access is denied.
- View Reports > Assigned Students' Academic Summary and confirm only assigned students appear.
- View Reports > Registration & Section Request Report; confirm WAITING registrations and ALT_OFFERED section requests are visible only for assigned students.
- Generate an Advisor report, use View Reports > Export Last Report, and confirm the exported file contains only that advisor's assigned-student report.

## Data files

- Verify updates in `data/*.txt` and exports in `reports/`.
- Confirm `data/students.txt` is `studentID|name|batch|section|currentSemester|email|phone|advisorID|advisorFixed|feeCleared|password` with 11 fields per row.
- Confirm `data/admins.txt` is `adminID|name|email|password`.
- Confirm `data/advisors.txt` is `advisorID|name|email|phone|password`.
- Confirm `data/batches.txt` is `batchYear`.
- Confirm `data/sections.txt` is `batchYear|sectionName|capacity`.
- Confirm `data/courses.txt` is `code|name|credits|semester`.
- Confirm `data/prerequisites.txt` is `courseCode|prereqCode`.
- Confirm `data/registrations.txt` is `studentID|courseCode|section|status`.
- Confirm `data/waitlists.txt` is `studentID|courseCode|section`.
- Confirm `data/history.txt` is `studentID|action|courseCode|section`.
- Confirm `data/registration_requests.txt` is `requestID|studentID|courseCode|courseTitle|semester|preferredSection|advisorSuggestedSection|studentResponse|status`.
- Confirm `data/section_requests.txt` is `requestID|studentID|batch|preferredSection|alternativeSection|status`.
- Confirm `data/grades.txt` is `studentID|courseCode|semester|attempt|letterGrade`.
- Confirm `data/payments.txt` is `studentID|semester|amount|paidAmount|status|dueDate|paidDate`; it is created after the first payment.
- Confirm empty optional fields (section, advisor, suggested section, alternative section, response) are stored as `-`.
- Confirm the seeded database has 143 students.
