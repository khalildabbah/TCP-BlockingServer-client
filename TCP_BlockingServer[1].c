// Don't forget to include "wsock32" in the library list.
#include <winsock2.h>
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <dirent.h>


const int SERVER_PORT = 27015;
static int requestCounter = 1;


// the checkForAnError function checks if there was an error and handles it accordingly
// @ params
// bytesResult = send/receive function result
// ErrorAt = string stating if it was receive or send function
// socket_1 & socket_2 = the sockets to close in case there was an error.

bool checkForAnError(int bytesResult, char* ErrorAt, SOCKET socket_1, SOCKET socket_2) {
    if (SOCKET_ERROR == bytesResult) {
        int errorCode = WSAGetLastError();
        printf("Files Server: Error at %s(): %d\n", ErrorAt, errorCode);
        closesocket(socket_2);

        // Handle specific errors
        if (errorCode == WSAECONNRESET) {
            printf("Client closed the connection suddenly\n");
        }else{
                closesocket(socket_1);
                WSACleanup();
        }

        return true; // Indicate an error occurred
    }

    return false; // No error detected
}




char *readFile(char *filename) {
    FILE *f = fopen(filename, "rt");
     assert(f);
     fseek(f, 0, SEEK_END);
     long length = ftell(f);
     fseek(f, 0, SEEK_SET);
     char *buffer = (char *) malloc(length + 1);
     buffer[length] = '\0';
     fread(buffer, 1, length, f);
     fclose(f);
     return buffer;
}


void intToString(int N, char *str) {
    int i = 0;

    while (N > 0) {
        str[i++] = N % 10 + '0';
      	N /= 10;
    }

    // Null-terminate the string
    str[i] = '\0';

    // Reverse the string to get the correct order
    for (int j = 0, k = i - 1; j < k; j++, k--) {
        char temp = str[j];
        str[j] = str[k];
        str[k] = temp;
    }
}


