// Features:
// - 64 seeded students (alphabetical names, rolls 1602-24-737-001 .. -064)
// - 8 subjects per student
// - Subject-wise PASS/FAIL and GRADE shown
// - CGPA calculated only when student passes all subjects; otherwise "-"
// - Revaluation: multi-subject, one-time per subject, undo supported
// - Ranking: CGPA-first (desc), failures last by total desc

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STUDENTS 64
#define MAX_SUB 8
#define MAX_NAME 64
#define MAX_ROLL 32

typedef struct {
    char roll[MAX_ROLL];
    char name[MAX_NAME];
    int nsub;
    int marks[MAX_SUB];
    char sub_grade[MAX_SUB][3];
    int reval_done[MAX_SUB];
    int total;
    float cgpa;
} Student;

static Student students[MAX_STUDENTS];
static int n_students = 0;

static int clamp_int(int x,int lo,int hi){ return x<lo?lo:(x>hi?hi:x); }

static void compute_sub_grade(int m, char out[3]){
    if(m >= 90) strcpy(out,"A+");
    else if(m >= 80) strcpy(out,"A");
    else if(m >= 70) strcpy(out,"B+");
    else if(m >= 60) strcpy(out,"B");
    else if(m >= 50) strcpy(out,"C");
    else if(m >= 40) strcpy(out,"D");
    else strcpy(out,"F");
}

static void compute_student(Student *s){
    int sum = 0, fails = 0;
    for(int i=0;i<s->nsub;i++){
        int m = clamp_int(s->marks[i], 0, 100);
        s->marks[i] = m;
        compute_sub_grade(m, s->sub_grade[i]);
        if(m < 40) fails++;
        sum += m;
    }
    s->total = sum;
    if(fails == 0) s->cgpa = (sum / (float)s->nsub) / 10.0f;
    else s->cgpa = 0.0f;
}

static void print_cgpa_display(const Student *s){
    if(s->cgpa <= 0.0f) printf("  -   ");
    else printf("%5.2f", s->cgpa);
}

static void gen_roll(int num, char out[]){
    sprintf(out,"1602-24-737-%03d", num);
}

static int idx_by_roll(const char *r){
    for(int i=0;i<n_students;i++)
        if(strcmp(students[i].roll, r) == 0) return i;
    return -1;
}

/* Undo Stack */
typedef struct {
    Student snap;
    int index;
} UndoAction;

static UndoAction undo_stack[256];
static int undo_top = 0;

static void push_undo(const Student *snap, int index){
    undo_stack[undo_top].snap = *snap;
    undo_stack[undo_top].index = index;
    undo_top++;
}

static int pop_undo(UndoAction *out){
    if(undo_top == 0) return 0;
    undo_top--;
    *out = undo_stack[undo_top];
    return 1;
}

/* Queue*/
static int qarr[256], qf = 0, qr = 0, qsz = 0;
static void q_push(int x){ qarr[qr]=x; qr=(qr+1)%256; qsz++; }
static int q_pop(){ if(qsz==0) return -1; int v=qarr[qf]; qf=(qf+1)%256; qsz--; return v; }

/* Printing helpers */
static void print_header(const char *title){
    printf("\n==== %s ====\n", title);
    printf("%-18s | %-20s | %-6s\n", "ROLL", "NAME", "CGPA");
    printf("-------------------------------------------------\n");
}

static void print_row(const Student *s){
    printf("%-18s | %-20s | ", s->roll, s->name);
    print_cgpa_display(s);
    printf("\n");
}

static void seed_demo(void){
    const char *names_sorted[64] = {
        "Abhinav","Aditya","Aman","Amit","Anil","Ankit","Arjun","Arvind",
        "Ashok","Bhavesh","Charan","Deepak","Devender","Dinesh","Gautam","Gaurav",
        "Gokesh","Hardik","Harish","Hrithik","Ishan","Jatin","Jitesh","Kapil",
        "Karan","Krishna","Kuldeep","Kunal","Lakshay","Lohit","Mahesh","Mallesh",
        "Manoj","Manish","Mukesh","Nidhin","Pawan","Prakash","Praveen","Preetam",
        "Rahul","Rajat","Raghav","Ravindra","Rituraj","Rohin","RohitS","Roshan",
        "Sahil","Saket","Sameer","Sandeep","Sanjay","Shubham","Shivam","Sourabh",
        "Suresh","Tarun","Umesh","Vignesh","Vikram","Virat","Vishal","Yogesh"
    };

    srand((unsigned)time(NULL));
    n_students = 0;

    for(int i=0;i<MAX_STUDENTS;i++){
        Student s;
        memset(&s, 0, sizeof(s));
        gen_roll(i+1, s.roll);
        strncpy(s.name, names_sorted[i], MAX_NAME-1);
        s.nsub = MAX_SUB;

        for(int j=0;j<MAX_SUB;j++){
            int m;
            if(i % 8 == 0) m = 5 + rand()%25;
            else m = 35 + rand()%66;
            s.marks[j] = clamp_int(m,0,100);
            s.reval_done[j] = 0;
        }

        compute_student(&s);
        students[n_students++] = s;
    }
}

