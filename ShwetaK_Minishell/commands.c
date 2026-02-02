#include "header.h"

char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
    "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
    "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help","jobs", "fg", "bg", NULL};


// get command name from input string
char* get_command(char* input_string)
{
    static char command[100];   //with local can not return addr
    int i = 0;
    while(input_string[i] != ' ' && input_string[i] != '\0')
    {
	command[i] = input_string[i];
	i++;
    }
    command[i] = '\0';
    return command;
}

int check_command_type(char *command)
{
    //internal cmd
    for(int i = 0; builtins[i] != NULL; i++)
    {
	if(strcmp(command, builtins[i]) == 0)
	{
	    return BUILTIN;
	}
    }
    //ext cmd
    for(int i = 0; ext_cmd[i] != NULL; i++)
    {
	//        printf("cmd--->%s\n",ext_cmd[i]);
	if(strcmp(command, ext_cmd[i]) == 0)
	{
	    return EXTERNAL;
	}
    }
    return NO_COMMAND;
}

// read external commands from file
void extract_external_commands(char** ext_cmd)
{
    int fd = open("ext_commands.txt", O_RDONLY);
    if(fd == -1)
    {
	printf("failed to open ext_command file\n");
	return;
    }
    char ch, command[100];
    int i = 0, ind = 0;
    while(read(fd, &ch, 1) != 0 && ind < 152)
    {
	if(ch != '\n')
	{
	    command[i++] = ch;
	}
	else
	{
	    command[i] = '\0';
	    ext_cmd[ind] = malloc(strlen(command)+1);
	    strcpy(ext_cmd[ind], command);
	    ind++;
	    i = 0;
	}

    }
    ext_cmd[ind]=NULL;
    close(fd);
}



// execute builtin commands
void execute_internal_commands(char* input_string)
{
    if(strcmp(input_string, "exit") == 0)
    {
	exit(0);
    }
    else if(strcmp(input_string, "pwd") == 0)
    {
	char path[50];
	getcwd(path, 50);
	printf("%s\n", path);
    }
    else if(strncmp(input_string, "cd", 2) == 0)
    {
	char path[50];

	if(chdir(input_string + 3) == -1)
	{
	    perror("cd");
	    return;
	}
	getcwd(path, 50);
	printf("%s\n", path);
    }
    else if(strcmp(input_string, "echo $$") == 0)
    {
	printf("%d\n", getpid());
    }
    else if(strcmp(input_string, "echo $?") == 0)
    {
	if (WIFEXITED(status))
	{
	    printf("%d\n", WEXITSTATUS(status));
	}
	else

	    printf("%d\n", WEXITSTATUS(status));
    }
    else if(strcmp(input_string, "echo $SHELL") == 0)
    {
	printf("%s\n", getenv("SHELL"));
    }
    else if (strncmp(input_string, "echo ", 5) == 0)
    {
	printf("%s\n", input_string + 5);
    }

    else if(strcmp(input_string, "jobs")==0)
    {
	if(ind == 0)
	{
	    printf("No stopped jobs\n");
	}
	else
	{
	    for(int i = 0; i < ind; i++)
	    {
		if(arr[i].spid > 0) // check valid PID
		    printf("[%d] Stopped %s [%d]\n", i+1, arr[i].name, arr[i].spid);
	    }
	}
    }
    else if(strcmp(input_string, "fg")==0)
    {
	if(ind == 0)
	{
	    printf("No stopped jobs\n");
	}
	else
	{
	    int job_index = ind - 1;  
	    int pid_to_fg = arr[job_index].spid;
	    printf("%s\n",arr[job_index].name);
	    printf("%d\n",arr[job_index].spid);
	    kill(pid_to_fg, SIGCONT); 
	    waitpid(pid_to_fg, &status, WUNTRACED); // wait until it stops or terminates
	    //wait(NULL);
	    printf("hi");
	    // remove job from array
	    arr[job_index].spid = 0;
	    arr[job_index].name[0] = '\0';
	    ind--;
	}
    }
    else if(strcmp(input_string, "bg")==0)
    {
	if(ind == 0)
	{
	    printf("No stopped jobs\n");
	}
	else
	{
	    int job_index = ind - 1;  
	    int pid_to_bg = arr[job_index].spid;

	    kill(pid_to_bg, SIGCONT); 

	    printf("[%d]+ %s &\n", job_index+1, arr[job_index].name);

	    // Remove job from array
	    arr[job_index].spid = 0;
	    arr[job_index].name[0] = '\0';
	    ind--;
	}
    }

}

void execute_external_commands(char *input_string)
{ char *argv[50];
    int argc = 0;


    char *token = strtok(input_string, " ");
    while (token != NULL)
    {
	argv[argc++] = token;
	token = strtok(NULL, " ");
    }
    argv[argc] = NULL;

    int pipe_count = 0, status;
    int cmd[argc + 1];

    cmd[0] = 0;
    int ind = 1;

    for (int i = 0; i < argc; i++)
    {
	if (strcmp(argv[i], "|") == 0)
	{
	    argv[i] = NULL;
	    cmd[ind++] = i + 1;
	    pipe_count++;
	}
    }

    int fd[2];
    int in_fd = 0;
    if ( pipe_count > 0 )
    {
	for (int i = 0; i <= pipe_count; i++)
	{
	    pipe(fd);
	    pid_t pid = fork();

	    if (pid == 0)
	    {
		dup2(in_fd, 0);
		if (i != pipe_count)
		    dup2(fd[1], 1);

		close(fd[0]);
		close(fd[1]);

		execvp(argv[cmd[i]], argv + cmd[i]);
		perror("execvp");
		exit(1);
	    }
	    else
	    {
		wait(&status);
		close(fd[1]);
		in_fd = fd[0];
	    }
	}
    }
    else
    {
		execvp(argv[cmd[0]], argv + cmd[0]);
    }
}




