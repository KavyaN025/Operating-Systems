//OS-Assignment1-BT23CSE004-Shell Program

#include <stdio.h>
#include <string.h>
#include <stdlib.h>			// exit()
#include <unistd.h>			// fork(), getpid(), exec()
#include <sys/wait.h>		// wait()
#include <signal.h>			// signal()
#include <fcntl.h>			// close(), open()

#define MAX_COMMANDS 10
#define MAX_LINE 1024

char *command_holder[MAX_COMMANDS];

int commandCount = 0;

char *command_line = NULL;

char output_file[MAX_LINE];

 
void parseInput()
{
	// This function will parse the input string into multiple commands or a single command with arguments depending on the delimiter (&&, ##, >, or spaces).
	//clearing previous commands
	
	for(int i = 0; i < MAX_COMMANDS;i++)
	{
	   if(command_holder[i])
	   {
 	      free(command_holder[i]);
 	      command_holder[i] = NULL;
 	   }
 	}
 	
 	commandCount = 0;
 	
 	output_file[0] = '\0';
 	
 	//Checking for '&&' parallel
 	if(strstr(command_line,"&&"))
 	{
 	   char *temp = strdup(command_line); //duplicating the command line as strsep() modifies it
 	   char *ptr = temp;
 	   
 	   char *token;
 	   
 	   while((token = strsep(&ptr,"&")) != NULL)
 	   {
		  //trimming leading white spaces
 	      while(*token == ' ' || *token == '\t') token++; 
 	      
 	      if(strlen(token)==0) continue;
 	      command_holder[commandCount++] = strdup(token);
 	      if(commandCount > MAX_COMMANDS) break;
 	   }
 	   
 	   if(temp) free(temp);
 	   return;
 	 }
 	 
 	 //checking for '##' sequential
 	 else if(strstr(command_line,"##"))
 	 {
 	   char *temp = strdup(command_line);
 	   char *ptr = temp;
        	   char *token;
        	   
            while ((token = strsep(&ptr, "#")) != NULL) 
            {
			  //trimming leading white spaces	
	          while (*token == ' ' || *token == '\t') token++;
	      
	      	  if (strlen(token) == 0) continue;
			  command_holder[commandCount++] = strdup(token);
			  if (commandCount >= MAX_COMMANDS) break;
	        
	      }
	      
	      if (temp) free(temp);
	      return;
    }
	    
	 //checking for '>' redirection
	 else if(strstr(command_line,">"))
	 {
		//parsing the command part and file part
	    char *temp = strdup(command_line);
	    char *cmd = strsep(&temp,">");
	    char *file_part = strsep(&temp,">");
	    
	    if(!cmd || !file_part || strlen(file_part) == 0)
	    {
	    	printf("Shell: Incorrect command\n");
	    	commandCount = 0;
	    	free(temp);
	    	return;
	    }
	    
	    else
	    {
  	       while(*file_part == ' ' || *file_part == '\t') file_part++;
  	       command_holder[0] = strdup(cmd);
  	       strncpy(output_file,file_part,MAX_LINE-1);
  	       output_file[MAX_LINE-1] = '\0';
  	       commandCount = 1;
  	    }
  	    if(temp) free(temp);
  	    return;
  	  }
  	  
  	  //Otherwise simple single command like ls etc;
  	  if(strlen(command_line) > 0)
  	  {
  	     command_holder[0] = strdup(command_line);
  	     commandCount = 1;
  	  }
 	    
}