static void display_all(void){
    print_header("ALL STUDENTS CGPA");
    for(int i=0;i<n_students;i++) print_row(&students[i]);
}

/* ---------------------------- -----------------------------
   REVALUATION SCREEN SHOWS: MARK | GRADE | PASS/FAIL
   ------------------------------------------------------------------------- */
static void combined_revaluation(void){
    char roll[MAX_ROLL];
    printf("Enter roll for revaluation: ");
    if(scanf("%31s", roll) != 1){ while(getchar()!='\n'); printf("Invalid input\n"); return; }

    int idx = idx_by_roll(roll);
    if(idx == -1){ printf("Student not found\n"); return; }

    Student *s = &students[idx];

    static const char *subjects[MAX_SUB] = {
        "OBJECT ORIENTED PROGRAMMING",
        "DATA STRUCTURES",
        "DISCRETE MATHEMATICS",
        "DIGITAL ELECTRONICS & LOGIC DESIGN",
        "OPEN ELECTIVE-I",
        "CRITICAL THINKING",
        "NETWORK ENGINEERING",
        "SDC-IV (TECHNICAL SKILLS-III)"
    };

    printf("\nStudent: %s (%s)\n", s->name, s->roll);
    printf("--------------------------------------------------------------------------\n");
    printf("%-45s | %-5s | %-5s | %-6s\n", "SUBJECT", "MARK", "GRADE", "STAT");
    printf("--------------------------------------------------------------------------\n");

    for(int i=0;i<MAX_SUB;i++){
        printf("%-45s | %3d   | %-5s | %s\n",
               subjects[i], s->marks[i], s->sub_grade[i],
               (s->marks[i] >= 40 ? "PASS" : "FAIL"));
    }
    printf("--------------------------------------------------------------------------\n");

    int count;
    printf("How many subjects do you want to apply for revaluation? ");
    if(scanf("%d", &count) != 1){ while(getchar()!='\n'); printf("Invalid\n"); return; }
    if(count < 1 || count > MAX_SUB){ printf("Invalid number\n"); return; }

    for(int k=0;k<count;k++){
        int sub;
        printf("\nEnter subject number to re-evaluate (1-%d): ", MAX_SUB);
        if(scanf("%d", &sub) != 1){ while(getchar()!='\n'); printf("Invalid\n"); continue; }
        if(sub < 1 || sub > MAX_SUB){ printf("Invalid subject number\n"); continue; }

        int sub_idx = sub - 1;

        if(s->reval_done[sub_idx]){
            printf("Subject %d already revaluated once. Skipping.\n", sub);
            continue;
        }

        Student before = *s;

        printf("Before Revaluation: Subject %d marks = %d, Grade = %s, CGPA = ",
               sub, before.marks[sub_idx], before.sub_grade[sub_idx]);
        print_cgpa_display(&before);
        printf("\n");

        q_push(idx);
        int r = q_pop();

        int inc = rand() % 6;
        int old = students[r].marks[sub_idx];
        int updated = clamp_int(old + inc, 0, 100);

        students[r].marks[sub_idx] = updated;

        compute_student(&students[r]);

        push_undo(&before, r);
        students[r].reval_done[sub_idx] = 1;

        printf("After Revaluation (+%d): Subject %d = %d, Grade = %s, CGPA = ",
               inc, sub, students[r].marks[sub_idx], students[r].sub_grade[sub_idx]);
        print_cgpa_display(&students[r]);
        printf("\n");
    }
}

/* Undo */
static void undo_last(void){
    UndoAction act;
    if(!pop_undo(&act)){ printf("Nothing to undo\n"); return; }
    students[act.index] = act.snap;
    printf("Undo applied for roll %s\n", students[act.index].roll);
}

/* Ranking */
static int compare_for_rank(int a, int b){
    int a_has = (students[a].cgpa > 0.0f);
    int b_has = (students[b].cgpa > 0.0f);

    if(a_has != b_has) return a_has - b_has;

    if(a_has){
        if(students[a].cgpa != students[b].cgpa)
            return (students[a].cgpa > students[b].cgpa) ? 1 : -1;
        if(students[a].total != students[b].total)
            return (students[a].total > students[b].total) ? 1 : -1;
        return -strcmp(students[a].roll, students[b].roll);
    } else {
        if(students[a].total != students[b].total)
            return (students[a].total > students[b].total) ? 1 : -1;
        return -strcmp(students[a].roll, students[b].roll);
    }
}

