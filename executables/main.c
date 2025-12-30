#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <string.h>
#include <stdarg.h>

#define DEBUG 1 // set to 1 for lots of debug logs to be printed; 0 for none
#define BUFFER_SIZE (256) // defining in macro helps readability

// Declare my functions to use in main
char **initialise_directories_array(const int *capacity);
void process_current_directory(char **directories, int *num_dir);
void process_arguments(int argc, char *argv[], char ***directories, int *num_dir, int *capacity);
void split_colon_separated_arguments(char *current_arg, char ***directories, int *num_dir, int *capacity);
void resize_directories_array(char ***directories, const int *num_dir, int *capacity);
void search_directories(char **directories, int num_dir);
void free_memory(char **directories, int num_dir);
void print_formatted(const char *format, ...);
void print_debug(const char *format, ...);

int main(int argc, char *argv[]) {
    // Create an int to track number of directories. Used as an index whilst looping through colon split arguments and normal arguments
    int num_dir = 0; // number of directories in the directories array

    // Create a dynamic array to store the directories - since we don't know how many there will be
    int capacity = 1; // initial capacity of array
    char **directories = initialise_directories_array(&capacity); // initiate array, passing address of capacity

    if(argc == 1) { // the program name is always first arg, so argc == 1
        // if user hasn't entered any args, use the current working directory
        process_current_directory(directories, &num_dir);
    } else {
        // otherwise process the command line arguments
        process_arguments(argc, argv, &directories, &num_dir, &capacity); // passing address of items so can modify them
    }
    search_directories(directories, num_dir);

    free_memory(directories, num_dir); // free all dynamic memory
    return EXIT_SUCCESS;
}

// Define all my functions below
char **initialise_directories_array(const int *capacity) {
    // Create a dynamic array to store the directories - since we don't know how many there will be
    char **directories = malloc(*capacity * sizeof(char*)); // initialise dynamic memory array which is a pointer to a pointer to a char, or an array of strings

    // Check for successful allocation
    if(directories == NULL) {
        perror("malloc() error"); // print error message
        exit(EXIT_FAILURE); // stop program if malloc fails
    }
    return directories;
}

void process_current_directory(char **directories, int *num_dir) {
    char cwd[BUFFER_SIZE]; // fixed size array of chars, so a string. local to function so needs to be dynamically copied to heap later

    if (getcwd(cwd, BUFFER_SIZE) == NULL) { // truncates to buffer size to prevents buffer overflow
        free(directories);
        perror("getcwd() error");
        exit(EXIT_FAILURE);
    }
    print_debug("Current working directory: %s\n", cwd);

    // calculate sizes for accurate memory allocation
    size_t len = strlen(cwd); // size_t is an unsigned integer type that is guaranteed to be able to hold the size of any object in memory
    len = len + 1; // add 1 for the null terminator \0

    char *path = malloc(len * sizeof(char)); // use calc size to allocate memory for string
    if(path == NULL) {
        perror("malloc() error for path");
        free(directories);
        exit(EXIT_FAILURE);
    }
    strcpy(path, cwd); // copy from local variable to dynamic variable stored in heap
    directories[0] = path; // assign path to first index of directories array
    *num_dir = 1; // just the current working directory
}