void executeCommand()
{
	if(commandCount == 0 || command_holder[0] == NULL || strlen(command_holder[0]) == 0) return;
	
	//parsing the commands stored in command_holder for execvp
	
	char *arguments[MAX_LINE];
	int argument_count = 0;
	char *cmd_copy = strdup(command_holder[0]);
	char *token = cmd_copy;
	char *next_argument;
	
	while((next_argument = strsep(&token," \t")) != NULL)
	{
             if(strlen(next_argument) > 0)
                arguments[argument_count++] = next_argument;
         }
         
         arguments[argument_count] = NULL;
         
         //Checking for the cd command now
         if(arguments[0] && strcmp(arguments[0],"cd")==0)
         {
            if(arguments[1]==NULL)
            {
               chdir(getenv("HOME")); //HOME environment variable -> stores path to the home directory
            }
            else if(chdir(arguments[1]) != 0)
            {
	      perror("Shell");
	   }
	   
	   free(cmd_copy);
	   return;
	}
	
	pid_t pid = fork(); 
	if(pid < 0)
	{
            perror("Shell: Fork failed");
            free(cmd_copy);
            return;
         }
         
         else if(pid == 0) //child process
         {
            signal(SIGINT, SIG_DFL); //Ignores signals
            signal(SIGTSTP, SIG_DFL);
            
            if(execvp(arguments[0],arguments) < 0)
            {
               printf("Shell: Incorrect command\n");
               free(cmd_copy);
               exit(EXIT_FAILURE);
            }
          }
          
          else 
          {
             wait(NULL); //waiting for child process to terminate
          }
          
          free(cmd_copy);
}
           
         

void executeParallelCommands()
{
   pid_t pids_container[MAX_COMMANDS];
   
   for(int i = 0;i < commandCount;i++)
   {
      char * arguments[MAX_LINE];
      int argument_count = 0;
      char *cmd_copy = strdup(command_holder[i]);
      char *token = cmd_copy;
      char *next_argument;
      
      while((next_argument = strsep(&token," \t")) != NULL)
      {
         if(strlen(next_argument) > 0)
            arguments[argument_count++] = next_argument;
      }
      
      arguments[argument_count] = NULL;
      
      //Checking for a cd command during parallel execution to handle it inside the parent process before forking to execute multiple commands
      if(arguments[0] && strcmp(arguments[0],"cd")==0)
      {
         if(arguments[1] == NULL)
         {
            if(chdir(getenv("HOME")) != 0)
            {
	      perror("Shell");
	   }
	}
	else
	{
   	   if(chdir(arguments[1]) != 0)
   	   {
   	      perror("Shell");
   	   }
   	}
   	free(cmd_copy);
   	pids_container[i] = -1; //Mark as handled
   	continue;
    }
       
       pids_container[i] = fork();
       if(pids_container[i] < 0)
       {
         perror("Shell: Fork failed");
         free(cmd_copy);
         continue;
        }
        else if(pids_container[i] == 0)
        {
            
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            
            if(execvp(arguments[0],arguments) < 0)
            {
               printf("Shell: Incorrect command\n");
               free(cmd_copy);
               exit(EXIT_FAILURE);
             }
         }
    }	
    
    for(int i = 0;i < commandCount;i++)
    {
      if(pids_container[i] > 0)
         {
            waitpid(pids_container[i],NULL,0); //The parent process waits for all the child processes to terminate
         }
   }
}

void executeSequentialCommands()
{	
          for(int i = 0;i < commandCount;i++)
          {
	      char * arguments[MAX_LINE];
	      int argument_count = 0;
	      char *cmd_copy = strdup(command_holder[i]);
	      char *token = cmd_copy;
	      char *next_argument;
	      
	      while((next_argument = strsep(&token," \t")) != NULL)
	      {
		if(strlen(next_argument) > 0)
		   arguments[argument_count++] = next_argument;
	      }
	      
	      arguments[argument_count] = NULL;
	      
	      if(arguments[0] && strcmp(arguments[0],"cd")==0)
	      {
		if(arguments[1] == NULL)
		{
		   if(chdir(getenv("HOME")) != 0)
		   {
		      perror("Shell");
		   }
		}
		else
		{
	   	   if(chdir(arguments[1]) != 0)
	   	   {
	   	      perror("Shell");
	   	   }
	   	}
	   	free(cmd_copy);
	   	continue;
	       }
	       
	       pid_t pid = fork();
	       if(pid < 0)
	       {
                   perror("Shell: Fork failed");
                   free(cmd_copy);
                   continue;
                }
                else if(pid == 0)
                {
                   signal(SIGINT, SIG_DFL);
                   signal(SIGTSTP, SIG_DFL);
                   if(execvp(arguments[0],arguments) < 0)
                   {
                     printf("Shell: Incorrect command\n");
                     free(cmd_copy);
                     exit(EXIT_FAILURE);
                    }
                 }
                 else
                 {
                    wait(NULL); //Wait for child to finish before proceeding to the next
                 }
                 
                 free(cmd_copy);
      }
}

