#include "systemcalls.h"
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <fcntl.h>
#include <stdlib.h>

/**
 * @param cmd the command to execute with system()
 * @return true if the command in @param cmd was executed
 *   successfully using the system() call, false if an error occurred,
 *   either in invocation of the system() call, or if a non-zero return
 *   value was returned by the command issued in @param cmd.
*/
bool do_system(const char *cmd)
{

/*
 * TODO  add your code here
 *  Call the system() function with the command set in the cmd
 *   and return a boolean true if the system() call completed with success
 *   or false() if it returned a failure
*/
    // If the command passed is NULL, return false immediately
    if (cmd == NULL) {
    	return false;
    }
    
    // Call the standard system() library function
    int result = system(cmd);
    
    // system() returns 0 if the shell command executed successfully
    if (result == 0) {
    	return true;
    } else {
    	return false;
    }
}

/**
* @param count -The numbers of variables passed to the function. The variables are command to execute.
*   followed by arguments to pass to the command
*   Since exec() does not perform path expansion, the command to execute needs
*   to be an absolute path.
* @param ... - A list of 1 or more arguments after the @param count argument.
*   The first is always the full path to the command to execute with execv()
*   The remaining arguments are a list of arguments to pass to the command in execv()
* @return true if the command @param ... with arguments @param arguments were executed successfully
*   using the execv() call, false if an error occurred, either in invocation of the
*   fork, waitpid, or execv() command, or if a non-zero return value was returned
*   by the command issued in @param arguments with the specified arguments.
*/

bool do_exec(int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];

/*
 * TODO:
 *   Execute a system command by calling fork, execv(),
 *   and wait instead of system (see LSP page 161).
 *   Use the command[0] as the full path to the command to execute
 *   (first argument to execv), and use the remaining arguments
 *   as second argument to the execv() command.
 *
*/

    va_end(args);
    // 1. Flush standard output to prevent duplicated print buffers in the child process
    fflush(stdout);
    
    // 2. Fork the process to create a child
    pid_t pid = fork();
    
    if (pid == -1) {
    	// Fork failed
    	perror("fork");
    	return false;
    }
    else if (pid == 0) {
    	// CHILD PROCESS: Replace the child process image with the new command
    	execv(command[0], command);
    	// If execv returns, it means an error occured
    	perror("execv");
    	exit(EXIT_FAILURE);
    }
    else {
    	// PARENT PROCESS: Wait for the specific child process to finish
    	int status;
    	if (waitpid(pid, &status, 0) == -1) {
    		perror("waitpid");
    		return false;
    	}
    	// Verify if the child exited normally and returned a success code (0)
    	if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    		return true;
    	} else {
    		return false;
    	}
    }
    return true;
}

/**
* @param outputfile - The full path to the file to write with command output.
*   This file will be closed at completion of the function call.
* All other parameters, see do_exec above
*/
bool do_exec_redirect(const char *outputfile, int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];


/*
 * TODO
 *   Call execv, but first using https://stackoverflow.com/a/13784315/1446624 as a refernce,
 *   redirect standard out to a file specified by outputfile.
 *   The rest of the behaviour is same as do_exec()
 *
*/

    va_end(args);
    // 1. Clear stdout buffer before splitting the process
    fflush(stdout);

    // 2. Fork the process
    pid_t pid = fork();
    
    if (pid == -1) {
        perror("fork");
        return false;
    } 
    else if (pid == 0) {
        // CHILD PROCESS
        
        // Open the target output file descriptor for writing
        int fd = open(outputfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            perror("open");
            exit(EXIT_FAILURE);
        }

        // Duplicate the file descriptor to standard output (1)
        if (dup2(fd, 1) < 0) {
            perror("dup2");
            close(fd);
            exit(EXIT_FAILURE);
        }
        close(fd); // Close the original descriptor copy safely

        // Execute the command string array
        execv(command[0], command);
        
        // If execv returns, execution failed
        perror("execv");
        exit(EXIT_FAILURE);
    } 
    else {
        // PARENT PROCESS
        int status;
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            return false;
        }

        // Return true only if the program completed perfectly
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            return true;
        } else {
            return false;
        }
    }
	
    return true;
}