static void heapify_idx(int arr[], int n, int i){
    int largest = i, l = 2*i+1, r = 2*i+2;
    if(l<n && compare_for_rank(arr[l],arr[largest])>0) largest=l;
    if(r<n && compare_for_rank(arr[r],arr[largest])>0) largest=r;
    if(largest!=i){
        int tmp=arr[i]; arr[i]=arr[largest]; arr[largest]=tmp;
        heapify_idx(arr,n,largest);
    }
}

static void rank_and_display(void){
    if(n_students == 0){ printf("No students\n"); return; }
    int n=n_students;
    int *arr=malloc(sizeof(int)*n);

    for(int i=0;i<n;i++) arr[i]=i;
    for(int i=n/2-1;i>=0;i--) heapify_idx(arr,n,i);

    for(int i=n-1;i>0;i--){
        int tmp=arr[0]; arr[0]=arr[i]; arr[i]=tmp;
        heapify_idx(arr,i,0);
    }

    print_header("RANK LIST");
    for(int r=0;r<n;r++) print_row(&students[arr[n-1-r]]);

    free(arr);
}

/* Promoted / Not Promoted */
static void display_promoted(void){
    print_header("PROMOTED STUDENTS LIST");
    for(int i=0;i<n_students;i++){
        int fails=0;
        for(int j=0;j<MAX_SUB;j++) if(students[i].marks[j] < 40) fails++;
        if(fails < 5) print_row(&students[i]);
    }
}

static void display_not_promoted(void){
    print_header("NOT PROMOTED STUDENTS LIST");
    for(int i=0;i<n_students;i++){
        int fails=0;
        for(int j=0;j<MAX_SUB;j++) if(students[i].marks[j] < 40) fails++;
        if(fails >= 5) print_row(&students[i]);
    }
}

/* ---------------------------- -----------------------------
   INDIVIDUAL RESULT: PRINTS MARK | GRADE | STATUS
   ------------------------------------------------------------------------- */
static void show_individual(void){
    char roll[MAX_ROLL];
    printf("Enter roll: ");
    if(scanf("%31s", roll) != 1){ while(getchar()!='\n'); printf("Invalid\n"); return; }

    int idx = idx_by_roll(roll);
    if(idx == -1){ printf("Not found\n"); return; }

    Student *s = &students[idx];

    static const char *subjects[MAX_SUB] = {
        "OBJECT ORIENTED PROGRAMMING",
        "DATA STRUCTURES",
        "DISCRETE MATHEMATICS",
        "DIGITAL ELECTRONICS & LOGIC DESIGN",
        "OPEN ELECTIVE-I",
        "CRITICAL THINKING",
        "NETWORK ENGINEERING",
        "SDC-IV (TECHNICAL SKILLS-III)"
    };

    printf("\nNAME : %s\n", s->name);
    printf("ROLL NUMBER : %s\n", s->roll);

    printf("\n--------------------------------------------------------------------------\n");
    printf("%-45s | %-5s | %-5s | %-6s\n", "SUBJECT", "MARK", "GRADE", "STATUS");
    printf("--------------------------------------------------------------------------\n");

    int fails = 0;

    for(int i=0;i<MAX_SUB;i++){
        printf("%-45s | %3d   | %-5s | %s\n",
               subjects[i], s->marks[i], s->sub_grade[i],
               (s->marks[i] >= 40 ? "PASS" : "FAIL"));
        if(s->marks[i] < 40) fails++;
    }

    printf("--------------------------------------------------------------------------\n");
    printf("CGPA: "); print_cgpa_display(s); printf("\n");
    printf("STATUS: %s\n", (fails >= 5) ? "NOT PROMOTED" : "PROMOTED");
}

/* Main */
int main(void){
    seed_demo();
    srand((unsigned)time(NULL) ^ 0x9e3779b9);

    while(1){
        printf("\n--- UNIVERSITY RESULT SYSTEM ---\n");
        printf("1. Display All Students CGPA\n");
        printf("2. Revaluation\n");
        printf("3. Individual Student Result\n");
        printf("4. Undo Last Revaluation\n");
        printf("5. Rank List\n");
        printf("6. Promoted Students List\n");
        printf("7. Not Promoted Students List\n");
        printf("0. Exit\n> ");

        int ch;
        printf("Enter Your Choice:");
        if(scanf("%d",&ch) != 1){ while(getchar()!='\n'); printf("Invalid input\n"); continue; }

        switch(ch){
            case 1: display_all(); break;
            case 2: combined_revaluation(); break;
            case 3: show_individual(); break;
            case 4: undo_last(); break;
            case 5: rank_and_display(); break;
            case 6: display_promoted(); break;
            case 7: display_not_promoted(); break;
            case 0: printf("\n ===THANK YOU ===\nExiting....\n"); return 0;
            default: printf("Invalid option\n");
        }
    }
    return 0;
}