void executeCommandRedirection()
{
	if(commandCount == 0 || command_holder[0] == NULL ||strlen(command_holder[0]) == 0) return;
	
	char *arguments[MAX_LINE];
	int argument_count = 0;
	char *cmd_copy = strdup(command_holder[0]);
	char *token = cmd_copy;
	char *next_argument;
	
	//Parse command arguments
	while((next_argument = strsep(&token," \t")) != NULL)
	{
	   if(strlen(next_argument) > 0)
	      arguments[argument_count++] = next_argument;
	}
	
	arguments[argument_count] = NULL;
	
	if (arguments[0] && strcmp(arguments[0], "cd") == 0) 
	{
	   if (arguments[1] == NULL) 
	   {
	       if (chdir(getenv("HOME")) != 0)
		   perror("Shell");
	    } 
	    else 
	    {
	        if (chdir(arguments[1]) != 0)
		    perror("Shell");
	     }
	    free(cmd_copy);
	    return;
         }
         
         
         pid_t pid = fork();
         if(pid < 0)
         {
            perror("Shell: Fork failed");
            free(cmd_copy);
            return;
          }
          else if(pid == 0)
          {
            
             signal(SIGINT, SIG_DFL);
             signal(SIGTSTP, SIG_DFL);
             
             
             //Open output file for redirecting the output of the command
             int file_descriptor = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
             if(file_descriptor < 0)
             {
                perror("Shell: Cannot open redirection file");
                free(cmd_copy);
                exit(EXIT_FAILURE);
              }
              
              dup2(file_descriptor, STDOUT_FILENO); //making our STDOUT (usually terminal) point to the output_file, so as to redirect the ouput to this file
              close(file_descriptor);
              
              if(execvp(arguments[0], arguments) < 0) //the file descriptor tables aren't effected during the execvp() API call
              {
                 printf("Shell: Incorrect command\n");
                 free(cmd_copy);
                 exit(EXIT_FAILURE);
              }
         }
         else
         {
           wait(NULL);
         }
         
         free(cmd_copy);
	
}	

