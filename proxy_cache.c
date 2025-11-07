/////////////////////////////////////////////////////////////////////// 
// File Name : proxy_cache.c                                         //
// Date : 2025/05/28                                                 //
// Os : Ubuntu 20.04.6 LTS 64bits                                    //
// Author : Cho young in                                             // 
// Student ID : 2021202006                                           //
// ----------------------------------------------------------------- //
// Title : System Programming Assignment #1-1 (proxy server)         //
// Description : This program that creates a directory and file      //
//               corresponding to the URL in the location ~/cache/   // 
//               after hashing the URL.                              //
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
// HitMiss                                                           //
// ================================================================= //
// Input: char -> Char variable to store dataPath                    //
//        char -> Char variable to compare with dir/file name        //
// Output: int -> Hit =0 or Miss = 1                                 //
//                                                                   //
// Purpose: distinguish Hit or Miss                                  //
///////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////
// termination_handler                                               //
// ================================================================= //
// Input: int sig						      						 //
// Output: void			                               				 //
//                                                                   //
// Purpose: Output processing when terminated by a signal            //
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
// my_alarm				                                             //
// ================================================================= //
// Input: int signo  					      						 //
// Output: void			                               				 //
//                                                                   //
// Purpose: Output processing when terminated by alarm signal        //
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
// v					                                             //
// ================================================================= //
// Input: int semid  					      						 //
// Output: void			                               				 //
//                                                                   //
// Purpose: adds value to the semaphore value				         //
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
// p					                                             //
// ================================================================= //
// Input: int semid  					      						 //
// Output: void			                               				 //
//                                                                   //
// Purpose: minus value to the semaphore value				         //
///////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////
// my_child				                                                        //
// =============================================================================//
// Input: int signo  					      						            //
// Output: void			                               				            //
//                                                                              //
// Purpose: Output processing when childe process terminated by alarm signal    //
//////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////
// getIPAddr			                                                        //
// =============================================================================//
// Input: char *	  					      						            //
// Output: char			                               				            //
//                                                                              //
// Purpose: Convert IP address of hostent structure to network byte order	    //
//////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////
// mthr_fn						                                                //
// =============================================================================//
// Input: void *	  					      						            //
// Output: void			                               				            //
//                                                                              //
// Purpose: Thread created when miss										    //
//////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////
// hthr_fn						                                                //
// =============================================================================//
// Input: void *	  					      						            //
// Output: void			                               				            //
//                                                                              //
// Purpose: Thread created when hit											    //
//////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/sha.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <dirent.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/wait.h>
#include <netdb.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <pthread.h>

#define PORT 39999
#define BUFFSIZE 4096

pid_t pid; //child process pid
int terminated = 0;
time_t startTime, endTime;
char logFilePath[1024] = {0};
int subN = 0; //count #sub Process
static int file = -1; //descriptors
static int web_fd = -1;
static int client_fd = -1;
pthread_t ntid;

typedef struct info{		// struct for send information to logfile
	char url[1024];
	char hashedDir[1024];
	char hashedFile[1024];
	struct tm* tlt;
}log_info;

void p(int semid){
	struct sembuf pbuf;
	pbuf.sem_num = 0;
	pbuf.sem_op = -1;
	pbuf.sem_flg = SEM_UNDO;
	if((semop(semid, &pbuf,1)) == -1){
		perror("p: semop failed");
		exit(1);
	}
}

void v(int semid){
	struct sembuf vbuf;
	vbuf.sem_num = 0;
	vbuf.sem_op = 1;
	vbuf.sem_flg = SEM_UNDO;
	if((semop(semid,&vbuf,1)) == -1){
		perror("v: semop failed");
		exit(1);
	}
}

void *mthr_fn(void *arg){		// create thread when miss
	log_info* data = (log_info*)arg; 
	pid_t cpid;
	pthread_t ntid;
	FILE* fp = fopen(logFilePath, "a");
	cpid = getpid();
	ntid = pthread_self();

	printf("*PID# %u is create the *TID# %lu.\n",cpid,ntid);
	fprintf(fp, "[MISS] %s-[%d/%d/%d, %d:%d:%d]\n",data->url, data->tlt->tm_year+1900, data->tlt->tm_mon+1, data->tlt->tm_mday, data->tlt->tm_hour, data->tlt->tm_min, data->tlt->tm_sec);
	fclose(fp);
	pthread_exit((void*)1);
}