void main() {
	// Initialize Winsock (Windows Sockets).

	// Create a WSADATA object called wsaData.
	// The WSADATA structure contains information about the Windows
	// Sockets implementation.
	WSADATA wsaData;
	SOCKET listenSocket;
	struct sockaddr_in serverService;
	char fileBuff[255];

	// Call WSAStartup and return its value as an integer and check for errors.
	// The WSAStartup function initiates the use of WS2_32.DLL by a process.
	// First parameter is the version number 2.2.
	// The WSACleanup function destructs the use of WS2_32.DLL by a process.
	if (NO_ERROR != WSAStartup(MAKEWORD(2, 0), & wsaData)) {
		printf("File Server: Error at WSAStartup()\n");
		return;
	}
    // Create the listen socket
	listenSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (INVALID_SOCKET == listenSocket) {
		printf("File Server: Error at socket(): ");
		printf("%d", WSAGetLastError());
		WSACleanup();
		return;
	}

	memset( & serverService, 0, sizeof(serverService));
	// Address family (must be AF_INET - Internet address family).
	serverService.sin_family = AF_INET;
	// IP address. The sin_addr is a union (s_addr is a unsigned long
	// (4 bytes) data type).
	// inet_addr (Iternet address) is used to convert a string (char *)
	// into unsigned long.
	// The IP address is INADDR_ANY to accept connections on all interfaces.
	serverService.sin_addr.s_addr = htonl(INADDR_ANY);
	// IP Port. The htons (host to network - short) function converts an
	// unsigned short from host to TCP/IP network byte order
	// (which is big-endian).
	serverService.sin_port = htons(SERVER_PORT);

	// Bind the socket for client's requests.

	// The bind function establishes a connection to a specified socket.
	// The function uses the socket handler, the sockaddr structure (which
	// defines properties of the desired connection) and the length of the
	// sockaddr structure (in bytes).
	if (SOCKET_ERROR == bind(listenSocket, (SOCKADDR * ) & serverService, sizeof(serverService))) {
		printf("File Server: Error at bind(): ");
		printf("%d", WSAGetLastError());
		closesocket(listenSocket);
		WSACleanup();
		return;
	}

	// Listen on the Socket for incoming connections.
	// This socket accepts only one connection (no pending connections
	// from other clients). This sets the backlog parameter.

	//defines the maximum length to which the
    //  queue of pending connections for listenSocket may grow
	if (SOCKET_ERROR == listen(listenSocket, 5)) {
		printf("File Server: Error at listen(): ");
		printf("%d", WSAGetLastError());
		closesocket(listenSocket);
		WSACleanup();
		return;
	}

	while(1)
    {
        // Accept connections and handles them one by one.
        struct sockaddr_in from; // Address of sending partner
        int fromLen = sizeof(from);

        printf("File Server: Wait for clients' requests.\n");

        // The accept function permits an incoming connection
        // attempt on another socket (msgSocket).
        // The first argument is a bounded-listening socket that
        // receives connections.
        // The second argument is an optional pointer to buffer
        // that receives the internet address of the connecting enrity.
        // the third one is a pointer to the length of the network address
        // (given in the second argument).
        SOCKET msgSocket = accept(listenSocket, (struct sockaddr * ) & from, & fromLen);
        if (INVALID_SOCKET == msgSocket) {
            printf("File Server: Error at accept(): ");
            printf("%d", WSAGetLastError());
            closesocket(msgSocket);
            continue;
            }

        printf("File Server: Client is connected.\n");
        while (1) {

            // Send and receive data.
            int bytesSent = 0;
            int bytesRecv = 0;
            int dataSentLength = 0;
            char dataLengthBuff[255];
            char counterString[255];
            char recvBuff[255];
            char *sendBuff;
            LARGE_INTEGER frequency,performanceCountStart,performanceCountEnd;
            double duration;
            boolean available = false;

            if (!QueryPerformanceFrequency(&frequency)) {
                printf("High-resolution performance counter not supported.\n");
                break;
            }


            bytesRecv = recv(msgSocket, recvBuff, 254, 0);
            if (checkForAnError(bytesRecv,"recv",listenSocket,msgSocket)){
                break;
                }
            if(bytesRecv == 0){
                closesocket(msgSocket);
                break;
            }


            QueryPerformanceCounter(&performanceCountStart);

            recvBuff[bytesRecv] = '\0';

            // Get client's requests and answer them.
            // The recv function receives data from a connected or bound socket.
            // The buffer for data to be received and its available size are
            // returned by recv. The last argument is an indicator specifying the way
            // in which the call is made (0 for default).


            // PROTOCOL : IF A TEXT TYPE FILE NAME IS RECEIVED, CHECK IF AVAILABLE AND SEND DETAILS OR ERROR

            printf("Handling Request number %d.\n",requestCounter);


            DIR *folder;
            struct dirent *entry;
            folder = opendir("Files");
            int files = 0;

            if(folder == NULL)
            {
                printf("Unable to read directory");
                break;
            }

            while((entry=readdir(folder)) )
            {
                files++;
                char *fileName = entry->d_name;
                if(strcmp(recvBuff, entry->d_name)==0){
                    size_t filePathSize = strlen("Files/") + strlen(fileName) + 1;
                    char *filePath = (char *)malloc(filePathSize);
                    snprintf(filePath, filePathSize, "Files/%s", fileName);
                    sendBuff = readFile(filePath);
                    available = true;
                    free(filePath); // Free the dynamically allocated file path
                    filePath = NULL;
                    break;
                }
            }
            if(available == false){
                printf("Requested file unavailable.\n");
                sendBuff = (char *)malloc(strlen("Requested file unavailable.") + 1);
                strcpy(sendBuff, "Requested file unavailable.");
                }


            closedir(folder);


            // After processing send answer to client

            // calculate data length

            int totalLength = strlen(sendBuff);
            intToString(totalLength,dataLengthBuff);

            // convert data to string to send to client through socket


            printf("Sending data length...\n");
            bytesSent = send(msgSocket, dataLengthBuff, (int)strlen(dataLengthBuff), 0);
            if (checkForAnError(bytesSent,"sendLength",listenSocket,msgSocket))
                break;


            // send the real data
            if(available == true)
                printf("Sending requested file data : \n%s",sendBuff);

            bytesSent = send(msgSocket, sendBuff, (int) strlen(sendBuff), 0);
            if (checkForAnError(bytesRecv,"sendData",listenSocket,msgSocket))
                break;

            QueryPerformanceCounter(&performanceCountEnd);
            duration = (double)(performanceCountEnd.QuadPart - performanceCountStart.QuadPart) / frequency.QuadPart;
            printf("\nTotal time to process request number (%d) : %.6f seconds", requestCounter, duration);
            printf("\n_________________________________\n");



            // prepare for next request
            fflush(stdin);

            free(sendBuff);
            sendBuff = NULL;
            memset(dataLengthBuff, 0, 255);
            memset(recvBuff, 0, 255);
            memset(counterString, 0, 255);

            requestCounter++;


        }
    }
    closesocket(listenSocket);
    WSACleanup();
    return;
}
