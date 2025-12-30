#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdarg.h>
#include <sys/errno.h>

#define TRUE 1

char *current_dir = ""; // store current directory for printing. reduces number of system calls to getcwd

// Declare my functions to use in main
void print_formatted(const char *format, ...);
void type_prompt();
char *read_command();
char **parse_command(char *string, int *arg_count);
void handle_cd_command(char **array, int arg_count);
void execute_command(char **array, int arg_count);

int main(int argc, char *argv[]) {
    // Assign current directory to global variable
    current_dir = getcwd(NULL, 0); // dynamically allocates memory for cwd and returns a pointer to it

    // Print welcome message
    printf("\n");
    printf("Welcome to Tom's Command Shell. To finish, enter 'exit'!\n");
    printf("\n");

    while (TRUE) {
        // Display Prompt
        type_prompt();

        // Read in command
        char *command = read_command();

        // If command is non-existent skip to next iteration to reprompt for comand input that is actually valid
        if (command[0] == '\0' || command[0] == ' ' || command[0] == '\t') {
            continue;
        }

        // If string is 'exit' break out while loop and quit
        if (strcmp(command, "exit") == 0) {
            printf("Exiting...\n");
            break;
        }

        int arg_count; // store arg count to use across functions without repeating code

        // Split input string into a dynamic array using strtok.
        char **array = parse_command(command, &arg_count); // this provides an array of strings or a pointer to a array of pointers to chars

        if (strcmp(array[0], "cd") == 0) {
            // Child processes get copy of parents memory so will be in same working directory
            // However, changing the directory in the child will not affect the parent process, therefore this cd
            // command must be in the parent process so i have put outside of the fork process and handled separately.
            handle_cd_command(array, arg_count);

        } else {
            // All other commands are executed as a child process to not overwrite the parent memory and therefore breaking the shell
            execute_command(array, arg_count);
        }

        // Release dynamic memory back to heap
        free(array);
    }

    return EXIT_SUCCESS;
}

// Define all functions below

void print_formatted(const char *format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stdout, "[%s] [%s] ", __TIME__, current_dir);
    vfprintf(stdout, format, args);
    va_end(args);
}

void type_prompt() {
    print_formatted("Enter a command > ");
}

char *read_command() {
    // Use static buffer to persist between function calls - stored in data segment of memory
    static char string[100];

    // Read in entire newline with fgets, up to newline character or until buffer full - first 99 chars and null terminator
    if (fgets(string, sizeof(string), stdin) == NULL) {
        // fgets returns null for EOF or when user preses cmd + D in terminal, so exit in this case
        printf("Exiting...\n");
        exit(EXIT_SUCCESS);
    }

    // Remove newline character from the end of string using string complement span which scans sting until finds character
    size_t index = strcspn(string, "\n"); // get index of newline character. size_t is an unsigned integer type that is guaranteed to be able to hold the size of any object in memory.
    string[index] = '\0'; // replace newline character to be the null terminator to force end the string here
    return string;
}

char **parse_command(char *string, int *arg_count) {
    int capacity = 1; // initial capacity of array
    char **array = malloc(capacity * sizeof(char*)); // initialise dynamic memory array
    int i = 0;
    array[i] = strtok(string, " "); // get first arg
    while (array[i] != NULL) {
        if (i >= capacity - 1) { // if array has no space, increase size by 1
            capacity += 1;
            array = realloc(array, capacity * sizeof(char*)); // reallocate memory with realloc
        }
        array[++i] = strtok(NULL, " "); // store next arg in array
    }
    *arg_count = i; // set value of pointer to be the number of arguments (i)
    return array; // returns pointer to array of pointers to chars which is an array of strings
}

void handle_cd_command(char **array, int arg_count) {
    if (arg_count == 1) {
        fprintf(stdout, "[%s] [debug] executing command 'cd' with no args...\n", __TIME__);

        // If only cd and no arguments, go to home directory
        if (chdir(getenv("HOME")) < 0) {
            perror("cd error ");
            usleep(100000); // Force 100 ms pause to make sure that perror prints to console before the next console prompt appears
            return; // dont execute rest of this function
        }
    } else {
        fprintf(stdout, "[%s] [debug] executing command 'cd %s'...\n", __TIME__, array[1]);

        if (chdir(array[1]) < 0) {

            if (errno == ENOENT) { // ENOENT stores error code 2
                // If error is "No such file or directory" then print my own no such directory message for readability.
                fprintf(stderr, "[%s] No such directory found: %s\n", __TIME__, array[1]);
            } else {
                // Catch all other errors and print them to console
                perror("cd error ");
            }

            usleep(100000); // Force 100 ms pause to make sure that perror prints to console before the next console prompt appears
            return;
        }
    }
    current_dir = getcwd(NULL, 0); // update global variable to new dir
    print_formatted("Changed directory to %s\n", current_dir);
}

void execute_command(char **array, int arg_count) {
    char *base_path = "/usr/bin/"; // base command path

    // calculate sizes for accurate memory allocaiton
    size_t base_len = strlen(base_path); // size_t is an unsigned integer type that is guaranteed to be able to hold the size of any object in memory.
    size_t cmd_len = strlen(array[0]);
    size_t total_len = base_len + cmd_len + 1; // add 1 for the null terminator \0

    char *path = malloc(total_len * sizeof(char)); // use calc size to allocate memory for string
    strcpy(path, base_path);
    strcat(path, array[0]);

    fprintf(stdout, "[%s] [debug] executing command '%s' with %d %s...\n", __TIME__, path, arg_count, (arg_count == 1) ? "arg" : "args");

    for (int j = 0; j < arg_count; ++j) {
        fprintf(stdout, "[%s] [debug] arg[%d]: %s\n", __TIME__, j, array[j]);
    }

    pid_t pid = fork();

    if (pid < 0) { // most systems calls indicate an error by returning a negative number
        perror("fork error ");
        exit(EXIT_FAILURE);

    } else if (pid == 0) { // Child process has id 0
        // Using execve to overwrite memory of child process, providing an array of args
        // whereas execl takes a NULL terminated list of arguments


        // Takes pathname of program to be executed, then array of args for command, and 0 for inherited environment variables from parent
        if (execve(path, array, 0) < 0) {
            // If there is an error, the system call will set the integer global variable errno to a value indicating the nature of the error

            if (errno == ENOENT) { // ENOENT stores error code 2
                // If error is "No such file or directory" then print my own command not found message for readability.
                fprintf(stderr, "[%s] Command not found: %s\n", __TIME__, array[0]);
            } else {
                // Catch all other errors and print them to console
                perror("execve error "); // outputs my message and then : and error message corresponding to the value of errno.
            }

            usleep(100000); // Force 100 ms pause to make sure that my error message print to console FIRST before the next console prompt appears.
            exit(EXIT_FAILURE);
        }
    } else {
        // waitpid waits until there is a change in the status of the process with the pid, like its termination
        // status returns information of how the process has changed
        int status;
        if (waitpid(pid, &status, 0) < 0) {
            perror("waitpid error ");
            exit(EXIT_FAILURE);
        }
    }

    // release path strings memory back to the heap
    free(path);
}