void *hthr_fn(void *arg){		// create thread when hit
	log_info* data = (log_info*)arg;
	pid_t cpid;
	pthread_t ntid;
	FILE* fp = fopen(logFilePath, "a");
	cpid = getpid();
	ntid = pthread_self();
			
	printf("*PID# %u is create the *TID# %lu.\n",cpid,ntid);
	fprintf(fp, "[HIT] %s/%s -[%d/%d/%d, %d:%d:%d]\n", data->hashedDir, data->hashedFile, data->tlt->tm_year+1900, data->tlt->tm_mon+1, data->tlt->tm_mday, data->tlt->tm_hour, data->tlt->tm_min, data->tlt->tm_sec);
	fprintf(fp, "[HIT] %s\n", data->url);
	fclose(fp);
	pthread_exit((void*)1);
}

char *sha1_hash(char *input_url, char *hashed_url) {
	unsigned char hashed_160bits[20];
	char hashed_hex[41]; 
	int i;
	SHA1(input_url,strlen(input_url),hashed_160bits); //hasing with SHA -1 algorithm
		
	for(i=0; i<sizeof(hashed_160bits);i++)
		sprintf(hashed_hex + i*2,"%02x", hashed_160bits[i]); //converts each byte in the hashed_160bits array, store in the hashed_hex string.
	hashed_hex[40] = '\0'; //add null character 
	strcpy(hashed_url,hashed_hex); //hashed_url = hashed_hex
	
	return hashed_url;
}

char *getHomeDir(char *home) { 
	struct passwd *usr_info = getpwuid(getuid()); //Information for that user using the user ID.
	strcpy(home, usr_info->pw_dir);
	
	return home;
}

int HitMiss(char* dirPath,char* hashedURL){
	struct dirent *d;	
	DIR *dp;
	if((dp = opendir(dirPath)) == NULL)
		return -1;
	while(d = readdir(dp)) {
		if(d -> d_ino != 0){
			if(strcmp(d->d_name,hashedURL) == 0){ // dir/file name == file name ?
				closedir(dp);
				return 0; //Hit
			}
		}
	}
	closedir(dp);
	return 1; //Miss
}	

char *getIPAddr(char *addr){
	struct hostent* hent;
	char *haddr;
	int len =strlen(addr);

	if ((hent = (struct hostent*)gethostbyname(addr)) != NULL) {  //Convert IP address of hostent structure to network byte order
		haddr=inet_ntoa(*((struct in_addr*)hent->h_addr_list[0]));
	}

	return haddr; 
}

void termination_handler(int sig) {
	if(terminated) return;
    time(&endTime);
    FILE* fp = fopen(logFilePath, "a");
	int semid = semget((key_t)PORT, 1, 0666); //get semaphore
	p(semid);
    if (fp) {
        fprintf(fp, "**SERVER** [Terminated] run time: %ld sec. #sub process: %d", endTime - startTime,subN);
        fclose(fp);
    }
	v(semid); // exit semaphore
	union semun {
        int val;
        struct semid_ds *buf;
        unsigned short int *array;
    } arg;

    if (semctl(semid, 0, IPC_RMID, arg) == -1) { //remove semaphora
        perror("semctl failed");
    }

    exit(2); // 2: terminated normally
}

void my_alarm(int signo){
	printf("==========No response==========\n");
	exit(3);  //3: alarm exit
}

void my_child(int signo){
	int status;
	pid_t p;
	while ((p = waitpid(-1, &status, WNOHANG)) > 0) { //if sub process return normally
		if (WIFEXITED(status) && WEXITSTATUS(status) == 1) { //subN ++
			subN++;
		}
	}
}