void executePipelines() 
{
    // Split multiple commands using '|' as our delimiter
    char *pipeline_commands[MAX_COMMANDS];
    int pipeline_count = 0;

    char *temp = strdup(command_line);
    char *ptr = temp;
    char *token;

    while ((token = strsep(&ptr, "|")) != NULL) {
        while (*token == ' ' || *token == '\t') token++; //taking care of the leading white spaces 
        if (strlen(token) == 0)
            continue;
        pipeline_commands[pipeline_count++] = strdup(token);
        if (pipeline_count >= MAX_COMMANDS)
            break;
    }
    free(temp);

    if (pipeline_count == 0)
        return;

    // Placing N-1 pipes for N commands
    int pipefds[2 * (pipeline_count - 1)];
    for (int i = 0; i < pipeline_count - 1; i++) {
        if (pipe(pipefds + i*2) < 0) //on pipe() returning a -1
		{
            perror("Shell: pipe");
            for (int j = 0; j < pipeline_count; j++) free(pipeline_commands[j]);
            return;
        }
    }

    for (int i = 0; i < pipeline_count; i++) {
        char *arguments[MAX_LINE];
        int argument_count = 0;
        char *cmd_copy = strdup(pipeline_commands[i]);
        char *subptr = cmd_copy;
        char *arg;

        while ((arg = strsep(&subptr, " \t")) != NULL) {
            if (strlen(arg) > 0)
                arguments[argument_count++] = arg;
        }
        arguments[argument_count] = NULL;

        if (pipeline_count == 1 && arguments[0] && strcmp(arguments[0], "cd") == 0) {
            if (arguments[1] == NULL) {
                if (chdir(getenv("HOME")) != 0)
                    perror("Shell");
            } else {
                if (chdir(arguments[1]) != 0)
                    perror("Shell");
            }
            free(cmd_copy);
            free(pipeline_commands[i]);
            return;
        }

        pid_t pid = fork();
        if (pid == 0) {
            // child process

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            // If not first command, redirect stdin from previous pipe read end
            if (i != 0)
                dup2(pipefds[(i - 1)*2], STDIN_FILENO);

            // If not last command, redirect stdout to current pipe write end
            if (i != pipeline_count - 1)
                dup2(pipefds[i*2 + 1], STDOUT_FILENO);

            // Close all pipe fds in child
            for(int j = 0; j < 2*(pipeline_count - 1); j++)
                close(pipefds[j]);

            if (execvp(arguments[0], arguments) < 0) {
                printf("Shell: Incorrect command\n");
                free(cmd_copy);
                exit(EXIT_FAILURE);
            }
        } else if (pid < 0) {
            perror("Shell: fork failed");
            free(cmd_copy);
            break;
        }
        free(cmd_copy);
    }

    // Parent closes all pipe fds
    for(int i = 0; i < 2*(pipeline_count - 1); i++)
       close(pipefds[i]);

    // Parent waits for all children
    for(int i = 0; i < pipeline_count; i++)
        wait(NULL);

    for(int i = 0; i < pipeline_count; i++)
        free(pipeline_commands[i]);
}

int main()
{
	// Initial declarations
	char currentWorkingDirectory[MAX_LINE];
         size_t len = 0;
    	
    
    // Ignore Ctrl+C and Ctrl+Z in shell process
	 signal(SIGINT, SIG_IGN);
	 signal(SIGTSTP, SIG_IGN);
	
	while(1)	// This loop will keep your shell running until user exits.
	{
		// Print the prompt in format - currentWorkingDirectory$
	    if (getcwd(currentWorkingDirectory, sizeof(currentWorkingDirectory)) != NULL)
		   printf("%s$", currentWorkingDirectory); // No space after $
	    else
		   printf("myshell$"); 


		
		   // accept input with 'getline()'
		if (getline(&command_line, &len, stdin) == -1) 
		   {
		   printf("Exiting shell...\n");
		   break;
	        }
	        // Remove trailing newline (if present),usually getline() adds a "\n" character
	        if (strlen(command_line) > 0 && command_line[strlen(command_line) - 1] == '\n')
		    command_line[strlen(command_line) - 1] = '\0';
		   
	        if(strlen(command_line)==0) continue;

		// Parse input with 'strsep()' for different symbols (&&, ##, >) and for spaces.
		parseInput(); 		
		
		if(commandCount > 0)	// When user uses exit command.
		{
			char *cmd_copy = strdup(command_holder[0]);
			char *ptr = cmd_copy;
			char *first_arg = strsep(&ptr," \t");
			if(first_arg && strcmp(first_arg,"exit")==0)
			{
			  free(cmd_copy);
			  printf("Exiting shell...\n");
			  break;
			}
			free(cmd_copy);
		}
		
		if(strstr(command_line,"&&"))
			executeParallelCommands();	//for running parallel commands
		else if(strstr(command_line,"##"))
			executeSequentialCommands(); //for running sequential commands
		else if(strstr(command_line,">"))
			executeCommandRedirection(); //for output redirection
		else if(strstr(command_line,"|")) //for running pipelined commands 
			executePipelines();
		else
			executeCommand(); //executing a simple command
				
	}
	
	return 0;
}
