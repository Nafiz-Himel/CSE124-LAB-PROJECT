# Smoke Test Checklist

Build (from project root):
- `gcc -Wall -Wextra -Iinclude src/main.c src/utils.c src/reports.c src/dept_batch_section.c src/course.c src/registration.c src/section.c src/grades.c -o bin/app.exe`
- Back up `data/` manually before destructive tests; demo TXT files are maintained directly.

Admin:
- Login `A001` / `admin001`
- Manage Batches/Sections: add, view, delete guarded by dependencies; new sections always get capacity 40
- Add Course/Prerequisite, view, delete guarded by registrations/waitlist; courses show semester 1-12, not capacity
- Update Student: change current semester; verify it appears in profile and reports
- Assign Student to Advisor; students without advisors cannot submit requests
- Reports: generate summaries and export named report; course report shows per-section fill
- Confirm the Reports menu has Course/Registration Summary at 7, Section & Request Summary at 8, Registration History at 9, Student Academic Report at 10, and Export Last Report at 11; Data Integrity is absent
- Reports > Student Academic Report: view a student's grades, SGPA/CGPA, registrations, and request statuses; export the generated report
- Manage Student Grades: record a result for a registered course, update an attempt, and verify grades persist in `data/grades.txt`

Student:
- Login with a seeded student (`261-15-001` / `student001`)
- View profile with batch, section, and current semester
- View available sections, submit preference, view status
- Accept/reject alternative offer
- View available courses; confirm the list contains only the student's current-semester courses and shows prerequisite eligibility
- Submit registration request, view request status
- Try an ineligible-semester course and confirm rejection
- Try a course with an unsatisfied prerequisite and confirm rejection; verify a REGISTERED or COMPLETED prerequisite satisfies the requirement
- Try to exceed 18 credits with pending requests and confirm rejection
- Drop course, view credits/waitlist/history
- View Academic Report; confirm it only shows the logged-in student's grades, SGPA/CGPA, registrations, and requests
- Unassigned student: confirm registration and section requests are rejected

Advisor:
- Login with a seeded advisor (`ADV001` / `advisor001`)
- View assigned students and their registration (scoped)
- Manage Registration: view registrations/waitlists/requests for assigned students; override register/drop; reject a student assigned to another advisor
- View pending registration requests (assigned students only)
- View Reports > Assigned Student Academic Report; try an unassigned student ID and confirm access is denied
- View Reports > Assigned Students' Academic Summary and confirm only assigned students appear
- View Reports > Registration & Section Request Report; confirm WAITING registrations and ALT_OFFERED section requests are visible only for assigned students
- Generate an Advisor report, use View Reports > Export Last Report, and confirm the exported file contains only that advisor's assigned-student report
- Approve a request; verify registration created in the student's section
- Approve one request while other requests remain pending/suggested; verify committed credits stay at or below 18 for that semester
- Reject a request; verify status and history entry
- Manage Section Requests: view pending requests, approve/reject/offer alternative only for assigned students; reject another student's request ID

Data files:
- Verify updates in `data/*.txt` and exports in `reports/`
- Confirm `data/courses.txt` is `code|name|credits|semester`
- Confirm `data/registrations.txt` is `studentID|courseCode|section|status`
- Confirm `data/history.txt` is `studentID|action|courseCode|section`
