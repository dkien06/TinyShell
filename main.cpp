#include <cstdio>
#include <cstring>
#include <windows.h>
#include <direct.h>
#include <filesystem>
#include <ctime>
// NTAPI đảm bảo quy ước gọi hàm (calling convention) chính xác cho Windows Kernel
typedef LONG (NTAPI *pfnNtSuspendProcess)(HANDLE ProcessHandle);
typedef LONG (NTAPI *pfnNtResumeProcess)(HANDLE ProcessHandle);
#define MAX_WORDS 100

// can quan tam giua su khac nhau cua background process va foreground process
typedef struct ProcessInfo {
    DWORD pid;
    HANDLE hProcess;
    char command[MAX_WORDS];
    int status; // 0 = run , 1 = stop
    struct ProcessInfo *next;
} ProcessInfo;

ProcessInfo *head = nullptr;

typedef enum {
    CMD_UNKNOWN,

    // hệ thống
    CMD_HELP,
    CMD_EXIT,
    CMD_TIME,
    CMD_DATE,

    // process
    CMD_CREATE_FOREGROUND,
    CMD_CREATE_BACKGROUND,
    CMD_LIST_BACKGROUND,
    CMD_STOP_BACKGROUND,
    CMD_RESUME_BACKGROUND,
    // directory
    CMD_CHANGE_DIRECTORY,
    // read bat file
    CMD_READ_BATFILE,
} CommandType;

int n;
char *words[MAX_WORDS];
char line[1024];
char arg[1024];
char path[1024]; // dung de change directory
//-----------------------decode command---------------
bool is_help_func() {
    if (n == 1 && !strcmp(words[0], "help")) {
        return true;
    }
    return false;
}

bool is_foreground_func() {
    if (n > 3 && !strcmp(words[0], "create") && !strcmp(words[1], "foreground")
        && !strcmp(words[2], "process")) {
        return true;
    }
    if (n > 1 && !strcmp(words[0], "CFP")) {
        return true;
    }
    return false;
}

bool is_background_func() {
    if (n > 3 && !strcmp(words[0], "create") && !strcmp(words[1], "background") &&
        !strcmp(words[2], "process")) {
        return true;
    }
    if (n > 1 && !strcmp(words[0], "CBP")) {
        return true;
    }
    return false;
}
bool is_stop_func() {
    if (n == 3  && !strcmp(words[0], "stop") && !strcmp(words[1], "process")) {
        return true;
    }
    if (n == 2 && !strcmp(words[0],"SP")) {
        return true;
    }
    return false;
}
bool is_resume_func() {
    if (n == 3 && !strcmp(words[0], "resume") && !strcmp(words[1], "process")) {
        return true;
    }
    if ( n == 2 && !strcmp(words[0],"RP")) {
        return true;
    }
    return false;
}
bool is_list_func() {
    if (n == 3 && !strcmp(words[0], "list") && !strcmp(words[1], "background") &&
        !strcmp(words[2], "process")) {
        return true;
    }
    if (n == 1 && !strcmp(words[0], "LBP")) {
        return true;
    }
    return false;
}

bool is_cd_func() {
    // dạng đầy đủ: cd <path>
    if (n >= 3 && !strcmp(words[0], "change") && !strcmp(words[1], "directory")) {
        return true;
    }

    // dạng viết tắt (nếu bạn muốn)
    if (n >= 2 && !strcmp(words[0], "CD")) {
        return true;
    }

    return false;
}

bool is_time_func() {
    if (n == 1 && !strcmp(words[0], "time")) {
        return true;
    }
    return false;
}

bool is_date_func() {
    if (n == 1 && !strcmp(words[0], "date")) {
        return true;
    }
    return false;
}
bool is_read_func() {
    if (n == 4 && !strcmp(words[0], "read") && !strcmp(words[1], "batch") && !strcmp(words[2], "file")) {
        return true;
    }
    if (n ==2 && ! strcmp(words[0],"RBF")) {
        return true;
    }
    return false;
}
bool is_exit_func() {
    if (n == 1 && !strcmp(words[0], "exit")) {
        return true;
    }
    return false;
}
CommandType get_command() {
    if (is_cd_func()) {
        return CMD_CHANGE_DIRECTORY;
    }
    else if (is_background_func()) {
        return CMD_CREATE_BACKGROUND;
    }
    else if (is_foreground_func()) {
        return CMD_CREATE_FOREGROUND;
    }
    else if (is_help_func()) {
        return CMD_HELP;
    }
    else if (is_list_func()) {
        return CMD_LIST_BACKGROUND;
    }
    else if (is_time_func()) {
        return CMD_TIME;
    }
    else if (is_date_func()) {
        return CMD_DATE;
    }
    else if (is_read_func()) {
         return CMD_READ_BATFILE;
     }
    else if (is_stop_func()) {
        return CMD_STOP_BACKGROUND;
    }
    else if (is_resume_func()) {
        return CMD_RESUME_BACKGROUND;
    }
    else {
        return CMD_UNKNOWN;
    }

}