int main() {
	umask(0);
	int semid;

	union semun{
		int val;
		struct semid_ds *buf;
		unsigned short int *array;
	} arg;

	if((semid = semget((key_t)PORT,1,IPC_CREAT|0666)) == -1){  // initialize semaphore
		perror("semget failed");
		exit(1);
	}
	arg.val = 1;
	if((semctl(semid,0,SETVAL,arg)) == -1){
		perror("semctl failed");
		exit(1);
	}

	char homePath[1024] = {0};
	char cachePath[1024] = {0};
	char logPath[1024] = {0};

	time(&startTime);

	signal(SIGCHLD,my_child);
	signal(SIGINT, termination_handler);
	signal(SIGALRM,my_alarm);

	getHomeDir(homePath);
	snprintf(cachePath, sizeof(cachePath), "%s/cache", homePath);
	mkdir(cachePath, 0777);

	snprintf(logPath, sizeof(logPath), "%s/logfile", homePath);
	mkdir(logPath, 0777);

	snprintf(logFilePath, sizeof(logFilePath), "%s/logfile.txt", logPath);
	int logFile = open(logFilePath, O_CREAT | O_RDWR, 0777);
	if (logFile == -1) perror("file open failed");
	close(logFile);

	int socket_fd;
	struct sockaddr_in server_addr, client_addr;
	socklen_t len = sizeof(client_addr);

	if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		perror("socket_fd");
		return 0;
	}

	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = inet_addr("192.168.160.128"); //Enter ubuntu ip
	server_addr.sin_port = htons(PORT);

	if (bind(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
		perror("bind");
		exit(2);
	}

	if (listen(socket_fd, 1024)) {
		perror("listen");
		exit(2);
	}

	while (1) {
		client_fd = accept(socket_fd, (struct sockaddr*)&client_addr, &len);
		if (client_fd == -1) {
			perror("accept");
			continue;
		}

		pid = fork();
		if (pid < 0) {
			perror("fork");
			close(client_fd);
			continue;
		} else if (pid == 0) { // child process
			close(socket_fd); // Child do not use server sockets

			struct in_addr inet_client_address;
			inet_client_address.s_addr = client_addr.sin_addr.s_addr;

			char buf[BUFFSIZE], url[BUFFSIZE],get[BUFFSIZE], method[BUFFSIZE], tmp[BUFFSIZE], newhost[BUFFSIZE];
			char hash[BUFFSIZE], *hashedURL;
			char dataPath[BUFFSIZE], filePath[BUFFSIZE];
			char hashedDir[4], hashedFile[BUFFSIZE];
			int HM;

			log_info* ldata = malloc(sizeof(log_info));
			struct tm *lt;
			time_t t;
			FILE* fp = fopen(logFilePath, "a");
			if (!fp) perror("logfile open failed");

			if (read(client_fd, buf, BUFFSIZE) == -1) {
				perror("recv");
				exit(2);
			}
			strcpy(tmp, buf);

			char *tok = strtok(tmp, " ");  //GET
			strcpy(method, tok); 

		
			if(strcmp(method,"POST") == 0) exit(2); //Anything other than GET is exit
			else if(strcmp(method,"CONNECT") == 0) exit(2);
			else if (strcmp(method, "GET") == 0) {
				tok = strtok(NULL, " ");
				if (strstr(tok, "detectportal")) exit(2);
				
				char *url_start = strstr(tok,"://"); //extract url information
				if(url_start) url_start += 3;  // url start after ://
				else url_start = tok;
				strcpy(url,url_start);

			
				char *host_line = strstr(buf,"Host:");	//extract host information
				char *line_end = strpbrk(host_line, "\r\n");
				int line_len = line_end ? (line_end - host_line) : strlen(host_line);
				if (line_len > 6) {
					snprintf(newhost, sizeof(newhost), "%.*s", line_len - 6, host_line + 6);
				}
			}
			else exit(2);

			hashedURL = sha1_hash(url, hash);
			snprintf(dataPath, sizeof(dataPath), "%s/%c%c%c", cachePath, hashedURL[0], hashedURL[1], hashedURL[2]); //Add the first three letters of the hashed URL to the cache path
			snprintf(filePath, sizeof(filePath), "%s/%s", dataPath, hashedURL + 3);  //Add the rest of hashed URL to the data path
			snprintf(hashedDir, sizeof(hashedDir), "%c%c%c", hashedURL[0], hashedURL[1], hashedURL[2]);
			snprintf(hashedFile, sizeof(hashedFile), "%s", hashedURL + 3);

			HM = HitMiss(cachePath, hashedDir); //compare dir name
			time(&t);
			lt = localtime(&t);

			if (HM == 0)
				HM = HitMiss(dataPath, hashedFile);  // compare file name
			else HM = 1;
			
			printf("PID# %d is waiting for the semaphore.\n",getpid());
			p(semid);  // in critical zone , wait
			printf("PID# %d is in the critical zone \n",getpid());

			if (HM == 1) {
				mkdir(dataPath, 0777);  // make dir -> ~/cache/abc

				web_fd = socket(AF_INET,SOCK_STREAM,0);
				struct sockaddr_in web_addr;
				memset(&web_addr,0,sizeof(web_addr));
				web_addr.sin_family = AF_INET;
				web_addr.sin_port = htons(80);
				char *ip = getIPAddr(newhost);
				web_addr.sin_addr.s_addr = inet_addr(ip);

				if (connect(web_fd, (struct sockaddr*)&web_addr, sizeof(web_addr)) < 0) {
					perror("connect to webserver");
					close(web_fd);
					exit(2);
				}
				
				char request[BUFFSIZE];  // Create a request to send to the web server as a request from the browser
				strcpy(request,buf);
				char *line = strtok(request, "\r\n");
   				char modified_request[4096] = {0};

    			while (line != NULL) {
        			if (strncmp(line, "GET ", 4) == 0) { 
            			char *url_start = strstr(line, "http://");
            			if (url_start) {
                			char *path_start = strchr(url_start + 7, '/'); // "http://"
                			if (path_start) {
                    			snprintf(modified_request + strlen(modified_request), sizeof(modified_request) - strlen(modified_request), 
                             			"GET %s\r\n", path_start);
                			} else {
                    			snprintf(modified_request + strlen(modified_request), sizeof(modified_request) - strlen(modified_request), 
                             "GET / HTTP/1.1\r\n");
                			}
            			} else {
               			strcat(modified_request, line);
                		strcat(modified_request, "\r\n");
           			 }
        			} else {
            			strcat(modified_request, line);
            			strcat(modified_request, "\r\n");
      			  }
        			line = strtok(NULL, "\r\n");
    			}
    			strcat(modified_request, "\r\n");  // Finally add \r\n to the end of the header
				if (send(web_fd, modified_request, strlen(modified_request), 0) == -1) {
					perror("send to webserver");
					close(web_fd);
					exit(2);
				}
				char response[BUFFSIZE];
				int n;
				file = open(filePath, O_CREAT | O_WRONLY, 0777);  // 캐시 저장용

				alarm(20);
				while ((n = recv(web_fd, response, BUFFSIZE, 0)) > 0) {
					write(client_fd, response, n);  // 웹 브라우저로 전달
    				write(file, response, n);       // 캐시에 저장
				}
				alarm(0);
				
				if (n == -1) perror("recv from webserver failed");
				if (strstr(buf, "Referer:") == NULL && strstr(buf,"Accept: */*") == NULL && strstr(buf,"no-cache") == NULL) { // logging only user's request
					strcpy(ldata->url, newhost);
					ldata->tlt = lt;
					int err;
					err = pthread_create(&ntid,NULL,mthr_fn,(void*)ldata);  //create thread
					if(err != 0)
						perror("create thread");	
					err = pthread_join(ntid,NULL);		// end signal with thread
					if(err !=0)
						perror("join with thread");
					printf("*TID# %lu is exited.\n", ntid);
					free(ldata);
				}
				close(file);
			}
			if (HM == 0) { // hit
				if (strstr(buf, "Referer:") == NULL && strstr(buf,"Accept: */*") == NULL && strstr(buf,"no-cache") == NULL) {
					strcpy(ldata->url, newhost);		//copy variables for write log
					strcpy(ldata->hashedDir,hashedDir);
					strcpy(ldata->hashedFile,hashedFile);
					ldata->tlt = lt;
					int err;
					err = pthread_create(&ntid,NULL,hthr_fn,(void*)ldata); 		// create thread
					if(err != 0)
						perror("create thread");	
					err = pthread_join(ntid,NULL);		// end signal with thread
					if(err !=0)
						perror("join with thread");
					printf("*TID# %lu is exited.\n", ntid);
					free(ldata);
				}
				file = open(filePath, O_RDONLY);
				if (file == -1) {
					perror("cache file open failed");
					close(client_fd);
					exit(2);
				}
				char buffer[BUFFSIZE];
				int bytes;
				while ((bytes = read(file, buffer, BUFFSIZE)) > 0) {
					if (write(client_fd, buffer, bytes) == -1) {
						perror("write to client failed");
						break;
					}
				}
				close(file);
			} 
			v(semid);
			printf("PID# %d is exited the critical zone. \n",getpid()); //exit critical zone, signal
			fclose(fp);
			close(client_fd);
			close(web_fd);
			_exit(1);
		} else { // parents
			close(client_fd); // Parent closes client socket
		}
	}
	return 0;
}