void process_arguments(int argc, char *argv[], char ***directories, int *num_dir, int *capacity) {
    // when passing variables to function the function receives copies of them
    // for pointers the copy still points to the same memory as the original so can modify the memory the pointer points to
    // however the pointer itself is a local copy so reassigning it within the function will not affect the original pointer
    // passing a pointer to the pointer allows us to reassign the original pointer

    for (int i = 1; i < argc; i++) { // start at 1 to skip program name in arg
        char *current_arg = argv[i];

        // check if the argument contains a colon using string character function
        char *found = strchr(current_arg, ':'); // returns pointer to first occurance of delim in arg or NULL if not found
        if(found != NULL) {
            print_debug("Looking at argument %d: %s. Colon found so handling split...\n", i, current_arg);
            split_colon_separated_arguments(current_arg, directories, num_dir, capacity);

        } else {
            print_debug("Looking at argument %d: %s. No colon found so looking to add to array...\n", i, current_arg);
            if (*num_dir >= *capacity) { // If array has no space, increase size
                // first comparison will be 0 >= 1, so will not need to resize if only 1 arg. Next arg will be 1 >= 1, so will resize onwards
                resize_directories_array(directories, num_dir, capacity);
            }
            print_debug("Storing directories[%d]=%s, capacity=%d\n", *num_dir, current_arg, *capacity);

            // create dynamic memory for the string
            size_t arg_len = strlen(current_arg) + 1; // +1 for the null terminator
            char *arg_copy = malloc(arg_len * sizeof(char));
            if (arg_copy == NULL) {
                perror("malloc() error for arg_copy");
                free_memory(*directories, *num_dir);
                exit(EXIT_FAILURE);
            }
            strcpy(arg_copy, current_arg); // copy local variable into dynamic memory
            (*directories)[*num_dir] = arg_copy; // dereference pointer and store the string
            *num_dir += 1; // increase number of directories
            print_debug("Incremented stored element counter to %d\n", *num_dir);
        }
    }
}

void split_colon_separated_arguments(char *current_arg, char ***directories, int *num_dir, int *capacity) {
    // colon found somewhere in string, so split the string into the multiple directories
    char *token = strtok(current_arg, ":");
    while (token != NULL) {
        // Check enough space to add to the array
        if(*num_dir >= *capacity) { // If array has no space, increase size. Dereferencing the pointers to get the values
            // first comparison will be 0 >= 1, so will not need to resize if only 1 arg. Next arg will be 1 >= 1, so will resize onwards
            resize_directories_array(directories, num_dir, capacity);
        }
        print_debug("Storing directories[%d]=%s, capacity=%d\n", *num_dir, token, *capacity);

        // create dynamic memory for the string
        size_t token_len = strlen(token) + 1; // +1 for the null terminator
        char *token_copy = malloc(token_len * sizeof(char));
        if(token_copy == NULL) {
            perror("malloc() error for token_copy");
            free_memory(*directories, *num_dir);
            exit(EXIT_FAILURE);
        }
        strcpy(token_copy, token); // copy local variable into dynamic memory
        (*directories)[*num_dir] = token_copy; // dereference pointer and store the string
        *num_dir += 1; // increase number of directories
        print_debug("Incremented stored element counter to %d\n", *num_dir);

        // Get next token
        token = strtok(NULL, ":");
    }
}

void resize_directories_array(char ***directories, const int *num_dir, int *capacity) {
    *capacity *= 2; // double array capacity if not enough space
    char **new_directories = realloc(*directories, *capacity * sizeof(char*)); // reallocate memory with realloc

    if(new_directories == NULL) {
        perror("realloc() error");
        free_memory(*directories, *num_dir);
        exit(EXIT_FAILURE);
    }
    print_debug("Increasing capacity of directories to %d\n", *capacity);
    *directories = new_directories;
}