//-----------------------helper_functions-------------
int split_words(char *str, char *words[]) {
    int count = 0;

    char *token = strtok(str, " \t\n");

    while (token != nullptr && count < MAX_WORDS) {
        words[count++] = token; // lưu con trỏ tới từ
        token = strtok(nullptr, " \t\n");
    }

    return count; // số lượng từ
}

void join_from_index(char *words[], int start, int n, char *result) {
    result[0] = '\0';

    for (int i = start; i < n; i++) {
        strcat(result, words[i]);
        if (i != n - 1) {
            strcat(result, " ");
        }
    }
}

bool add_new_background_process(DWORD pid, HANDLE hProcess, char *command) {
    auto *newProcess = (ProcessInfo *) malloc(sizeof(ProcessInfo));
    if (newProcess == nullptr) {
        return false;
    }
    newProcess->pid = pid;
    newProcess->hProcess = hProcess;
    strcpy(newProcess->command, command);
    newProcess->next = nullptr;
    if (head == nullptr) {
        head = newProcess;
    } else {
        ProcessInfo *current = head;
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = newProcess;
    }
    return true;
}

void check_background_processes() {
    ProcessInfo *curr = head;
    ProcessInfo *prev = nullptr;

    while (curr != nullptr) {
        DWORD result = WaitForSingleObject(curr->hProcess, 0);

        if (result == WAIT_OBJECT_0) {
            // process đã kết thúc
            printf("Process %lu (%s) finished\n", curr->pid, curr->command);

            // đóng handle
            CloseHandle(curr->hProcess);

            // xóa node khỏi list
            if (prev == nullptr) {
                // xóa head
                head = curr->next;
                free(curr);
                curr = head;
            } else {
                prev->next = curr->next;
                free(curr);
                curr = prev->next;
            }
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

DWORD parse_pid(const char *str) {
    char *endptr;
    auto pid = (DWORD) strtoul(str, &endptr, 10);

    // Kiểm tra lỗi
    if (*endptr != '\0') {
        printf("PID khong hop le\n");
        return 0;
    }

    return pid;
}
ProcessInfo* getPInfo(DWORD pid) {
    ProcessInfo *curr = head;
    while (curr != nullptr) {
        if (curr->pid == pid) {
            return curr;
        }
    }
    return nullptr;
}


void print_prompt() {
    char cwd[1024];

    if (_getcwd(cwd, sizeof(cwd)) != nullptr) {
        printf("%s> ", cwd);
    } else {
        printf("> ");
    }
}
//---------------main_functions----------------
void help() {
    printf("===== DANH SACH LENH HO TRO =====\n\n");

    printf("1. Tao foreground process:\n");
    printf("   - Day du : create foreground process <command>\n");
    printf("   - Rut gon: CFP <command>\n\n");

    printf("2. Tao background process:\n");
    printf("   - Day du : create background process <command>\n");
    printf("   - Rut gon: CBP <command>\n\n");

    printf("3. Liet ke background process:\n");
    printf("   - Day du : list background process\n");
    printf("   - Rut gon: LBP\n\n");

    printf("4. Dung (Pause) background process:\n");
    printf("   - Day du : stop background process <PID/Ten>\n");
    printf("   - Rut gon: SBP <PID/Ten>\n\n");

    printf("5. Tiep tuc (Resume) background process:\n");
    printf("   - Day du : resume background process <PID/Ten>\n");
    printf("   - Rut gon: RBP <PID/Ten>\n\n");

    printf("6. Doi thu muc:\n");
    printf("   - Day du : change directory <path>\n");
    printf("   - Rut gon: CD <path>\n\n");

    printf("7. Doc file batch:\n");
    printf("   - Day du : read batch file <file.bat>\n");
    printf("   - Rut gon: RBF <file.bat>\n\n");

    printf("8. Xem thoi gian:\n");
    printf("   - time\n\n");

    printf("9. Xem ngay:\n");
    printf("   - date\n\n");

    printf("10. Tro giup:\n");
    printf("   - help\n\n");
}
bool create_process(bool is_background) {
    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcess(nullptr, arg, nullptr, nullptr,FALSE,
                       CREATE_NEW_CONSOLE, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    if (!is_background) {
        DWORD result = WaitForSingleObject(pi.hProcess, INFINITE);

        if (result == WAIT_OBJECT_0) {
            printf("Process finished\n");
        } else if (result == WAIT_FAILED) {
            printf("Wait failed: %lu\n", GetLastError());
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return true;
    }
    if (!add_new_background_process(pi.dwProcessId, pi.hProcess, arg)) {
        printf("Error in add_new_background_process\n");
    }
    return true;
}

bool list_background_process() {
    ProcessInfo *p = head;
    if (head == nullptr) {
        return false;
    }
    while (p) {
        printf("%s\n", p->command);
        printf("%d\n", p->pid);
        p = p->next;
    }
    return true;
}

bool toggle_process_state(DWORD pid, bool suspend) {
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (hProcess == nullptr) return false;

    bool success = false;
    HMODULE hNtdll = GetModuleHandleA("ntdll.dll");

    if (hNtdll) {
        const char* funcName = suspend ? "NtSuspendProcess" : "NtResumeProcess";
        auto NtFunc = (pfnNtSuspendProcess)GetProcAddress(hNtdll, funcName);

        if (NtFunc && NtFunc(hProcess) >= 0) {
            success = true;
        }
    }

    CloseHandle(hProcess);
    return success;
}

bool change_directory() {
    // không có tham số
    if (n < 2) {
        printf("Usage: cd <path>\n");
        return false;
    }


    // nối các từ lại thành đường dẫn
    join_from_index(words, 1, n, path);

    // đổi thư mục
    if (_chdir(path) != 0) {
        perror("cd failed");
        return false;
    }
    return true;
}

bool get_date() {
    time_t t = time(nullptr);
    struct tm *now = localtime(&t);
    if (now==nullptr) {
        return false;
    }
    char date_str[20];

    // %d: ngày, %m: tháng, %Y: năm (4 chữ số)
    strftime(date_str, sizeof(date_str), "%d/%m/%Y", now);

    printf("Today is : %s\n", date_str);

    return true;
}

bool get_time() {
    time_t t = time(nullptr);
    struct tm *now = localtime(&t);
    if (now == nullptr) {
        return false;
    }
    char time_str[10];

    // %H: Giờ (00-23)
    // %M: Phút (00-59)
    // %S: Giây (00-59)
    strftime(time_str, sizeof(time_str), "%H:%M:%S", now);

    printf("Now is: %s\n", time_str);
    return true;
}
void execute_command() {
    DWORD pid ;
    ProcessInfo *p ;
    CommandType commandType = get_command();
    switch (commandType) {
        case CMD_CHANGE_DIRECTORY:
            if (!change_directory()) {
                printf("Error changing directory\n");
            }
            break;
        case CMD_CREATE_BACKGROUND:
            if (!strcmp(words[0], "CBP")) {
                join_from_index(words, 1, n, arg); // ✅
            } else {
                join_from_index(words, 3, n, arg); // full command
            }

            if (!create_process(true)) {
                printf("Error creating background process\n");
            }
            break;

        case CMD_STOP_BACKGROUND :
            pid = (DWORD)atoi(words[1]);
            p = getPInfo(pid) ;
            if (p == nullptr) {
                printf("Khong tim thay process\n");
                break;
            }
            if (p->status==1) {
                printf("Process da duoc stop\n") ;
                break;
            }
            p->status=1;

            if (toggle_process_state(pid,true)) {
                // Cập nhật trạng thái trong danh sách liên kết của bạn (nếu có)
            } else {
                printf("Khong the stop process.\n");
            }
            break;
        case CMD_RESUME_BACKGROUND :
            pid = (DWORD)atoi(words[1]);
            p = getPInfo(pid) ;
            if (p == nullptr) {
                printf("Khong tim thay process\n");
                break;
            }
            if (p->status==0) {
                printf("Process khong bi stop\n") ;
                break;
            }
            p->status=0;
            if (toggle_process_state(pid,false)) {
                // Cập nhật trạng thái trong danh sách liên kết của bạn (nếu có)
            } else {
                printf("Khong the stop process.\n");
            }
            break;
        case CMD_CREATE_FOREGROUND:
            if (!strcmp(words[0], "CFP")) {
                join_from_index(words, 1, n, arg); // ✅
            } else {
                join_from_index(words, 3, n, arg); // full command
            }

            if (!create_process(false)) {
                printf("Error creating foreground process\n");
            }
            break;
        case CMD_LIST_BACKGROUND:
            list_background_process();

            break;
        case CMD_TIME:
            if (!get_time()) {
                printf("Error reading time\n");
            }
            break;
        case CMD_DATE:
            if (!get_date()) {
                printf("Error reading date\n");
            }
            break;
        case CMD_HELP:
            help() ;
            break;
        case CMD_UNKNOWN:
            printf("Unknown command\n");
            break ;
        default:
            printf("Unknown command\n") ;
    }
}
bool read_batch_files() {
    char* file_path = words[1] ;
    FILE *f = fopen(file_path, "r");
    if (f == nullptr) {
        printf("Khong mo duoc file\n");
        return false;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;

        // dòng rỗng
        if (*line == '\0' || *line == '\n')
            continue;

        // REM comment
        if (strncasecmp(line, "REM", 3) == 0)
            continue;

        // :: comment
        if (strncmp(line, "::", 2) == 0)
            continue;
        // kiểm tra nếu người dùng nhập #
        n = split_words(line, words);
        execute_command() ;
    }
    fclose(f);
    return true;
}
void read_from_cmd(){
    while (true) {
        print_prompt();
        fgets(line, sizeof(line), stdin);
        check_background_processes();
        line[strcspn(line, "\n")] = 0;
        if (!strcmp(line, "exit")) {
            break;
        }

        // dòng rỗng
        if (*line == '\0' || *line == '\n')
           continue;
        n = split_words(line, words);
        if (is_read_func()) {
            read_batch_files() ;
        }
        else if (is_exit_func()) {
            return;
        }
        execute_command();
    }
}

int main() {
    read_from_cmd();
}
