//Suraj Jayakumar sxj2400002 OS project 1



//header files 
#include<stdio.h>
#include<string.h>
#include<unistd.h>
#include<sys/wait.h>
#include<stdlib.h>
#include<fcntl.h>


const char spaces[]=" \t\n\r\v\f"; //space delimiters included here
char* path=NULL;//global path variable
char error_message[30]="An error has occurred \n";

//method to output error
void OutputError(void){
        write(STDERR_FILENO,error_message, strlen(error_message));
}

//initializing the run command method, more on this method later
void RunCommand(char *command);

//batch mode method
void RunBatchMode(char* argv){
    FILE *batchFile=NULL;
    char *line=NULL;
    size_t lineSize=0;
    batchFile=fopen((const char * restrict)argv,"r");//opening batch file
    if(batchFile==NULL){
        OutputError();
        return;
    }
    while(1){
        lineSize=getline(&line,&lineSize,batchFile);
        if(lineSize==EOF){
            break;
        }
	if(*line=='&'){
	    OutputError();
	    continue;
	}
        char *command=strtok(line,"&");//separating each parallel command in the batch file 
        while(command!=NULL){
            RunCommand(command);// running each command
            command=strtok(NULL, "&");
        }
    }
    fclose(batchFile);//close batch file
}


//this method is used by the built in function- path to populate the path string using the command array 
char *preparePath(const char** cmdArr){
    if(cmdArr==NULL){
        return NULL;
    }
    int idx=1;
    char *setPath=NULL;
    int count=0;
    int length=0;
    
    while(cmdArr[idx]!=NULL){
        length+=(strlen(cmdArr[idx])+1);
        idx++;
    }
    count=idx;
    setPath=malloc(length*sizeof(char *));
    if(setPath==NULL){
        return NULL;
    }
    
    for(idx=1;idx<count;idx++){
        strcat(setPath,cmdArr[idx]);
        strcat(setPath," ");
    }
    return setPath;
}
// implementation of path, cd, and exit
void BuiltInCommand(char *command){
    char *SpaceToken=NULL;
    char *word=NULL;
    const char *cmdArr[1024];
    size_t index=0;
    for(word=strtok_r(command,spaces,&SpaceToken);word!=NULL;word=strtok_r(NULL,spaces,&SpaceToken)){
        cmdArr[index]=strdup(word);
        index++;
    }
    cmdArr[index]=NULL;
    if(cmdArr[0]==NULL){
        return;
    }
    if(strcmp("path",cmdArr[0])==0){
        char *setPath=NULL;
        setPath=preparePath(cmdArr);
        if(setPath==NULL){
            return;
        }
        if(path!=NULL){
            path=NULL;
        }
        path=strdup(setPath);
        return;
    }
    if(strcmp("exit",cmdArr[0])==0){
        if(cmdArr[1]!=NULL){
            OutputError();
            return;
        }
        exit(0);
    }
    if(strcmp("cd",cmdArr[0])==0){
        if((cmdArr[2]!=NULL)||(chdir(cmdArr[1])==-1)){
            OutputError();
        }
        return;
    }
    return;
    
}
//this large method 1) Checks if command is a built in command. 2) Executes and performs redirection if > is present. 3) Outputs to screen if > is absent 
void RunCommand(char *command){
    char *arrowToken=NULL;
    char *spaceToken=NULL;
    char *commandSpaceToken=NULL;
    char *fileValidatorToken=NULL;
    int fork_status;
    int WaitPid;
    while(*command==' ') command++;
    if(strstr(command,">>")!=NULL || strcmp(command,">")==0){
        OutputError();
        return;
    }
    if((strstr(command,"cd")!=NULL)||(strstr(command,"exit")!=NULL)||(strstr(command,"path")!=NULL)){
        BuiltInCommand(command);
    }
    else if ((strstr(command,">")!=NULL)&&(strcmp(command,">")!=0)){
    	while(*command==' ') command++;
        if(*command=='>'){
	    OutputError();
	    return;
	}
	char *tokenLeft=strtok_r(command,">",&arrowToken);
        char *tokenRight=strtok_r(NULL,">",&arrowToken);
	char *extraTokenValidator=strtok_r(NULL, ">", &arrowToken);
	if(extraTokenValidator!=NULL){
	    OutputError();
	    return;
	}
        while(*tokenRight==' ') tokenRight++;
	char *fileValidator=strtok_r(tokenRight, spaces, &fileValidatorToken);
	fileValidator=strtok_r(NULL, spaces,&fileValidatorToken);
	if(fileValidator!=NULL){
	    OutputError();
	    return;
	}
        char *path1=NULL;
        char *word=NULL;
        const char *cmdArr[1024];
        size_t index=0;
	if(tokenLeft==NULL){
	    OutputError();
	    return;
	}
        for(word=strtok_r(tokenLeft,spaces,&commandSpaceToken);word!=NULL;word=strtok_r(NULL,spaces,&commandSpaceToken)){
            cmdArr[index]=strdup(word);
            index++;
        }
        cmdArr[index]=NULL;//NULL terminating our command array
        if(cmdArr[0]==NULL) return;
        for(path1=strtok_r(path,spaces,&spaceToken);path1!=NULL;path1=strtok_r(NULL,spaces,&spaceToken)){
            char *cmdPath=(char *) malloc((sizeof(path1)+2+sizeof(cmdArr[0]))*sizeof(char *));
            strcpy(cmdPath,path1);
            strcat(cmdPath,"/");
            strcat(cmdPath,cmdArr[0]);
            //checking if command exists in path then execv to a file 
            if(access(cmdPath,X_OK)==0){
                int rc=fork();
                if(rc<0){
                    OutputError();
                    exit(1);
                }
                else if(rc==0){//child process
                    char *fileName=strtok(tokenRight,spaces);
                    close(STDOUT_FILENO);
                    int fd=open(fileName,O_CREAT | O_TRUNC | O_WRONLY , S_IRWXU);//opening file for redirection
                    if(fd==-1){
                        OutputError();
                        return;
                    }
                    if(execv(cmdPath,(char * const*)cmdArr)==-1){
                        OutputError();
                        return;
                    }
                }
                else{//parent process
                    do
                    {
                        WaitPid = waitpid(rc, &fork_status, WUNTRACED);
                    } 
                    while (!WIFEXITED(fork_status) && !WIFSIGNALED(fork_status));
                    WaitPid++;
                }
                
            }
            else OutputError();
        }
    }
    else {
        char *word=NULL;
        char *path1=NULL;
        const char *cmdArr[1024];
        size_t index=0;
        for(word=strtok_r(command,spaces,&commandSpaceToken);word!=NULL;word=strtok_r(NULL,spaces,&commandSpaceToken)){
            cmdArr[index]=strdup(word);
            index++;
        }
        cmdArr[index]=NULL;//NULL terminating our command array
        if(cmdArr[0]==NULL) return;
        for(path1=strtok_r(path,spaces,&spaceToken);path1!=NULL;path1=strtok_r(NULL,spaces,&spaceToken)){
            char *cmdPath=(char *) malloc((sizeof(path1)+2+sizeof(cmdArr[0]))*sizeof(char *));
            strcpy(cmdPath,path1);
            strcat(cmdPath,"/");
            strcat(cmdPath,cmdArr[0]);
            //checking if command exists in path then execv to a file 
            if(access(cmdPath,X_OK)==0){
                int rc=fork();
                if(rc<0){
                    OutputError();
                    exit(1);
                }
                else if(rc==0){//child process
                    if(execv(cmdPath,(char * const*)cmdArr)==-1){
                    OutputError();
                    return;
                    }
                }
                else{//parent process
                    do
                    {
                        WaitPid = waitpid(rc, &fork_status, WUNTRACED);
                    } 
                    while (!WIFEXITED(fork_status) && !WIFSIGNALED(fork_status));
                    WaitPid++;
                }
                
            }
            else OutputError();
        }
        
    }
    
}
//This method runs interactive mode 
void RunInteractiveMode(void){
        char *input=NULL;
        size_t len=0;
        
        while(1){//takes in commands indefinitely until exit is typed or a fatal error occurs
	    printf("dash>"); 
            if(getline(&input, &len, stdin)==-1){
                    OutputError();
                    exit(1);
            }
	    while(*input==' ') input++;
	    if(*input=='&'){
	    	OutputError();
		continue;
	    }
            char *command=strtok(input, "&");
            while(command!=NULL){
                RunCommand(command);
                command=strtok(NULL,"&");
            }
                
               
        }
        
}
int main(int argc, char* argv[]){
	path=strdup("/bin");//initialize path to /bin
        if(argc==1){
                RunInteractiveMode();
        }
        else if(argc==2){
                RunBatchMode(argv[argc-1]);
        }
        else{
            OutputError();
            exit(1);
        }
        exit(0);
}