void search_directories(char **directories, int num_dir) {
    int total_counter = 0;
    int invalid_dir = 0;

    for(int i = 0; i < num_dir; i++) {
        char *directory = directories[i];
        print_formatted("[%d/%d] Started searching directory: %s\n", i + 1, num_dir, directory);

        // Open directory
        DIR *dir = opendir(directory); // open a pointer used as a directory descriptor
        if (dir == NULL) {
            if(errno == ENOENT) { // error code for 2: No such file or directory
                print_formatted("Directory '%s' does not exist\n", directory);
            } else {
                perror("opendir() error");
            }
            invalid_dir++;
            continue; // move onto next directory
        }

        // set errno to 0 before using readdir to enable error checks, since NULL is returned for both an error and end of dir.
        errno = 0;
        struct dirent *entry; // structure used to store information about an individual file
        int counter = 0; // count number of executables found in directory
        struct stat file_stat; // struct to store i-node info about file

        // Loop through directory contents. Each loop stores the file information in the struct entry above
        while ((entry = readdir(dir)) != NULL) {
            // dynamically allocate enough memory for the full file path
            size_t path_len = strlen(directory) + strlen(entry->d_name) + 2; // 1 for / and 1 for null terminator
            char *file_path = malloc(path_len * sizeof(char));
            if (file_path == NULL) {
                perror("malloc() error for file path");
                free_memory(directories, num_dir);
                exit(EXIT_FAILURE);
            }
            snprintf(file_path, path_len, "%s/%s", directory, entry->d_name); // string print formatted stores the full file path in the variable

            // An alternative is using lstat to prevent following symbolic links and getting a stat error
            if (stat(file_path, &file_stat) != 0) { // get i-node info for file - takes pathname for file and pointer to stat structure
                if(errno == ENOENT) { // 2 - no file or directory error code
                    // Well we have found the file so it is there, but it is a symbolic link so not really interested in it
                     print_debug("Ignoring symbolic link '%s' as unable to process with stat()\n", file_path);
                } else {
                    fprintf(stderr, "stat() error in %s: %s\n", entry->d_name, file_path);
                    perror("stat() error");
                }
                errno = 0; // set back to 0 to not cause issues with readdir
                free(file_path); // free memory allocated for file path
                continue;
            }

            // Use macro to check file is a regular file
            if (S_ISREG(file_stat.st_mode) != 0) { // returns non 0 (true) if is a regular file
                // Use bitwise AND operator & to check if user execute permission bit
                // is set in the st_mode field of the stat structure
                if ((file_stat.st_mode & S_IXUSR) != 0) { // returns non 0 if user has execute permission
                    if(counter == 0)
                        print_formatted("Executables found:\n");

                    print_formatted(" - %s\n", entry->d_name);
                    counter++;
                } else {
                    print_debug("Ignoring '%s' as user does not have execute permission\n", entry->d_name);
                }
            } else {
                print_debug("Ignoring '%s' as not a regular file \n", entry->d_name);
            }
            free(file_path); // free memory allocated for file path
        }
        print_formatted("Finished searching '%s' and found %d executable file%s\n", directory, counter, counter == 1 ? "" : "s");
        total_counter += counter;

        // Check if a call failed
        if (errno != 0) {
            fprintf(stderr, "readdir() error in %s\n", directory);
            perror("readdir() error");
        }

        if (closedir(dir) != 0) { // returns 0 on success
            perror("closedir() error");
        }
    }

    // Print a summary message
    int valid_dir = num_dir - invalid_dir;
    if(valid_dir > 1 && total_counter > 0) {
        if(num_dir == valid_dir) {
            print_formatted("Processed %d directories and found a total of %d executable file%s\n",
                            num_dir, total_counter, total_counter == 1 ? "" : "s");
        } else {
            print_formatted("Processed %d directories and found a total of %d executable file%s " \
                        "across %d valid directories\n", num_dir, total_counter, total_counter == 1 ? "" : "s", valid_dir);
        }
    }
}

void free_memory(char **directories, int num_dir) {
    if (directories != NULL) {
        for (int i = 0; i < num_dir; i++) {
            free(directories[i]); // free each directory string
        }
        free(directories); // free the array
    }
}

void print_formatted(const char *format, ...) {
    va_list args;
    va_start(args, format);
    // fprintf(stdout, ""); // allows for future formatting of all prints
    vfprintf(stdout, format, args);
    va_end(args);
}

void print_debug(const char *format, ...) {
#if DEBUG == 1 // use preprocessor directive
    va_list args;
    va_start(args, format);
    fprintf(stdout, "[Debug] "); // allows for future formatting of all prints
    vfprintf(stdout, format, args);
    va_end(args);
#endif
}